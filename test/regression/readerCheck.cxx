// Reader-level regression output: runs ForestReader on one input slice and histograms what it hands out
// (multiplicity and track kinematics, HF, hiBin, vertices, gen particles, triggers, filters, jets), independent of
// what DiJetAnalysis happens to store. OO reconstructed tracks, for one, are not in any OO analysis histogram.
//
//   readerCheck <input.root> <output.root> <sample> [variant]
//     sample: pp_data pp_mc OO_data OO_mc pPb_data pPb_mc PbPb_mc
//     variant (pPb only): jeu_up, jeu_down, jes (pPb_data); jer_up, jer_down (pPb_mc)
//
// The configurations are fixed here on purpose (they test the reader, not the drivers): each reads every tree the slice
// has, with the drivers' track cuts, no JEC, and no event selection. PbPb_mc has the PbPb driver's JEC, jet ID type 1 and
// hiBin shift. The variants add the pPb JEC files and one of the calibrations no driver case runs: the JEC uncertainty up
// or down, the extra pPb JES (on akCs4PF jets), or the JER smearing up or down. Built and run by run.sh.

#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "EventCut.h"
#include "ForestReader.h"
#include "GenTrack.h"
#include "JetCut.h"
#include "RecoJet.h"
#include "TFile.h"
#include "TH1D.h"
#include "TrackCut.h"

namespace
{
/// Keeps every event: the trigger and filter decisions are read and histogrammed, not selected on
struct AcceptAll : EventCut
{
    bool pass(const Event&) override { return true; }
};

ForestConfig makeConfig(const std::string& sample, const std::string& variant, const std::string& input, TrackCut* trackCut)
{
    using System = ForestConfig::System;
    ForestConfig c;
    c.inputFile = input;
    c.isMC = sample.find("_mc") != std::string::npos;
    c.useJets = true;
    c.useJetID = true;
    c.jetIDType = 2;
    c.useTracks = true;
    c.useGenParticles = c.isMC;
    trackCut->setEta(-2.4, 2.4);
    trackCut->setPtErr(0.1);
    trackCut->setDXY(3.0);
    trackCut->setDZ(3.0);
    trackCut->setHighPurity();
    if (sample.rfind("pp_", 0) == 0)
    {
        c.fileType = ForestConfig::FileType::MiniAOD;
        c.system = System::pp;
        c.energyGeV = 5360;
        c.jetCollection = "ak4PFJetAnalyzer";
        c.trackTree = "ppTracks";
        trackCut->setPt(0.5, 1000.);
        if (!c.isMC)
        {
            c.countVertices = true;
            c.useRhoTree = true;
            c.triggers = {"HLT_PPRefZeroBias_v6"};
            c.filters = {"pprimaryVertexFilter"};
        }
    }
    else if (sample.rfind("OO_", 0) == 0)
    {
        c.fileType = ForestConfig::FileType::MiniAOD;
        c.system = System::OO;
        c.energyGeV = 5360;
        c.jetCollection = "akCs4PFJetAnalyzer";
        c.trackTree = "PbPbTracks";
        c.matchedJetsOnly = c.isMC;
        trackCut->setPt(0.4, 1000.);
        trackCut->setCharge();
        if (!c.isMC)
        {
            c.triggers = {"HLT_MinimumBiasHF_OR_BptxAND_v1"};
            c.filters = {"pprimaryVertexFilter", "pclusterCompatibilityFilter"};
        }
    }
    else if (sample.rfind("pPb_", 0) == 0)
    {
        c.fileType = ForestConfig::FileType::AOD;
        c.system = System::pPb;
        c.energyGeV = 8160;
        c.isPbGoing = c.isMC;  // the slices: p-going data, Pb-going MC
        c.jetCollection = "ak4PFJetAnalyzer";
        c.trackTree = "ppTrack";
        c.triggers = {"HLT_PAAK4PFJet80_Eta5p1_v3"};
        c.filters = {"pBeamScrapingFilter", "pPAprimaryVertexFilter", "HBHENoiseFilterResultRun2Loose", "phfCoincFilter", "pVertexFilterCutdz1p0"};
        c.matchedJetsOnly = c.isMC;
        c.jerSmearing = c.isMC;
        c.jerType = 0;
        trackCut->setPt(0.4, 1000.);
        trackCut->setCharge();
    }
    else if (sample == "PbPb_mc")
    {
        c.fileType = ForestConfig::FileType::AOD;
        c.system = System::PbPb;
        c.energyGeV = 5020;
        c.jetCollection = "akCs4PFJetAnalyzer";
        c.jecFiles = {"Autumn18_HI_V8_MC_L2Relative_AK4PF.txt"};
        c.jetIDType = 1;
        c.hiBinShift = -10;
        c.trackTree = "ppTrack";
        c.readTrackQuality = true;
        c.triggers = {"HLT_HIPuAK4CaloJet80Eta5p1_v1"};
        c.filters = {"collisionEventSelectionAOD", "phfCoincFilter2Th4", "pclusterCompatibilityFilter", "pprimaryVertexFilter", "HBHENoiseFilterResultRun2Loose"};
        trackCut->setPt(0.5, 1000.);
        trackCut->setCharge();
        trackCut->setNHits();
        trackCut->setChi2();
        trackCut->setCaloMatching();
        trackCut->setMVAAlgo();
    }
    else
    {
        throw std::invalid_argument("readerCheck: unknown sample " + sample);
    }

    if (variant.empty()) return c;
    // pPb JEC files as in pPbDijetAna (the p-going data slice takes the Pb-going MC file, as the driver does)
    if (sample == "pPb_data" && (variant == "jeu_up" || variant == "jeu_down" || variant == "jes"))
    {
        c.jecFiles = {"Autumn16_HI_pPb_Pbgoing_Embedded_MC_L2Relative_AK4PF.txt", "Summer16_23Sep2016HV4_DATA_L2L3Residual_AK4PF.txt"};
        if (variant == "jes")
        {
            c.jetCollection = "akCs4PFJetAnalyzer";
            c.applyPPbJES = true;
        }
        else
        {
            c.jeuType = (variant == "jeu_up") ? 1 : -1;
            c.jeuFile = "Summer16_23Sep2016HV4_DATA_Uncertainty_AK4PF.txt";
        }
    }
    else if (sample == "pPb_mc" && (variant == "jer_up" || variant == "jer_down"))
    {
        c.jecFiles = {"Autumn16_HI_pPb_Pbgoing_Embedded_MC_L2Relative_AK4PF.txt"};
        c.jerType = (variant == "jer_up") ? 1 : -1;
    }
    else
    {
        throw std::invalid_argument("readerCheck: no variant " + variant + " for " + sample);
    }
    return c;
}
}  // namespace

