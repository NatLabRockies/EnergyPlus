#!/usr/bin/env python3
# EnergyPlus, Copyright (c) 1996-present, The Board of Trustees of the
# University of Illinois, The Regents of the University of California, through
# Lawrence Berkeley National Laboratory (subject to receipt of any required
# approvals from the U.S. Dept. of Energy), Oak Ridge National Laboratory,
# managed by UT-Battelle, Alliance for Energy Innovation, LLC, and other
# contributors. All rights reserved.
#
# NOTICE: This Software was developed under funding from the U.S. Department of
# Energy and the U.S. Government consequently retains certain rights. As such,
# the U.S. Government has been granted for itself and others acting on its
# behalf a paid-up, nonexclusive, irrevocable, worldwide license in the
# Software to reproduce, distribute copies to the public, prepare derivative
# works, and perform publicly and display publicly, and to permit others to do
# so.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
#
# (1) Redistributions of source code must retain the above copyright notice,
#     this list of conditions and the following disclaimer.
#
# (2) Redistributions in binary form must reproduce the above copyright notice,
#     this list of conditions and the following disclaimer in the documentation
#     and/or other materials provided with the distribution.
#
# (3) Neither the name of the University of California, Lawrence Berkeley
#     National Laboratory, the University of Illinois, U.S. Dept. of Energy nor
#     the names of its contributors may be used to endorse or promote products
#     derived from this software without specific prior written permission.
#
# (4) Use of EnergyPlus(TM) Name. If Licensee (i) distributes the software in
#     stand-alone form without changes from the version obtained under this
#     License, or (ii) Licensee makes a reference solely to the software
#     portion of its product, Licensee must refer to the software as
#     "EnergyPlus version X" software, where "X" is the version number Licensee
#     obtained under this License and may not use a different name for the
#     software. Except as specifically required in this Section (4), Licensee
#     shall not use in a company name, a product name, in advertising,
#     publicity, or other promotional activities any name, trade name,
#     trademark, logo, or other designation of "EnergyPlus", "E+", "e+" or
#     confusingly similar designation, without the U.S. Department of Energy's
#     prior written consent.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
# ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
# LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.

