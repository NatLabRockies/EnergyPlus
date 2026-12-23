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

"""Supply the wheel version from CMake and any release tag on this commit."""

import os
import re
import shutil
import subprocess
from email.parser import Parser
from pathlib import Path

from packaging.version import InvalidVersion, Version


def dynamic_metadata(settings, project):
    root = Path(__file__).resolve().parents[1]
    cmake = (root / "cmake" / "Version.cmake").read_text(encoding="utf-8")
    parts = dict(re.findall(r"^set\(CMAKE_VERSION_(MAJOR|MINOR|PATCH)\s+(\d+)\)", cmake, re.MULTILINE))
    base = ".".join(parts[key] for key in ("MAJOR", "MINOR", "PATCH"))

    ref = os.environ.get("GITHUB_REF", "")
    selected_tag = ref.removeprefix("refs/tags/") if ref.startswith("refs/tags/") else None
    test_release_id = os.environ.get("ENERGYPLUS_TESTPYPI_RELEASE_ID")
    if test_release_id and (not selected_tag or not test_release_id.isdecimal()):
        raise ValueError("TestPyPI builds require a release tag and numeric release ID")
    if (root / ".git").exists() and shutil.which("git"):
        pattern = "*" if test_release_id else "v[0-9]*"
        tags = subprocess.check_output(
            ["git", "tag", "--points-at", "HEAD", "--list", pattern], cwd=root, text=True
        ).splitlines()
        # A final release and its last RC can both point at the same commit.
        if selected_tag is not None:
            if selected_tag not in tags:
                raise ValueError(f"Release tag {selected_tag} is missing or does not point at HEAD")
            # Each disposable fork release needs a distinct version, even for repeated engine builds.
            if test_release_id and project["name"] != "energyplus":
                return {"version": f"{base}.dev{test_release_id}"}
            tags = [selected_tag]
    elif selected_tag is not None:
        raise ValueError(f"Cannot verify {ref} without a Git checkout")
    elif (root / "PKG-INFO").is_file():
        # An unpacked sdist carries the version determined on the tagged checkout.
        with (root / "PKG-INFO").open(encoding="utf-8") as stream:
            tags = [Parser().parse(stream, headersonly=True)["Version"]]
    else:
        return {"version": base}

    versions = set()
    for tag in tags:
        # EnergyPlus has also issued revised candidates such as v26.2.0-RC3.1.
        normalized = re.sub(r"(rc\d+)\.(\d+)$", r"\1.post\2", tag, flags=re.IGNORECASE)
        try:
            version = Version(normalized)
        except InvalidVersion:
            # Some upstream test releases use descriptive tags such as v26.2.0_WithPyReadVars_3.
            if test_release_id:
                return {"version": f"{base}.dev{test_release_id}"}
            if tag == selected_tag:
                raise
            continue
        if version.base_version != base:
            raise ValueError(f"Release tag {tag} does not match EnergyPlus {base}")
        versions.add(version)
    if len(versions) > 1:
        raise ValueError("Multiple release versions point at HEAD. Set GITHUB_REF to the intended refs/tags/<tag>")
    return {"version": str(versions.pop()) if versions else base}