int main(int argc, char** argv)
{
    if (argc != 4 && argc != 5)
    {
        std::cerr << "usage: readerCheck <input.root> <output.root> <sample> [variant]" << std::endl;
        return 1;
    }
    const std::string sample = argv[3];
    const std::string variant = argc == 5 ? argv[4] : "";
    auto trackCut = std::make_unique<TrackCut>();
    ForestReader reader{makeConfig(sample, variant, argv[1], trackCut.get())};
    reader.setEventCut(std::make_unique<AcceptAll>());
    reader.setJetCut(std::make_unique<JetCut>());
    reader.setTrackCut(std::move(trackCut));
    reader.init();

    TFile out(argv[2], "RECREATE");
    std::map<std::string, TH1D*> h;
    auto book = [&h](const std::string& name, int n, double lo, double hi) { h[name] = new TH1D(name.c_str(), name.c_str(), n, lo, hi); };
    book("hVz", 200, -50, 50);
    book("hHiHFPlus", 300, -10, 590);
    book("hHiHFMinus", 300, -10, 590);
    book("hHiHFPF", 300, -10, 1190);
    book("hHiBin", 202, -1, 201);
    book("hHiBinShifted", 222, -11, 211);
    book("hImpactParameter", 200, -1, 19);
    book("hPtHat", 200, 0, 1000);
    book("hMultiplicity", 2001, -1, 2000);
    book("hNVertices", 21, -1, 20);
    book("hTrackPt", 500, 0, 100);
    book("hTrackEta", 96, -2.4, 2.4);
    book("hTrackPhi", 64, -3.2, 3.2);
    book("hTrackCharge", 5, -2.5, 2.5);
    book("hGenMultiplicity", 400, 0, 4000);
    book("hGenPt", 500, 0, 100);
    book("hGenEta", 100, -5, 5);
    book("hGenSube", 5, -0.5, 4.5);
    book("hNRecoJets", 101, -0.5, 100.5);
    book("hJetPt", 500, 0, 1000);
    book("hJetRawPt", 500, 0, 1000);
    book("hJetEta", 100, -5, 5);
    book("hJetPhi", 64, -3.2, 3.2);
    book("hJetID", 2, -0.5, 1.5);
    book("hRefPt", 501, -2, 1000);
    book("hNGenJets", 101, -0.5, 100.5);
    book("hGenJetPt", 500, 0, 1000);
    book("hTriggers", 10, 0, 10);
    book("hFilters", 10, 0, 10);
    for (auto& [name, hist] : h) hist->Sumw2();

    for (long long i = 0; i < reader.nEventsTotal(); ++i)
    {
        const std::unique_ptr<Event> e = reader.returnEvent();
        if (!e) continue;
        const double w = e->ptHatWeight() > 0 ? e->ptHatWeight() : 1.;
        h["hVz"]->Fill(e->vz());
        h["hHiHFPlus"]->Fill(e->hiHFPlus());
        h["hHiHFMinus"]->Fill(e->hiHFMinus());
        h["hHiHFPF"]->Fill(e->hiHFPF());
        h["hHiBin"]->Fill(e->hiBin());
        h["hHiBinShifted"]->Fill(e->hiBinWithShift());
        h["hImpactParameter"]->Fill(e->impactParameter());
        h["hPtHat"]->Fill(e->ptHat());
        h["hMultiplicity"]->Fill(e->multiplicity());
        h["hNVertices"]->Fill(e->nVertices());
        for (const auto& t : *e->trackCollection())
        {
            h["hTrackPt"]->Fill(t.TrkPt());
            h["hTrackEta"]->Fill(t.TrkEta());
            h["hTrackPhi"]->Fill(t.TrkPhi());
            h["hTrackCharge"]->Fill(t.TrkChg());
        }
        h["hGenMultiplicity"]->Fill(e->genTrackCollection()->size());
        for (const auto& t : *e->genTrackCollection())
        {
            h["hGenPt"]->Fill(t.TrkPt());
            h["hGenEta"]->Fill(t.TrkEta());
            h["hGenSube"]->Fill(t.TrackSube());
        }
        h["hNRecoJets"]->Fill(e->numberOfRecoJets());
        for (const auto& j : *e->recoJetCollection())
        {
            h["hJetPt"]->Fill(j.ptJECCorr(), w);
            h["hJetRawPt"]->Fill(j.pt(), w);
            h["hJetEta"]->Fill(j.eta(), w);
            h["hJetPhi"]->Fill(j.phi(), w);
            h["hJetID"]->Fill(j.JetID(), w);
            h["hRefPt"]->Fill(j.RefJetPt(), w);
        }
        h["hNGenJets"]->Fill(e->numberOfGenJets());
        for (const auto& j : *e->genJetCollection()) h["hGenJetPt"]->Fill(j.pt(), w);
        const auto& triggers = e->triggerNamesAndValues();
        for (std::size_t k = 0; k < triggers.size(); ++k) h["hTriggers"]->Fill(k, triggers[k].second);
        const auto& filters = e->skimFilterNamesAndValues();
        for (std::size_t k = 0; k < filters.size(); ++k) h["hFilters"]->Fill(k, filters[k].second);
    }
    out.Write();
    std::cout << "readerCheck " << sample << ": " << h["hMultiplicity"]->GetEntries() << " events, mean multiplicity " << h["hMultiplicity"]->GetMean() << ", tracks "
              << h["hTrackPt"]->GetEntries() << ", jets " << h["hJetPt"]->GetEntries() << std::endl;
    return 0;
}