"""Index EnergyPlus output variables from the C++ source and the Input Output Reference.

Subcommands:

  index              Build a JSON index:
                - "source": one entry per SetupOutputVariable call (name or name pattern, units, time step, store type, key, file, line)
                - "docs": one entry per output listed in an Input Output Reference "Outputs" section, with the object (\\subsection) it is documented under
  check-docs         List documented outputs that no SetupOutputVariable call produces (stale or misspelled doc entries)
  check-source       List produced outputs that are not documented, and units that differ from the docs
  check-attribution  List outputs documented under an object, but only produced in source files that don't set it up
                     (found from CurrentModuleObject, so treat it as a hint)
  lookup             Show where an output variable name is produced and documented

Names built at runtime (std::format("Boiler {} Rate", fuel)) are stored as a pattern in which every replacement field is "{}".
Names passed as a local constant (array or ternary of literals) are resolved to every literal in its initializer.
Names that come from user input (EMS, Python plugins) can't be resolved statically and are listed as "unresolved".

Example, from the repository root:
  python3 doc/tools/output_variables_index.py index -o build/output_variables_index.json
  python3 doc/tools/output_variables_index.py check-docs --index build/output_variables_index.json
  python3 doc/tools/output_variables_index.py lookup --index build/output_variables_index.json "Boiler NaturalGas Rate"
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]

# ---------------------------------------------------------------------------------------------------------------------
# C++ source
# ---------------------------------------------------------------------------------------------------------------------


def strip_comments(text: str) -> str:
    """Blank out // and /* */ comments while preserving string literals and line numbers."""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == '"' or (c == "'" and not (i > 0 and text[i - 1].isalnum())):
            # Raw strings are not used in SetupOutputVariable names, keep it simple
            quote = c
            j = i + 1
            while j < n and text[j] != quote:
                j += 2 if text[j] == "\\" else 1
            out.append(text[i : j + 1])
            i = j + 1
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j == -1 else j
            out.append(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j == -1 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def split_call_args(text: str, start: int) -> tuple[list[str], int]:
    """text[start] is just after '('. Return the top level arguments and the index after the closing ')'."""
    args, depth, cur, i = [], 0, [], start
    while i < len(text):
        c = text[i]
        if c == '"':
            j = i + 1
            while text[j] != '"':
                j += 2 if text[j] == "\\" else 1
            cur.append(text[i : j + 1])
            i = j + 1
            continue
        if c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                args.append("".join(cur).strip())
                return args, i + 1
            depth -= 1
        elif c == "," and depth == 0:
            args.append("".join(cur).strip())
            cur = []
            i += 1
            continue
        cur.append(c)
        i += 1
    raise ValueError("Unbalanced call")


STRING_RE = re.compile(r'"((?:[^"\\]|\\.)*)"')
FORMAT_RE = re.compile(r"^(?:std::|fmt::|EnergyPlus::)?format\s*\(")


def literal_concat(expr: str) -> str | None:
    """Return the value of an expression made only of adjacent string literals, else None."""
    if not expr.startswith('"'):
        return None
    if STRING_RE.sub("", expr).strip():
        return None
    return "".join(STRING_RE.findall(expr))


def name_from_expr(expr: str) -> dict:
    """Classify the name argument of SetupOutputVariable."""
    expr = expr.strip()
    value = literal_concat(expr)
    if value is not None:
        return {"kind": "literal", "name": value}
    m = FORMAT_RE.match(expr)
    if m:
        inner, _ = split_call_args(expr, m.end())
        fmt = literal_concat(inner[0])
        if fmt is not None:
            # Every replacement field is a wildcard. Escaped braces {{ }} are literal.
            pattern = re.sub(r"\{[^{}]*\}", "{}", fmt.replace("{{", "\0").replace("}}", "\1"))
            pattern = pattern.replace("\0", "{").replace("\1", "}")
            return {"kind": "pattern", "name": pattern, "format_args": inner[1:]}
    # Concatenation of literals and other stuff: "Zone " + name + " Rate"
    parts = [p.strip() for p in re.split(r"\s\+\s", expr)]
    if len(parts) > 1 and any(literal_concat(p) is not None for p in parts):
        pattern = "".join(literal_concat(p) if literal_concat(p) is not None else "{}" for p in parts)
        return {"kind": "pattern", "name": pattern, "expr": expr}
    return {"kind": "unresolved", "expr": expr}


FUEL_NAMES: list[str] = []


def load_fuel_names(src_dir: Path) -> list[str]:
    """Constant::eFuelNames is built from eResourceNames, whose fuel entries are named like the eFuel enumerators."""
    text = (src_dir / "DataGlobalConstants.hh").read_text(encoding="utf-8")
    m = re.search(r"eFuelNames\s*=\s*\{(.*?)\};", text, re.S)
    return re.findall(r"eFuel::(\w+)\]", m.group(1)) if m else []


def scan_source(ep_src: Path) -> list[dict]:
    entries = []
    FUEL_NAMES[:] = load_fuel_names(ep_src / "src" / "EnergyPlus")
    src_dir = ep_src / "src" / "EnergyPlus"
    call_re = re.compile(r"\bSetupOutputVariable\s*\(")
    for path in sorted(list(src_dir.rglob("*.cc")) + list(src_dir.rglob("*.cpp")) + list(src_dir.rglob("*.hh"))):
        raw = path.read_text(encoding="utf-8", errors="replace")
        text = strip_comments(raw)  # same length as raw: positions match
        # Most modules set CurrentModuleObject (often in a comment) right before their SetupOutputVariable calls
        module_objects = [(a.start(), a.group(1)) for a in MODULE_OBJECT_RE.finditer(raw)]
        for m in call_re.finditer(text):
            # Skip the declarations/definitions in OutputProcessor
            prefix = text[max(0, m.start() - 20) : m.start()]
            if re.search(r"(void|::)\s*$", prefix):
                continue
            try:
                args, _ = split_call_args(text, m.end())
            except (ValueError, IndexError):
                continue
            if len(args) < 2 or args[0] not in ("state", "m_state", "*state", "*m_state"):
                continue
            base = {
                "units": args[2] if len(args) > 2 else None,
                "time_step": args[4] if len(args) > 4 else None,
                "store": args[5] if len(args) > 5 else None,
                "key": args[6] if len(args) > 6 else None,
                "file": str(path.relative_to(ep_src)),
                "line": text.count("\n", 0, m.start()) + 1,
                "object": object_guess(module_objects, m.start()),
            }
            entry = name_from_expr(args[1])
            if entry["kind"] == "unresolved":
                resolved = resolve_identifier(text, m.start(), entry["expr"])
                if resolved:
                    entries += [
                        {"kind": "literal", "name": name, "resolved_from": entry["expr"], **base} for name in resolved
                    ]
                    continue
            entry.update(base)
            if entry["kind"] == "pattern" and entry.get("format_args"):
                entries += expand_format(text, m.start(), entry)
            else:
                entries.append(entry)
    return entries


MODULE_OBJECT_RE = re.compile(r"\b\w*[cC]urrentModuleObject\s*=(?!=)\s*(?:\"([^\"]+)\"|[^;\n]*)")


def object_guess(module_objects: list[tuple[int, str | None]], pos: int) -> str | None:
    """The last literal CurrentModuleObject assigned before pos (None if the last assignment isn't a literal).

    This is a heuristic: check it against the Input Output Reference ("docs" entries carry the documented object)."""
    last = None
    for start, obj in module_objects:
        if start > pos:
            break
        last = obj
    return last


def resolve_identifier(text: str, pos: int, expr: str, window: int = 300) -> list[str]:
    """For a name passed as `x` or `x[i]`, return the string literals assigned to x in the `window` lines before pos.

    This covers local constant arrays, ternaries, and if/else chains assigning literals to a local variable."""
    m = re.fullmatch(r"(\w+)(?:\[[^\]]*\])?", expr.strip())
    if not m:
        return []
    start = pos
    for _ in range(window):
        start = text.rfind("\n", 0, start)
        if start <= 0:
            start = 0
            break
    result = []
    name = m.group(1)
    if "FuelNames" in expr:
        return list(FUEL_NAMES)
    # A default-constructed string (std::string suffix;) is an empty name part until assigned
    if re.search(rf"\bstd::string(?:_view)?\s+{m.group(1)}\s*;", text[start:pos]):
        result.append("")
    definitions = list(re.finditer(rf"\b{name}\s*(=(?!=)|\{{)", text[start:pos]))
    definitions += list(re.finditer(rf"\bstd::string(?:_view)?\s+(?:const\s+)?{name}\s*\(", text[start:pos]))
    for d in definitions:
        end = text.find(";", start + d.start())
        if end != -1 and end < pos:
            init = text[start + d.start() : end]
            if "FuelNames" in init:
                result += [f for f in FUEL_NAMES if f not in result]
            result += [s for s in STRING_RE.findall(init) if s not in result]
    return result


def expand_format(text: str, pos: int, entry: dict) -> list[dict]:
    """Substitute the format arguments that resolve to literals. Returns one or more literal/pattern entries."""
    names = [entry["name"]]
    for arg in entry.get("format_args", []):
        values = resolve_identifier(text, pos, arg)
        expanded = []
        for name in names:
            if values:
                expanded += [name.replace("{}", v.replace("{", "{{").replace("}", "}}"), 1) for v in values]
            else:
                expanded.append(name.replace("{}", "\0", 1))
        names = expanded
    # Unresolved placeholders: a fuel name, a Zone/Space prefix, a node or speed number... are a single token.
    # An element of some other string array (poll2outVarStrs[i]) may have several words.
    unresolved_args = [a for a in entry.get("format_args", []) if not resolve_identifier(text, pos, a)]
    multiword = ["[" in a and "FuelNames" not in a for a in unresolved_args]
    # An empty default (std::string x;) is only a real variant where it doesn't leave a double space
    names = [n for n in names if "  " not in n and n == n.strip()] or names
    result = []
    for name in names:
        name = name.replace("\0", "{}")
        if "{}" in name:
            parts = [re.escape(p.replace("{{", "{").replace("}}", "}")) for p in name.split("{}")]
            rx = parts[0]
            for i, p in enumerate(parts[1:]):
                rx += ("(.+)" if i < len(multiword) and multiword[i] else "([^ ]+)") + p
            result.append({**entry, "name": name, "regex": "^" + rx + "$"})
        else:
            result.append(
                {
                    **entry,
                    "kind": "literal",
                    "name": name.replace("{{", "{").replace("}}", "}"),
                    "resolved_from": entry["name"],
                }
            )
    return result


# ---------------------------------------------------------------------------------------------------------------------
# Input Output Reference
# ---------------------------------------------------------------------------------------------------------------------

LATEX_REPLACEMENTS = [
    ("{[}{]}", "[]"),
    ("{[]}", "[]"),
    ("{[}", "["),
    ("{]}", "]"),
    ("\\textless{}", "<"),
    ("\\textgreater{}", ">"),
    ("\\textless", "<"),
    ("\\textgreater", ">"),
    ("\\_", "_"),
    ("\\%", "%"),
    ("\\&", "&"),
    ("\\#", "#"),
    ("~", " "),
    ("\\$", "$"),
    ("\\^{}", "^"),
    ("\\textasciitilde{}", "~"),
    ("``", '"'),
    ("''", '"'),
    ("{}", ""),
]


def delatex(s: str) -> str:
    s = re.sub(r"\{\[([^\]{}]*)\]\}", r"[\1]", s)  # {[C]} is also used for units
    for a, b in LATEX_REPLACEMENTS:
        s = s.replace(a, b)
    s = re.sub(r"\\emph\{([^}]*)\}", r"\1", s)
    s = re.sub(r"\\textbf\{([^}]*)\}", r"\1", s)
    s = re.sub(r"\\(?:mathrm|text)\{([^}]*)\}", r"\1", s)
    s = s.replace("$", "")
    return re.sub(r"\s+", " ", s).strip()


DOC_ITEM_RE = re.compile(
    r"^\s*(?:\\item\s*)?(HVAC|Zone|System|Plant)\s*,\s*(Average|Sum|Meter|Minimum|Maximum|State|NonState)\s*,\s*(.+?)\s*$",
    re.I,
)
NAME_UNITS_RE = re.compile(r"^(.*?)\s*\[([^\]]*)\]\s*$")


def split_name_units(raw: str) -> tuple[str, str | None]:
    m = NAME_UNITS_RE.match(raw)
    if m:
        return m.group(1).strip(), m.group(2).strip()
    return raw.strip(), None


def scan_docs(ep_src: Path) -> list[dict]:
    """Every output listed in an Outputs section of the Input Output Reference, keyed by the enclosing \\subsection (the IDD object)."""
    entries = []
    doc_dir = ep_src / "doc" / "input-output-reference" / "src"
    section_re = re.compile(r"^\\(section|subsection|subsubsection|paragraph)\{(.*?)\}(?:\\label\{[^{}]*\})?\s*$")
    for path in sorted(doc_dir.rglob("*.tex")):
        obj = None
        in_outputs = False
        for lineno, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), start=1):
            m = section_re.match(line.strip())
            if m:
                level, title = m.group(1), delatex(m.group(2))
                if level in ("section", "subsection"):
                    obj = title
                    # Some sections hold outputs directly, e.g. "Internal Gain Equipment Outputs"
                    in_outputs = "output" in title.lower()
                elif level == "subsubsection":
                    in_outputs = "output" in title.lower()
                elif level == "paragraph" and in_outputs:
                    name, units = split_name_units(title)
                    if units is not None:
                        entries.append(
                            {
                                "object": obj,
                                "name": name,
                                "units": units,
                                "kind": "paragraph",
                                "file": str(path.relative_to(ep_src)),
                                "line": lineno,
                            }
                        )
                continue
            if in_outputs:
                m = DOC_ITEM_RE.match(delatex(line))
                if m:
                    name, units = split_name_units(m.group(3))
                    entries.append(
                        {
                            "object": obj,
                            "name": name,
                            "units": units,
                            "time_step": m.group(1),
                            "store": m.group(2),
                            "kind": "item",
                            "file": str(path.relative_to(ep_src)),
                            "line": lineno,
                        }
                    )
    return entries


