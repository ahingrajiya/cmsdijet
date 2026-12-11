#!/usr/bin/env bash
# Compare the outputs of two run.sh directories case by case.
#
#   compare.sh <refOutDir> <newOutDir> [case ...]
#
# Exit status 0 only if every case is bit-identical.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
ref=$1 new=$2
shift 2
cases=("$@")
if [[ ${#cases[@]} -eq 0 ]]; then
    cases=($(cd "$ref/exe" && ls *.root | sed 's/\.root$//'))
fi

root -l -b -q -e ".L $here/compareOutputs.C+" > /dev/null 2>&1
failed=0
for c in "${cases[@]}"; do
    echo "== $c"
    if [[ ! -f $new/exe/$c.root ]]; then
        echo "  missing $new/exe/$c.root"
        failed=1
        continue
    fi
    out=$(root -l -b -q "$here/compareOutputs.C+(\"$ref/exe/$c.root\", \"$new/exe/$c.root\")" 2>&1 | grep -v "^Processing\|^(int)\|^$")
    echo "$out"
    grep -q "RESULT: IDENTICAL" <<< "$out" || failed=1
done
[[ $failed -eq 0 ]] && echo "ALL CASES IDENTICAL" || echo "DIFFERENCES FOUND"
exit $failed
