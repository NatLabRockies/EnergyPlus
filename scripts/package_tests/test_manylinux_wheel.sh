#!/usr/bin/env bash
# From the repository root:
#   bash scripts/package_tests/test_manylinux_wheel.sh path/to/repaired.whl SOURCE_REVISION [DISTRIBUTION]
set -euo pipefail

if (( $# < 2 || $# > 3 )); then
    echo "Usage: $0 WHEEL SOURCE_REVISION [DISTRIBUTION]" >&2
    exit 2
fi
wheel=$(realpath -- "$1")
revision=$(git rev-parse --verify --end-of-options "$2^{commit}")
distribution=${3:-energyplus}
name=${wheel##*/}
if [[ ! -f $wheel || ! $name =~ ^"${distribution//-/_}"-([0-9]+\.[0-9]+\.[0-9]+)[^-]*-py3-none-manylinux_2_28_x86_64\.whl$ ]]; then
    echo "Expected a repaired manylinux_2_28_x86_64 EnergyPlus wheel: $wheel" >&2
    exit 1
fi
expected_version="EnergyPlus, Version ${BASH_REMATCH[1]}-$(git rev-parse --short=10 "$revision")"

fixture_dir=$(mktemp -d)
trap 'rm -rf -- "$fixture_dir"' EXIT
git show "$revision:testfiles/Minimal.idf" > "$fixture_dir/Minimal.idf"

cat > "$fixture_dir/acceptance.sh" <<'ACCEPTANCE'
set -euo pipefail
baseline=$(getconf GNU_LIBC_VERSION)
printf 'Acceptance platform: %s, %s\n' "$(uname -m)" "$baseline"
[[ $(uname -m) == x86_64 && $baseline == "glibc 2.28" ]]
sha256sum "/wheelhouse/$1"

/opt/python/cp312-cp312/bin/python -m venv venv
export PATH="$PWD/venv/bin:$PATH"
python --version
python -m pip --isolated install --no-index --find-links=/wheelhouse "$3"

[[ $(command -v energyplus) == "$PWD/venv/bin/energyplus" ]]
actual_version=$(energyplus --version)
printf '%s\n' "$actual_version"
if [[ $actual_version != "$2" ]]; then
    echo "Expected engine version: $2" >&2
    exit 1
fi

energyplus --convert -d cli-output Minimal.idf
energyplus -d epjson-output cli-output/Minimal.epJSON
python - <<'PYTHON'
from pyenergyplus.api import EnergyPlusAPI

api = EnergyPlusAPI()
state = api.state_manager.new_state()
try:
    result = api.runtime.run_energyplus(state, ["-d", "api-output", "Minimal.idf"])
finally:
    api.state_manager.delete_state(state)
if result != 0:
    raise SystemExit(f"EnergyPlus API returned {result}")
PYTHON

for output in cli-output epjson-output api-output; do
    grep -FH "EnergyPlus Completed Successfully" "$output/eplusout.end"
done
if energyplus missing-input.idf > missing-input.log 2>&1; then
    echo "EnergyPlus unexpectedly accepted a missing input" >&2
    exit 1
else
    status=$?
    grep -F 'missing-input.idf' missing-input.log
    printf 'Missing input exit status: %d\n' "$status"
fi
ACCEPTANCE

# Stream the two inputs and the test to Docker so a remote daemon can run the same check.
image=quay.io/pypa/manylinux_2_28_x86_64@sha256:a68affc83eb85ea2d53c3ae9a72166148da53633b0a0e78b09b4ada08d958f5e
printf 'Testing %s from %s\n' "$name" "$revision"
tar -cf - -C "$fixture_dir" Minimal.idf acceptance.sh -C "$(dirname "$wheel")" "$name" |
    docker run --rm -i --platform linux/amd64 --network none --read-only \
        --tmpfs /tmp:rw,exec,nosuid,mode=1777 --tmpfs /wheelhouse:rw,noexec,nosuid,mode=1777 \
        --user "$(id -u):$(id -g)" --entrypoint /usr/bin/env "$image" \
        -i HOME=/tmp PATH=/usr/bin:/bin LC_ALL=C /bin/bash -ec '
            cd "$(mktemp -d)"
            tar -xf -
            mv -- "$1" /wheelhouse/
            exec bash acceptance.sh "$@"
        ' acceptance "$name" "$expected_version" "$distribution"
