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

import json
import os
import shutil
import subprocess
from pathlib import Path
from unittest.mock import patch

import pytest

SCRIPTS = Path(__file__).resolve().parents[1]
WINDOWS = os.name == "nt"
EXE = ".exe" if WINDOWS else ""


@pytest.fixture
def eso(epclipath, testfiles_dir, tmp_path):
    subprocess.run([epclipath, "-D", testfiles_dir / "1ZoneUncontrolled.idf"], cwd=tmp_path, check=True)
    return tmp_path / "eplusout.eso"


def test_auxiliary_arguments(epclipath, eso, tmp_path):
    eso.rename(tmp_path / "-results.eso")
    result = subprocess.run(
        [epclipath, "auxiliary", "readvars", "list", "-fhourly", "--format=json", "--", "-results.eso"],
        cwd=tmp_path,
        check=True,
        capture_output=True,
        text=True,
    )
    variables = json.loads(result.stdout)
    assert variables
    assert all(v["frequency"] == "Hourly" for v in variables)


def build_product(epclipath, name):
    path = epclipath.parent / name
    if path.is_file():
        return path
    # Multi-config builds keep shared data and external Fortran tools one directory up.
    return epclipath.parent.parent / name


@pytest.fixture
def legacy_install(epclipath, tmp_path):
    install = tmp_path / "install"
    postprocess = install / "PostProcess"
    postprocess.mkdir(parents=True)
    shutil.copy2(build_product(epclipath, "ReadVarsESO" + EXE), postprocess)
    return install


def test_legacy_readvars(legacy_install, eso, tmp_path, monkeypatch):
    control = tmp_path / ("eplusout.inp" if WINDOWS else "selected.rvi")
    control.write_text(f"{eso.name}\nselected.csv\n")
    if WINDOWS:
        shutil.copy2(SCRIPTS / "RunReadESO.bat", legacy_install)
        command = ["cmd", "/d", "/c", r"install\RunReadESO.bat"]
    else:
        shutil.copy2(SCRIPTS / "runreadvars", legacy_install)
        launcher = tmp_path / "runreadvars"
        launcher.symlink_to(Path("install") / "runreadvars")
        monkeypatch.delenv("ENERGYPLUS_DIR", raising=False)
        command = ["bash", launcher, control.name]
    # This installation contains only the standalone converter.
    subprocess.run(command, cwd=tmp_path, check=True)
    assert (tmp_path / "selected.csv").stat().st_size > 0


@pytest.fixture
def meter_model(legacy_install, epclipath, testfiles_dir, tmp_path, monkeypatch):
    for name in ("Energy+.idd", "ExpandObjects" + EXE):
        shutil.copy2(build_product(epclipath, name), legacy_install)
    (legacy_install / "Energy+.ini").write_text("[program]\ndir=\n")
    shutil.copy2(build_product(epclipath, "HVAC-Diagram" + EXE), legacy_install / "PostProcess")
    monkeypatch.setenv("DDONLY", "Y")
    model = tmp_path / "meter.idf"
    model.write_bytes((testfiles_dir / "1ZoneUncontrolled.idf").read_bytes() + b"\nOutputControl:Files,No,Yes,No;\n")

    if WINDOWS:
        # Let the copied EnergyPlus executable load its build-tree DLLs.
        monkeypatch.setenv("PATH", str(epclipath.parent) + os.pathsep + os.environ["PATH"])
        shutil.copy2(epclipath, legacy_install / "energyplus.exe")
    else:
        monkeypatch.setenv("ENERGYPLUS_DIR", str(legacy_install))
        (legacy_install / "energyplus").symlink_to(epclipath)
    return model


@pytest.mark.parametrize("launcher", ["RunEPlus.bat", "Epl-run.bat"] if WINDOWS else ["runenergyplus"])
def test_legacy_meter_only(launcher, legacy_install, meter_model, tmp_path):
    if WINDOWS:
        shutil.copy2(SCRIPTS / launcher, legacy_install)
        command = ["cmd", "/d", "/c", str(Path("install") / launcher), "meter"]
        if launcher == "Epl-run.bat":
            command += ["meter", "idf", "", "NONE", "N", "nolimit", "N", "N"]
        output = tmp_path
    else:
        command = ["bash", SCRIPTS / "runenergyplus.in", "meter"]
        output = tmp_path / "Output"

    subprocess.run(command, cwd=tmp_path, check=True)
    assert (output / "meterMeter.csv").stat().st_size > 0
    assert not (output / "meter.csv").exists()
    assert "Requested ESO file" not in (output / "meter.rvaudit").read_text()

    meter_model.with_suffix(".rvi").write_text("missing.eso\nselected.csv\n")
    result = subprocess.run(command, cwd=tmp_path)
    assert result.returncode != 0
    assert "Requested ESO file=missing.eso" in (output / "meter.rvaudit").read_text()


def test_eplaunch_meter_only(legacy_install, meter_model, epclipath, monkeypatch):
    monkeypatch.syspath_prepend(str(epclipath.parent / "python_lib"))
    monkeypatch.syspath_prepend(str(SCRIPTS.parent))
    from workflows.energyplus import EnergyPlusWorkflowSI

    workflow = EnergyPlusWorkflowSI()
    workflow.register_standard_output_callback("test", print)
    with patch.object(workflow, "execute_for_callback", wraps=workflow.execute_for_callback) as execute:
        result = workflow.main(
            meter_model.parent, meter_model.name, {"workflow location": str(legacy_install / "workflows")}
        )
    assert result.success, result.message
    assert (meter_model.parent / "meterMeter.csv").stat().st_size > 0
    assert not meter_model.with_suffix(".csv").exists()
    readvars = str(legacy_install / "PostProcess" / ("ReadVarsESO" + EXE))
    assert any(call.args[0][0] == readvars for call in execute.call_args_list)
