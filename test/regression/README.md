# Regression test

Checks that a code change leaves the analysis output unchanged, histogram bin by histogram bin
(exact equality: contents, errors, entries, stats; THnSparse bins matched by coordinates).

Each case runs one driver on a small slice of a local forest:

| case           | driver       | input slice (events)                                     | arguments          |
|----------------|--------------|----------------------------------------------------------|--------------------|
| `pp_data`      | ppDijetAna   | pp5360/HiForestMiniAOD_10.root (100k, minimum bias)      | `0 5360`           |
| `pp_data_1vtx` | ppDijetAna   | same                                                     | `0 5360 1`         |
| `pp_mc`        | ppDijetAna   | pp5360/pp_PythiaMC_5360_part_129.root (50k)              | `1 5360`           |
| `OO_data`      | OODijetAna   | oofile/HiForestMiniAOD_1.root (50k)                      | `0 0`              |
| `OO_mc`        | OODijetAna   | oofile/Merged_OO_PHMC_5360_70.root (20k, PYTHIA+HIJING)  | `1 1`              |
| `pPb_data`     | pPbDijetAna  | pPb_files/HiForest_pPb_DATA_HM250_pgoing_1003.root (all) | `0 0 0 -100 100`   |
| `pPb_mc`       | pPbDijetAna  | pPb_files/HiForestSkim_pPb_MC_pthat220_Pbgoing_embedded.root (10k, JER smearing on) | `1 1 1 220 280` |

The `PbPb_mc` driver case is disabled: PbPbDijetAna crashes in `HistoManagerDiJet::init` before reading events
(`reader_PbPb_mc` reads that slice without it, see below).

The `reader_<input>` cases run `readerCheck` ([readerCheck.cxx](readerCheck.cxx)) on each slice: ForestReader alone, with a
fixed configuration that reads every tree the slice has (tracks with the drivers' track cuts, gen particles, vertices,
triggers, filters, rho, jets; no JEC, no event selection), and histograms of what it returns. They cover what the
analysis does not store, e.g. the OO reconstructed tracks and multiplicity, which no OO analysis histogram uses yet.
`reader_PbPb_mc` (pbpb_files/HiForestAOD_PbPb2018_MC_7174.root, 3k events) has the PbPb driver's JEC, jet ID type 1,
track-quality cuts and hiBin shift: it covers hiBin read from the forest, which no driver case does.
`run.sh` builds `readerCheck` against the built library and skips these cases for sources without `interface/ForestTrees.h`.

Five more `readerCheck` cases run the jet calibrations no driver case runs, each with the pPb JEC files of pPbDijetAna:

