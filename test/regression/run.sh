#!/usr/bin/env bash
# Build a jetAnalysis source tree and run the regression cases on the sliced inputs.
#
#   run.sh <sourceDir|git-revision> <outDir> [case ...]
#
# <sourceDir> is built as is (e.g. the working tree: ../..). A git revision (HEAD, a85bf2a, ...) is
# exported with `git archive` into <outDir>/src first, so the reference never depends on the working tree.
# Outputs: <outDir>/exe/<case>.root and <case>.log. Runtime inputs (aux_files) always come from this checkout.
# The reader_* cases run readerCheck (readerCheck.cxx): ForestReader alone, with what it reads histogrammed. They are
# skipped for sources older than the per-tree readers (no interface/ForestTrees.h).
# Inputs: data/inputs/*.root, made once with sliceForest.C (see README.md); reader_list reads a list of them.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
inputs=${REGRESSION_INPUTS:-$here/data/inputs}
jobs=${REGRESSION_JOBS:-4}

# case name -> executable, input slice, extra arguments (after "input output")
declare -A CASES=(
    [pp_data]="ppDijetAna pp_data 0 5360"
    [pp_data_1vtx]="ppDijetAna pp_data 0 5360 1"
    [pp_mc]="ppDijetAna pp_mc 1 5360"
    [OO_data]="OODijetAna OO_data 0 0"
    [OO_mc]="OODijetAna OO_mc 1 1"
    [pPb_data]="pPbDijetAna pPb_data 0 0 0 -100 100"
    [pPb_mc]="pPbDijetAna pPb_mc 1 1 1 220 280"
    # [PbPb_mc]="PbPbDijetAna PbPb_mc 1"  # PbPbDijetAna crashes in HistoManagerDiJet::init (binning not set by the driver)
    [reader_pp_data]="readerCheck pp_data pp_data"
    [reader_pp_mc]="readerCheck pp_mc pp_mc"
    [reader_OO_data]="readerCheck OO_data OO_data"
    [reader_OO_mc]="readerCheck OO_mc OO_mc"
    [reader_pPb_data]="readerCheck pPb_data pPb_data"
    [reader_pPb_mc]="readerCheck pPb_mc pPb_mc"
    [reader_PbPb_mc]="readerCheck PbPb_mc PbPb_mc"
    # the calibrations no driver case runs: JEC uncertainty, extra pPb JES, JER up/down (with the pPb JEC)
    [reader_pPb_data_jeu_up]="readerCheck pPb_data pPb_data jeu_up"
    [reader_pPb_data_jeu_down]="readerCheck pPb_data pPb_data jeu_down"
    [reader_pPb_data_jes]="readerCheck pPb_data pPb_data jes"
    [reader_pPb_mc_jer_up]="readerCheck pPb_mc pPb_mc jer_up"
    [reader_pPb_mc_jer_down]="readerCheck pPb_mc pPb_mc jer_down"
    # a file list, the input form of grid jobs (written below as <outDir>/pp_list.txt)
    [reader_list]="readerCheck pp_list.txt pp_data"
)

if [[ $# -lt 2 ]]; then
    echo "usage: $0 <sourceDir|git-revision> <outDir> [case ...]"
    echo "cases: ${!CASES[*]}"
    exit 1
fi
source=$1
mkdir -p "$2"
out=$(cd "$2" && pwd)
shift 2
cases=("$@")
[[ ${#cases[@]} -eq 0 ]] && cases=($(printf '%s\n' "${!CASES[@]}" | sort))

if [[ -d $source ]]; then
    src=$(cd "$source" && pwd)
else
    src=$out/src
    mkdir -p "$src"
    git -C "$repo" archive "$source" | tar -x -C "$src"
    git -C "$repo" rev-parse "$source" > "$out/revision"
fi

# REGRESSION_ASAN=1: build everything with AddressSanitizer (use-after-free, double delete, out-of-bounds) and count its
# errors per case; leak reports are off (ROOT itself leaks). Use a separate <outDir>: the build flags differ
asanFlags=()
cmakeArgs=()
if [[ ${REGRESSION_ASAN:-0} == 1 ]]; then
    asanFlags=(-fsanitize=address -fno-omit-frame-pointer -g)
    cmakeArgs=(-DCMAKE_CXX_FLAGS="${asanFlags[*]}" -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address -DCMAKE_SHARED_LINKER_FLAGS=-fsanitize=address)
    export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
fi

echo "building $src -> $out/build${asanFlags:+ (AddressSanitizer)}"
cmake -S "$src" -B "$out/build" -G Ninja "${cmakeArgs[@]}" > "$out/cmake.log" 2>&1 || { tail -20 "$out/cmake.log"; exit 1; }
ninja -C "$out/build" > "$out/build.log" 2>&1 || { grep -m 20 -A 5 "error" "$out/build.log"; exit 1; }

if [[ -f $src/interface/ForestTrees.h ]]; then
    g++ -O2 -Wall -Wextra "${asanFlags[@]}" $(root-config --cflags) -I"$src/interface" "$here/readerCheck.cxx" -o "$out/build/readerCheck" \
        -L"$out/build" -lJetAnalysis -Wl,-rpath,"$out/build" $(root-config --libs) >> "$out/build.log" 2>&1 ||
        { grep -m 20 -A 5 "error" "$out/build.log"; exit 1; }
else
    echo "readerCheck skipped: $src has no interface/ForestTrees.h"
    filtered=()
    for c in "${cases[@]}"; do [[ $c == reader_* ]] || filtered+=("$c"); done
    cases=("${filtered[@]}")
fi
echo "compiler warnings: $(grep -c 'warning:' "$out/build.log")  (details: $out/build.log)"

# the executables read ../aux_files and ../PbPb_TrackingEfficiencies relative to their working directory
ln -sfn "$repo/aux_files" "$out/aux_files"
ln -sfn "$repo/PbPb_TrackingEfficiencies" "$out/PbPb_TrackingEfficiencies"
mkdir -p "$out/exe"
# reader_list: a comment line, a file that does not exist, a file without the HLT, skim and rho trees the pp_data
# configuration reads (pp_mc), and the pp_data slice twice, once in the "path nEvents" form. Only the two pp_data
# entries are read: 200k events
cat > "$out/pp_list.txt" << LIST
# readerCheck file list (lines without .root are ignored)
$inputs/pp_data.root
$inputs/does_not_exist.root
$inputs/pp_mc.root
$inputs/pp_data.root 100000
LIST
export LD_LIBRARY_PATH="$out/build:${LD_LIBRARY_PATH:-}"

runCase() {
    local name=$1 exe=$2 input=$3
    shift 3
    cd "$out/exe"
    local t0=$SECONDS status=0 file=$inputs/$input.root
    [[ $input == *.txt ]] && file=$out/$input
    "$out/build/$exe" "$file" "$name.root" "$@" > "$name.log" 2>&1 || status=$?
    local asan=""
    grep -q "ERROR: AddressSanitizer" "$name.log" && asan="  AddressSanitizer error (see $name.log)"
    printf '%-26s exit %-3s %4ss%s\n' "$name" "$status" "$((SECONDS - t0))" "$asan"
}
export -f runCase
export out inputs

for c in "${cases[@]}"; do
    [[ -n ${CASES[$c]:-} ]] || { echo "unknown case $c"; exit 1; }
    echo "$c ${CASES[$c]}"
done | xargs -P "$jobs" -L 1 bash -c 'runCase "$@"' _