# ---------------------------------------------------------------------------------------------------------------------
# Matching
# ---------------------------------------------------------------------------------------------------------------------


def pattern_regex(entry: dict) -> re.Pattern:
    if "regex" in entry:
        return re.compile(entry["regex"], re.I)
    parts = [re.escape(p) for p in entry["name"].split("{}")]
    return re.compile("^" + "([^ ]+)".join(parts) + "$", re.I)


def doc_pattern_regex(name: str) -> re.Pattern:
    """Docs write placeholders as <Fuel Type>, <FuelType>, etc."""
    parts = re.split(r"<[^>]*>", name)
    return re.compile("^" + "(.+?)".join(re.escape(p) for p in parts) + "$", re.I)


class SourceIndex:
    def __init__(self, source: list[dict]):
        self.source = source
        self.literals = defaultdict(list)
        self.patterns = []
        for e in source:
            if e["kind"] == "literal":
                self.literals[e["name"].lower()].append(e)
            elif e["kind"] == "pattern":
                self.patterns.append((pattern_regex(e), e))
        self.unresolved = [e for e in source if e["kind"] == "unresolved"]

    def lookup(self, name: str) -> list[dict]:
        hits = list(self.literals.get(name.lower(), []))
        hits += [e for rx, e in self.patterns if rx.match(name)]
        return hits

    def lookup_doc(self, name: str) -> list[dict]:
        """Doc names may contain <Placeholder>, which can match a source pattern or several literals."""
        if "<" not in name:
            return self.lookup(name)
        probe = re.sub(r"<[^>]*>", "X", name)
        hits = self.lookup(probe)
        rx = doc_pattern_regex(name)
        hits += [e for e in self.source if e["kind"] == "literal" and rx.match(e["name"])]
        hits += [e for e in self.source if e["kind"] == "pattern" and rx.match(e["name"].replace("{}", "X"))]
        return hits


