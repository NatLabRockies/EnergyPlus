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

"""Check release version selection independently of an EnergyPlus compilation."""

import os
import subprocess

import pytest
import wheel_version


@pytest.fixture
def git(tmp_path, monkeypatch):
    cmake = tmp_path / "cmake"
    cmake.mkdir()
    (cmake / "Version.cmake").write_text(
        "set(CMAKE_VERSION_MAJOR 26)\nset(CMAKE_VERSION_MINOR 2)\nset(CMAKE_VERSION_PATCH 0)\n", encoding="utf-8"
    )
    monkeypatch.setattr(wheel_version, "__file__", str(cmake / "wheel_version.py"))
    monkeypatch.delenv("GITHUB_REF", raising=False)
    monkeypatch.delenv("ENERGYPLUS_TESTPYPI_RELEASE_ID", raising=False)

    def run(*args):
        subprocess.run(["git", *args], cwd=tmp_path, check=True, capture_output=True)

    monkeypatch.setenv("GIT_CONFIG_GLOBAL", os.devnull)
    monkeypatch.setenv("GIT_CONFIG_NOSYSTEM", "1")
    run("init", "--quiet")
    run("config", "user.name", "Test")
    run("config", "user.email", "test@example.invalid")
    run("commit", "--allow-empty", "-m", "Fixture")
    return run


def test_rc_and_final_tags_on_the_same_commit(git, monkeypatch):
    assert wheel_version.dynamic_metadata({}, {})["version"] == "26.2.0"

    git("tag", "v26.2.0-RC3.1")
    assert wheel_version.dynamic_metadata({}, {})["version"] == "26.2.0rc3.post1"

    git("tag", "v26.2.0")
    with pytest.raises(ValueError, match="Multiple release versions"):
        wheel_version.dynamic_metadata({}, {})
    monkeypatch.setenv("GITHUB_REF", "refs/tags/v26.2.0")
    assert wheel_version.dynamic_metadata({}, {})["version"] == "26.2.0"
    monkeypatch.setenv("GITHUB_REF", "refs/tags/v26.2.0-RC3.1")
    assert wheel_version.dynamic_metadata({}, {})["version"] == "26.2.0rc3.post1"


def test_mismatched_release_tag(git, monkeypatch):
    git("tag", "v26.1.0")
    monkeypatch.setenv("GITHUB_REF", "refs/tags/v26.1.0")
    with pytest.raises(ValueError, match="does not match EnergyPlus"):
        wheel_version.dynamic_metadata({}, {})


def test_missing_or_wrong_commit_release_tag(git, monkeypatch):
    monkeypatch.setenv("GITHUB_REF", "refs/tags/v26.2.0-RC1")
    with pytest.raises(ValueError, match="does not point at HEAD"):
        wheel_version.dynamic_metadata({}, {})

    git("tag", "v26.2.0-RC1")
    git("commit", "--allow-empty", "-m", "Later")
    git("tag", "v26.2.0")
    with pytest.raises(ValueError, match="does not point at HEAD"):
        wheel_version.dynamic_metadata({}, {})


def test_release_without_git(git, monkeypatch):
    monkeypatch.setenv("GITHUB_REF", "refs/tags/v26.2.0-RC1")
    monkeypatch.setattr(wheel_version.shutil, "which", lambda name: None)
    with pytest.raises(ValueError, match="Cannot verify"):
        wheel_version.dynamic_metadata({}, {})


@pytest.mark.parametrize(
    ("project", "tag", "version"),
    [
        ("energyplus", "v26.2.0-RC1", "26.2.0rc1"),
        ("energyplus", "v26.2.0", "26.2.0"),
        ("energyplus", "v26.2.0_WithPyReadVars_3", "26.2.0.dev123"),
        ("mitchute-energyplus-sandbox", "v26.2.0", "26.2.0.dev123"),
        ("mitchute-energyplus-sandbox", "trial", "26.2.0.dev123"),
    ],
)
def test_testpypi_release_version(git, monkeypatch, project, tag, version):
    monkeypatch.setenv("GITHUB_REF", f"refs/tags/{tag}")
    monkeypatch.setenv("ENERGYPLUS_TESTPYPI_RELEASE_ID", "123")
    with pytest.raises(ValueError, match="does not point at HEAD"):
        wheel_version.dynamic_metadata({}, {"name": project})
    git("tag", tag)
    assert wheel_version.dynamic_metadata({}, {"name": project})["version"] == version
