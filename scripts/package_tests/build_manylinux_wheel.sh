#!/usr/bin/env bash
# Run from the repository root in PyPA's manylinux_2_28_x86_64 image:
#   mkdir -p wheelhouse
#   docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" -e HOME=/tmp -e GITHUB_REF \
#     -e CMAKE_BUILD_PARALLEL_LEVEL=8 -v "$PWD:/src:ro" -v "$PWD/wheelhouse:/wheelhouse" -w /src \
#     quay.io/pypa/manylinux_2_28_x86_64@sha256:a68affc83eb85ea2d53c3ae9a72166148da53633b0a0e78b09b4ada08d958f5e \
#     bash scripts/package_tests/build_manylinux_wheel.sh /wheelhouse
set -euo pipefail

platform=manylinux_2_28_x86_64
outdir=${1:?Usage: build_manylinux_wheel.sh WHEELHOUSE [DISTRIBUTION]}
distribution=${2:-energyplus}
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

# Third-party diagnostics use __FILE__; keep source and build paths relative in the wheel.
map_flags="-ffile-prefix-map=\"$PWD\"=. -ffile-prefix-map=\"$work/cmake\"=."
export CFLAGS="${CFLAGS:+$CFLAGS }$map_flags"
export CXXFLAGS="${CXXFLAGS:+$CXXFLAGS }$map_flags"

/opt/python/cp312-cp312/bin/python -m venv "$work/frontend"
python="$work/frontend/bin/python"
"$python" -m pip install build
"$python" -m build --wheel --outdir "$work/candidate" -Cbuild-dir="$work/cmake" .

auditwheel repair --plat "$platform" --only-plat --wheel-dir "$work/repaired" "$work"/candidate/*.whl
wheel=("$work"/repaired/*.whl)
auditwheel show "${wheel[@]}"
"$python" scripts/package_tests/verify_manylinux_wheel.py "${wheel[@]}" "$work/cmake/install_manifest_PythonWheel.txt" "$distribution"

mkdir -p "$outdir"
cp "${wheel[@]}" "$outdir/"