def close_matches(name: str, candidates: list[str], n: int = 3) -> list[str]:
    import difflib

    return difflib.get_close_matches(name, candidates, n=n, cutoff=0.75)


# ---------------------------------------------------------------------------------------------------------------------
# Commands
# ---------------------------------------------------------------------------------------------------------------------


def cmd_index(args) -> int:
    ep_src = Path(args.ep_src).expanduser().resolve()
    if (ep_src / "src" / "EnergyPlus").is_dir():
        pass
    elif ep_src.name == "EnergyPlus" and (ep_src.parent.parent / "src" / "EnergyPlus").is_dir():
        ep_src = ep_src.parent.parent  # $ep_src often points at src/EnergyPlus
    else:
        print(f"Can't find src/EnergyPlus under {ep_src}", file=sys.stderr)
        return 1
    try:
        sha = subprocess.run(
            ["git", "-C", str(ep_src), "describe", "--tags", "--always", "--dirty"],
            capture_output=True,
            text=True,
            check=True,
        ).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        sha = None
    source = scan_source(ep_src)
    docs = scan_docs(ep_src)
    index = {"energyplus": {"path": str(ep_src), "version": sha}, "source": source, "docs": docs}
    Path(args.output).write_text(json.dumps(index, indent=1) + "\n")
    kinds = defaultdict(int)
    for e in source:
        kinds[e["kind"]] += 1
    print(f"{len(source)} SetupOutputVariable calls ({dict(kinds)}), {len(docs)} documented outputs -> {args.output}")
    return 0


