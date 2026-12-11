# Analysis configuration (DRAFT, 11 Dec: nothing reads these files yet)

Parked: the JSON configuration is the last change to the code base, made after the code has been tested on the full
sample (user, 11 Dec). Until then the drivers keep their command lines.

One JSON file per collision system and energy (`pPb_8160.json`, `pp_5360.json`, `pp_5020.json`, `OO_5360.json`).
Each file holds every selection, weight parameter, binning and file name the driver sets today, with the values the
drivers set today. PbPb is not covered: `PbPbDijetAna` keeps its command line.

## Running

```
dijetAna <config.json> <sample> <input list or forest> <output.root> [key=value ...]

dijetAna ../config/pPb_8160.json mc_Pbgoing files.txt out.root eventCuts.ptHat=[220,280]
dijetAna ../config/pp_5360.json data files.txt out_1Vtx.root eventCuts.nVertices=[1,1]
dijetAna ../config/pPb_8160.json data_pgoing files.txt out.root jetCorrections.jeu.type=1
```

- **One executable for all systems** (proposed): the four drivers differ only in the settings these files now hold.
  The old drivers stay until the processing scripts are switched over.
- **`<sample>`** picks one block of `samples`. The block adds keys to the rest of the file, merging objects key by key.
  A sample may not set a key the common part already sets (it is an error), so the common part is exactly what all
  samples share and what a sample changes is all in its block.
- **`key=value`** overrides one setting for this job: a dotted path, then a JSON value. Unlike samples, overrides may
  replace anything. Jobs use them for the pT-hat range, a JEU or JER variation, the JER seed or `forest.maxEvents`.
- **Output file:** the resolved configuration (file + sample + overrides) is written to it as a `TNamed` called
  `config`, so every output says how it was made.

## Rules

- Plain JSON (`jq` and Python read it). Any object may have a `"note"` string, which the program ignores.
- An unknown key is an error, so a misspelt key cannot be silently ignored. A key missing from the
  resolved configuration is an error, except for cuts and weights, where a missing key means "no cut" or "not applied".
- File names are relative to `auxDir`, except for JEC and JEU files. Those are names in `<auxDir>/<system>_<energy>/JEC/`,
  as now.
- `readTrackQuality` and `countVertices` are not set in the file. The program sets them when the track cuts use
  chi2/hits/calo/MVA or `eventCuts.nVertices` is set.
- Each file lists only the weights its system applies (the code applies pT-hat/vz/multiplicity weights only in pPb,
  centrality/pT-hat reweight/hiHF only in OO, jet pT only in pp). A weight of another system is an error.
- The weights are computed exactly as now (the same `TF1` polynomials, the same arithmetic), so outputs stay bit-identical.

## Blocks

| block | contents | today in |
|---|---|---|
| `system`, `energyGeV`, `auxDir`, `isMC`, `isPbGoing` | sample | driver, `ForestConfig` |
| `forest` | `fileType`, `xrootdPrefix`, `jetCollection`, `trackTree` (null: no tracks), `triggers`, `filters`, `useGenParticles`, `matchedJetsOnly`, `maxEvents`, `isSkim`, `skipBranches` | `ForestConfig` |
| `jetCorrections` | `jecFiles`, `applyPPbJES`, `jetID` (`"PF"`, `"trackMax"`, or null), `jer` (`type`, `seed`; absent: no smearing), `jeu` (`type`, `file`), `rho` (`fromTree`, `default`), `hiBinShift` | `ForestConfig` |
| `eventCuts` | ranges `[low, high]`: `vz`, `ptHat`, `multiplicity`, `hiBin`, `centralityPercent`, `lumi`, `ptHatWeight`, `nVertices` | `EventCut` |
| `jetCuts` | `pt`, `eta` | `JetCut` |
| `trackCuts` | `pt`, `eta`, `ptErrOverPtMax`, `dxySigMax`, `dzSigMax`, `highPurity`, `charged`; quality cuts with their thresholds (now fixed in the code): `chi2PerNdofPerLayerMax` (0.18), `nHitsMin` (11), `caloMatching` {`ptAbove` 20, `minEtOverPt` 0.5}, `mva` {`min` 0.98, `algo` 6} | `TrackCut` |
| `dijet` | `leadPtMin`, `subLeadPtMin`, `leadEta`, `subLeadEta`, `deltaPhiMinOverPi`, `useAveragePt`, `cmEtaBoost` (pPb only) | `DiJetAnalysis` setters |
| `inclusiveJets` | `correctedPtMin`, `eta` | `DiJetAnalysis` setters |
| `multiplicity` | `type` (`reco`, `gen`, `corrected`, `genSubEvent`, `hiBin`, `hiHFPlus` = types 0-5), `range`, `trackPtMin`, `trackEta`, `inJet`, `trackingClosure` | `DiJetAnalysis` setters |
| `trackingEfficiency` | pPb: `generator`, `table`; OO: `fakeRateTable`, `efficiencyTable` | driver, `TrackingEfficiency` |
| `weights` | per weight: `use` and its parameters (below) | `DiJetAnalysis.cc`, `OO*Weights.h` |
| `unfolding` | `use`, `validationWeight` | `DiJetAnalysis` |
| `binning` | `ptBins`, `xjBins`, `multiplicityBins`, `hiHFBins` (histograms and unfolding) | driver |
| `histograms.save` | the eight `HistoConfig` groups | driver |

## Weight shapes

- **`pieces`**: polynomials, `coefficients` = p0, p1, ... (the `TF1` `polN` parameters). Each piece applies for
  `from <= x < to`, or `from <= x <= to` with `"includeTo": true`; the weight is 1 outside every piece.
  Used by vz, pPb multiplicity, OO hiHF and pp jet pT.
- **`start`, `binWidth`, `values`**: one value per uniform bin; 1 outside. Used by OO centrality and OO pT-hat reweight.
- **`bins`** (pPb pT-hat): `low < pT-hat <= high` gets `factor x events / events in the input`.
- **`dijet`**: `type` (`Reco`, `Ref`, `Gen`), `table`; pp/OO also have `xjMultiplier` (`height`, `slope`, `center`).
- **`unfolding.validationWeight`**: 1 + the sum of the `gaussians` in gen xj.
