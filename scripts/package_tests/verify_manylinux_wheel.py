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

"""Check the repaired Linux wheel against the PythonWheel component and inspect its ELF dependencies."""

import configparser
import os
import re
import subprocess
import sys
import tempfile
from email.parser import BytesParser
from pathlib import Path
from zipfile import ZipFile

from packaging.utils import canonicalize_name, parse_wheel_filename


def verify_elf(binary: Path, install_dir: Path) -> None:
    def inspect(*args):
        env = {**os.environ, "LC_ALL": "C", "LD_LIBRARY_PATH": "", "LD_PRELOAD": ""}
        return subprocess.check_output([*args, str(binary)], env=env, text=True, stderr=subprocess.STDOUT)

    dynamic = inspect("readelf", "--dynamic", "--wide")
    for paths in re.findall(r"\((?:RPATH|RUNPATH)\).*?\[(.*?)\]", dynamic):
        for entry in paths.split(":"):
            origin, _, suffix = entry.partition("/")
            resolved = (binary.parent / suffix).resolve()
            if origin not in {"$ORIGIN", "${ORIGIN}"} or not resolved.is_relative_to(install_dir):
                raise ValueError(f"{binary.name} has a non-relocatable library path: {entry!r}")
    for library in re.findall(r"\(NEEDED\).*?\[(.*?)\]", dynamic):
        if "/" in library:
            raise ValueError(f"{binary.name} names a library by path: {library}")

    dependencies = inspect("ldd")
    if "not found" in dependencies or "libpython" in dependencies:
        raise ValueError(f"{binary.name} has an unresolved or Python dependency:\n{dependencies}")
    symbols = inspect("readelf", "--dyn-syms", "--wide")
    if re.search(r"\b(?:UND\s+_?Py\w+|PyInit_\w+)", symbols):
        raise ValueError(f"{binary.name} uses the CPython extension ABI")
    print(f"{binary.relative_to(install_dir)}\n{dependencies}", end="")


def verify(wheel: Path, manifest: Path, expected_distribution: str = "energyplus") -> None:
    expected_tag = "py3-none-manylinux_2_28_x86_64"
    distribution, version, _, tags = parse_wheel_filename(wheel.name)
    if distribution != canonicalize_name(expected_distribution) or {str(tag) for tag in tags} != {expected_tag}:
        raise ValueError(f"Unexpected wheel name: {wheel.name}")

    # The CMake manifest lists absolute paths under scikit-build-core's temporary platlib prefix.
    staged = [Path(entry) for entry in manifest.read_text().splitlines()]
    package = Path(os.path.commonpath(staged))
    if package.name != "energyplus":
        raise ValueError(f"Expected a single energyplus package in the PythonWheel manifest, got {package}")
    expected = {path.relative_to(package.parent).as_posix() for path in staged}
    runtime = "energyplus/_runtime/"
    executable = runtime + "energyplus"
    library = runtime + "libenergyplusapi.so"
    required = {
        "energyplus/__init__.py",
        "energyplus/api.py",
        "energyplus/cli.py",
        executable,
        library,
        runtime + "Energy+.idd",
        runtime + "Energy+.schema.epJSON",
        runtime + "licenses/LICENSE.txt",
    }
    if not required <= expected:
        raise ValueError(f"Incomplete PythonWheel manifest: {sorted(required - expected)}")

    with ZipFile(wheel) as archive, tempfile.TemporaryDirectory() as tmp:
        files = {name for name in archive.namelist() if not name.endswith("/")}
        (wheel_metadata,) = [name for name in files if name.endswith(".dist-info/WHEEL")]
        dist_info = wheel_metadata.rsplit("/", 1)[0]
        packaged = {name for name in files if not name.startswith(dist_info + "/")}
        if expected != packaged:
            raise ValueError(f"Missing: {sorted(expected - packaged)}; unexpected: {sorted(packaged - expected)}")
        metadata = BytesParser().parsebytes(archive.read(wheel_metadata))
        if metadata.get_all("Tag") != [expected_tag] or metadata["Root-Is-Purelib"] != "false":
            raise ValueError(f"Unexpected wheel metadata:\n{metadata}")
        project = BytesParser().parsebytes(archive.read(dist_info + "/METADATA"), headersonly=True)
        if canonicalize_name(project["Name"]) != distribution or project["Version"] != str(version):
            raise ValueError("Wheel filename and project metadata disagree")
        if "Requires-Dist" in project or "Provides-Extra" in project:
            raise ValueError("The base wheel must be installable without dependencies or extras")
        scripts = configparser.ConfigParser()
        scripts.read_string(archive.read(dist_info + "/entry_points.txt").decode())
        if scripts["console_scripts"]["energyplus"] != "energyplus.cli:main":
            raise ValueError("Incorrect energyplus console entry point")
        if not (archive.getinfo(executable).external_attr >> 16) & 0o111:
            raise ValueError("The packaged energyplus is missing its executable bit")

        install_dir = Path(tmp).resolve()
        archive.extractall(install_dir)
        source_dir = Path(__file__).resolve().parents[2]
        build_dir = manifest.resolve().parent
        binaries = set()
        for name in sorted(files):
            binary = install_dir / name
            with binary.open("rb") as stream:
                if stream.read(4) != b"\x7fELF":
                    continue
                contents = stream.read()
            for root in (source_dir, build_dir):
                if b"\0" + os.fsencode(root) + b"/" in contents:
                    raise ValueError(f"{name} embeds an absolute path under {root}")
            binaries.add(name)
            binary.chmod(0o755)
            verify_elf(binary, install_dir)
        if not {executable, library} <= binaries:
            raise ValueError("The packaged executable and API library must both be ELF files")

    print(f"Verified {wheel.name} against {len(expected)} staged files.")


if __name__ == "__main__":
    verify(Path(sys.argv[1]), Path(sys.argv[2]), *sys.argv[3:])