def load_index(path: str) -> tuple[dict, SourceIndex]:
    index = json.loads(Path(path).read_text())
    return index, SourceIndex(index["source"])


def expand_doc_name(name: str) -> list[str]:
    """The docs write outputs reported at both levels as 'Space or Zone X'."""
    for prefix in ("Space or Zone ", "Zone or Space "):
        if name.startswith(prefix):
            rest = name[len(prefix) :]
            return [f"Space {rest}", f"Zone {rest}"]
    return [name]


def cmd_check_docs(args) -> int:
    index, sidx = load_index(args.index)
    literal_names = sorted({e["name"] for e in index["source"] if e["kind"] == "literal"})
    seen = set()
    missing = skipped_meters = 0
    for e in index["docs"]:
        key = (e["object"], e["name"])
        if key in seen:
            continue
        seen.add(key)
        if ":" in e["name"]:  # meters (e.g. Electricity:Facility) are not output variables
            skipped_meters += 1
            continue
        if all(sidx.lookup_doc(n) for n in expand_doc_name(e["name"])):
            continue
        missing += 1
        hint = close_matches(e["name"], literal_names)
        print(
            f"{e['file']}:{e['line']}: [{e['object']}] '{e['name']}' not found in source"
            + (f" (close: {hint})" if hint else "")
        )
    print(f"\n{missing} documented outputs not found in source ({skipped_meters} meter names skipped)")
    return 0