| case                       | slice    | what is on                                                     |
|----------------------------|----------|----------------------------------------------------------------|
| `reader_pPb_data_jeu_up`   | pPb_data | JEC uncertainty up                                             |
| `reader_pPb_data_jeu_down` | pPb_data | JEC uncertainty down                                           |
| `reader_pPb_data_jes`      | pPb_data | extra pPb JES (akCs4PF jets; the driver's ak4PF jets skip it)   |
| `reader_pPb_mc_jer_up`     | pPb_mc   | JER smearing up (`reader_pPb_mc` has nominal, without JEC)     |
| `reader_pPb_mc_jer_down`   | pPb_mc   | JER smearing down                                              |

`reader_list` runs `readerCheck` (pp_data configuration) on a file list, the input form of grid jobs, which `run.sh`
writes as `<outDir>/pp_list.txt`: a comment line, a file that does not exist, a file without the HLT, skim and rho trees
(the pp_mc skim), and the pp_data slice twice, once as `path nEvents`. Both missing-file cases are skipped when the chain
is set up, so 200k events are read across a file boundary.

Everything large lives in `data/` (git-ignored).

## Usage

```bash
# once: cut the input slices (paths relative to ~/analysis)
root -l -b -q 'sliceForest.C+("/home/abhishek/analysis/pp5360/HiForestMiniAOD_10.root", "data/inputs/pp_data.root", 100000)'
# ... same for the other cases, see the table

# reference from a git revision (exported with git archive, independent of the working tree)
./run.sh HEAD data/ref

# the working tree
./run.sh ../.. data/new

# compare; exit status 0 only if every case is identical
./compare.sh data/ref data/new
```

`run.sh` builds with CMake/Ninja into `<outDir>/build`, runs the cases 4 at a time
(`REGRESSION_JOBS`), and writes `<outDir>/exe/<case>.root` and `<case>.log`.
A run of all cases takes about 45 s including the build.

Memory errors (use after free, double delete, out of bounds) do not show up in the histograms. To look for them, build
and run everything with AddressSanitizer, into its own directory (the build flags differ); a case with an error is flagged
in the summary, and the outputs should still compare identical:

```bash
REGRESSION_ASAN=1 ./run.sh ../.. data/asan     # about 2 min; leak reports are off (ROOT itself leaks)
./compare.sh data/ref_hm data/asan
```

A change that is meant to alter the physics (a bug fix) shows up as differences; check that
only the expected histograms move, then take a new reference.

References kept in `data/` (each is the reference for the steps after it):

| reference    | code                                                                                    |
|--------------|-----------------------------------------------------------------------------------------|
| `ref`        | HEAD a85bf2a                                                                            |
| `ref_bugfix` | ForestReader bug fixes (JER seed, hiBin 0-199, JEU down, JES, missing JEC/JEU files)     |
| `ref_trees`  | per-tree branch readers; MiniAOD track highPurity read (pp reco multiplicity no longer 0); reader_* cases |
| `ref_chain`  | ForestChain; all 20 cases, readerCheck with hJetRawPt, hHiBinShifted, hImpactParameter    |
| `ref_hm`     | HistoManagerDiJet registry: pp_mc and pPb_mc gain 4 histograms (only `exe/` kept)           |
| `ref_cmeta`  | ref-jet mid-rapidity selection in the CM frame: pPb_mc changes in one histogram (only `exe/` kept) |

`reader_list` was added to `ref_trees` afterwards, run with the per-tree-reader code (before ForestChain), so `ref_trees`
holds 14 cases. ForestChain (file list, file checks, reading in step) is bit-identical to `ref_trees`.
`ref_chain` was then taken with the ForestChain code, before JetCalibration/JetId/Centrality: it adds `reader_PbPb_mc`, the
five calibration cases and three readerCheck histograms (the 14 older cases are otherwise identical to `ref_trees`).
The JetCalibration / JetId / Centrality split, the unique_ptr ownership step in the reader, and the ownership change in
Event, BaseReader, Manager and the drivers are bit-identical to `ref_chain` (the last two also clean under
AddressSanitizer, including the drivers now deleting the Manager, reader, analysis and output file at exit).
The Event clean-up (unused constructor and never-set vx/vy/overscaled-jet fields removed, defaults in the class,
trigger/filter lists returned by reference) is bit-identical to `ref_chain` and clean under AddressSanitizer.
The HistoManagerDiJet registry (each histogram booked with its folder and save condition; writeOutput writes what was
booked) leaves every `ref_chain` object identical and adds four that were filled but never written:
`Jets/hGenLeadPtvsHiHFPlus_WithDijet_W` (MC, saveGenDijet) and `Quenching/hLeadPtVs{Reco,Ref,Gen}Xj_W` (MC, saveQuenching),
in `pp_mc` and `pPb_mc`. `ref_hm` was taken then. Clean under AddressSanitizer.

The drivers never turn on the QA and tracking groups, so the save conditions were also checked with `hmSweep.cxx`:
it books, projects and writes for 4 systems x data/MC x 18 HistoConfig settings and lists every object written (name,
cycle, class, title, binning, Sumw2). Build it against two builds of the library and diff the listings:

```bash
g++ -O1 -o sweepA hmSweep.cxx -I<A>/interface $(root-config --cflags --libs) -L<A build> -lJetAnalysis -Wl,-rpath,<A build>
./sweepA a.txt > /dev/null     # same for B; then: diff a.txt b.txt   (about 30 s each)
```

Old vs registry: identical except the four histograms above (whenever their group is on, MC) and the second cycle
`;2` of `Quenching/hGenQuenching_W` and `hGenQuenching_WithDijet_W`, which the old code wrote twice when both
saveQA and saveQuenching were on. Within a folder the objects are now in booking order.

Against `ref_hm`, bit-identical and clean under AddressSanitizer:
- ROOT typedefs (`Float_t`, `Int_t`, `Bool_t`, `kTRUE`, ...) replaced by the C++ types they stand for (`long long`, not
  `int64_t`, for `Long64_t`), in every file the modernization touches;
- jets and tracks held by value: `std::vector<RecoJet>` etc. in Event, no TObject base, defaults in the class;
  `TrackTreeData::makeTrack` returns a `Track`; the cuts still take pointers (`pass(&jet)`).
- DiJetAnalysis split into short functions (processEvent, processRecoJets, processGenJets, RecoCorrectedMultiplicity).
  The driver cases leave several paths off (tracking closures, average pT, multiplicity types 1 and 2, the QA and
  tracking save groups), so this step was also checked on scratch copies of the tree, before and after, whose
  drivers turn those on and save every histogram group: identical. Still never run: PbPb, multiplicity type 3,
  a missing tracking-efficiency table, the debug and verbose printout. To repeat that kind of check, copy
  `CMakeLists.txt src interface PbPb_TrackingEfficiencies` to a scratch folder, edit its drivers, and give that
  folder to `run.sh` as the source directory.

Physics fix on top of `ref_hm`: the ref-jet mid-rapidity selection (`hSelectedInclusiveRefJetsMidRapidity_W`) cut on
the lab-frame eta while reco and gen cut on the CM eta. With the CM eta, `pPb_mc`'s
`Projections/hSelectedInclusiveRefJetPt_MidRapidity_W` goes from 16504 to 17136 entries (reco 17102, gen 17153); every
other object in every case is identical (no other system has a boost). `ref_cmeta` was taken then.
The ref-jet eta and phi are not read from a `refeta`/`refphi` branch: the reader takes them from the gen jet whose pT
equals `refpt`. In the inputs every matched reco jet above 30 GeV finds that gen jet; the ones that do not have `refpt`
at or below the forest's gen-jet threshold (10 GeV in the pp/OO skims, 20 GeV in PbPb) and keep eta = -999, which
fails every eta cut. `pPb_mc` with the `refeta` branch removed gives output identical to the normal input
(driver and readerCheck).

Build clean-up, bit-identical to `ref_cmeta`: the library, dictionary and executables build with `-Wall -Wextra` and
no warnings (31 before); `run.sh` builds readerCheck with the same flags and prints the number of compiler warnings
after the build (keep it at 0). The compiler flags are otherwise the same: ROOT's flags once instead of twice, no
`-masm=intel` (the objdump listings are now `cmake -DJETANA_ASM_DUMP=ON`). Clean under AddressSanitizer.

Cut classes and tracking efficiency, bit-identical to `ref_cmeta`, clean under AddressSanitizer, and identical in the
extended check (all histogram groups, tracking closures, in-jet multiplicity, average pT, multiplicity types 1/2/4;
scratch trees as above):
- EventCut/JetCut/TrackCut: setters by value, `pass()` takes a reference (TrackCut's RecoPass/GenPass became `pass`
  overloads), `setMultiplicty` renamed `setMultiplicity`. EventCut now applies its centrality, lumi and pT-hat-weight
  ranges (stored but never checked before; open by default) and drops the vertex-shift/radius setters (the Event has no
  vertex x, y). `ForestReader::finish` prints the passed/failed event counts. `init()` throws when the track cut uses
  chi2/hits/calorimeter/MVA cuts and `ForestConfig::readTrackQuality` is off (those values would all read 0).
- TrackingEfficiency: the tables are taken out of their files into memory (the files are closed, gDirectory is left as
  it was); a missing file or histogram, or a pPb generator other than EPOS/HIJING, throws. Fixed on the way: the pPb
  HIJING table was loaded into one pointer and read through another (null: would crash; EPOS is what the driver uses),
  and the OO |eta| bound used the integer `abs` (|eta| < 3 passed; the reader's track cut already stops those tracks).
- HistoManagerDiJet::book takes each histogram out of gDirectory, so the file current at booking time no longer owns it.

Logging (interface/Log.h), bit-identical to `ref_cmeta`, clean under AddressSanitizer, identical in the extended
check: every setup step prints `========== <step> ==========` ... `---------- <step>: done`; warnings and errors go to
stderr as `Warning in <where>: ...` / `Error in <where>: ...` (ROOT's format). Per-event debug lines stay behind each
class's debug/verbose flag; two debug lines that printed nothing (a bare `Form()`) now print. Behaviour on error paths
only: a missing dijet weight table, histogram or weight type now throws (was: weight 1 or 0 for every event, with one
message); OO with fewer than two tracking tables throws; the pPb and pp drivers check the argument count (too few
arguments crashed, exit 139); pp no longer prints a "table not found" error, as pp needs no tracking table.

`OO_data` passes no event: `HLT_MinimumBiasHF_OR_BptxAND_v1` never fires in that slice (0 of 50000), so the OO data
driver case only checks that the code runs; readerCheck (`reader_OO_data`, AcceptAll) still covers the OO data reading.

The `pp_mc` and `OO_mc` inputs are skims without `highPurity` (every track is taken as high purity);
`pp_data` and `OO_data` are forests with it. `init()` prints, per tree, the branches read, missing and skipped.