def norm_units(u: str | None) -> str:
    """Compare Constant::Units::kg_s with the docs' kg/s, etc."""
    u = (u or "").split("::")[-1]
    u = u.lower().replace("%", "perc")
    u = re.sub(r"[^0-9a-z]", "", u)
    return "" if u in ("none", "dimensionless") else u


class DocIndex:
    def __init__(self, docs: list[dict]):
        self.names = defaultdict(list)
        self.placeholders = []
        for e in docs:
            if ":" in e["name"]:
                continue
            for n in expand_doc_name(e["name"]):
                if "<" in n:
                    self.placeholders.append((doc_pattern_regex(n), e))
                else:
                    self.names[n.lower()].append(e)

    def lookup(self, name: str) -> list[dict]:
        hits = list(self.names.get(name.lower(), []))
        return hits + [e for rx, e in self.placeholders if rx.match(name)]

    def lookup_pattern(self, entry: dict) -> list[dict]:
        rx = pattern_regex(entry)
        probe = entry["name"].replace("{}", "X")
        hits = [e for k, es in self.names.items() if rx.match(k) for e in es]
        return hits + [e for drx, e in self.placeholders if drx.match(probe)]


def cmd_check_source(args) -> int:
    index, _ = load_index(args.index)
    didx = DocIndex(index["docs"])
    undocumented = defaultdict(list)
    unit_mismatch = []
    seen = set()
    for e in index["source"]:
        if e["kind"] == "unresolved" or e["name"] in seen:
            continue
        seen.add(e["name"])
        hits = didx.lookup(e["name"]) if e["kind"] == "literal" else didx.lookup_pattern(e)
        if not hits:
            undocumented[e["file"]].append(e)
            continue
        if (
            e["kind"] == "literal" and e["units"] and not e["units"].endswith("unitType")
        ):  # unitType: units passed at runtime
            doc_units = {norm_units(h.get("units")) for h in hits}
            if norm_units(e["units"]) not in doc_units:
                unit_mismatch.append((e, sorted({h.get("units") or "" for h in hits}), hits[0]))
    total = sum(len(v) for v in undocumented.values())
    for f in sorted(undocumented, key=lambda f: -len(undocumented[f])):
        print(f"{f}: {len(undocumented[f])} undocumented")
        if args.verbose:
            for e in undocumented[f]:
                print(f"  {e['line']}: [{e.get('object')}] {e['name']}")
    if unit_mismatch:
        print("\nUnits that differ between the source and the docs:")
        for e, units, h in unit_mismatch:
            print(
                f"  {e['file']}:{e['line']}: '{e['name']}' {e['units'].split('::')[-1]} vs docs {units} ({h['file']}:{h['line']})"
            )
    print(f"\n{total} produced outputs not documented, {len(unit_mismatch)} with different units")
    return 0


def cmd_check_attribution(args) -> int:
    """Documented under an object, but only produced in source files that don't set up that object.

    The files setting up an object are those where CurrentModuleObject is the object at some SetupOutputVariable call.
    Objects that are never found that way are skipped."""
    index, sidx = load_index(args.index)
    files_by_object = defaultdict(set)
    for h in index["source"]:
        if h.get("object"):
            files_by_object[h["object"].upper()].add(h["file"])
    count = 0
    seen = set()
    for e in index["docs"]:
        key = (e["object"], e["name"])
        if ":" in e["name"] or not e["object"] or key in seen:
            continue
        seen.add(key)
        own_files = files_by_object.get(e["object"].upper())
        if not own_files:
            continue
        hits = [h for n in expand_doc_name(e["name"]) for h in sidx.lookup_doc(n)]
        if not hits or any(h["file"] in own_files for h in hits):
            continue
        count += 1
        where = sorted({f"{h['file'].split('/')[-1]}:{h['line']}" for h in hits})[:3]
        own = sorted(f.split("/")[-1] for f in own_files)
        print(f"{e['file']}:{e['line']}: [{e['object']}] '{e['name']}' is produced in {', '.join(where)}, not in {own}")
    print(f"\n{count} documented outputs produced outside the object's source files")
    return 0


def cmd_lookup(args) -> int:
    index, sidx = load_index(args.index)
    for name in args.names:
        print(f"{name}:")
        for e in sidx.lookup_doc(name):
            print(
                f"  source  {e['file']}:{e['line']}  {e['name']}  {e['units']}  {e['time_step']}  {e['store']}  key={e['key']}"
            )
        rx = doc_pattern_regex(name)
        for e in index["docs"]:
            if rx.match(e["name"]) or doc_pattern_regex(e["name"]).match(name):
                print(f"  docs    {e['file']}:{e['line']}  [{e['object']}]  {e['name']} [{e['units']}]")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("index", help="Build the JSON index from an EnergyPlus checkout")
    p.add_argument("--ep-src", default=str(REPO_ROOT), help="EnergyPlus repository root (default: this checkout)")
    p.add_argument("-o", "--output", required=True)
    p.set_defaults(func=cmd_index)
    p = sub.add_parser("check-docs", help="Check documented outputs against the source")
    p.add_argument("--index", required=True)
    p.set_defaults(func=cmd_check_docs)
    p = sub.add_parser("check-source", help="List produced outputs that are not documented, and unit mismatches")
    p.add_argument("--index", required=True)
    p.add_argument(
        "-v", "--verbose", action="store_true", help="List every undocumented name, not just counts per file"
    )
    p.set_defaults(func=cmd_check_source)
    p = sub.add_parser(
        "check-attribution", help="List outputs documented under an object other than the one producing them"
    )
    p.add_argument("--index", required=True)
    p.set_defaults(func=cmd_check_attribution)
    p = sub.add_parser("lookup", help="Show where output variable names are produced and documented")
    p.add_argument("--index", required=True)
    p.add_argument("names", nargs="+")
    p.set_defaults(func=cmd_lookup)
    args = parser.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
