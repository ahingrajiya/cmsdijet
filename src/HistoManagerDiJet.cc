/**
 * @file HistoManagerDiJet.cc
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief
 * @version 0.1
 * @date 2024-08-29
 *
 * @copyright Copyright (c) 2024
 *
 */

// Jet Analysis headers
#include "../interface/HistoManagerDiJet.h"

#include "../interface/Log.h"

// C++ Headers
#include <iostream>
#include <stdexcept>
#include <string>

ClassImp(HistoManagerDiJet)

    HistoManagerDiJet::HistoManagerDiJet() : BaseHistoManager()
{
    /* Empty*/
}

HistoManagerDiJet::~HistoManagerDiJet()
{
}

void HistoManagerDiJet::setCollisionSystem(const ForestReader& reader)
{
    Log::section("HistoManagerDiJet: collision system");

    ForestReader::CollidingSystemType collSystem = reader.getCollidingSystem();
    {
        if (collSystem == ForestReader::CollidingSystemType::pp)
        {
            fCollSystem = CollisionSystem::pp;
            std::cout << "Collision System set to be : pp" << std::endl;
        }
        else if (collSystem == ForestReader::CollidingSystemType::pPb)
        {
            fCollSystem = CollisionSystem::pPb;
            std::cout << "Collision System set to be : pPb" << std::endl;
        }
        else if (collSystem == ForestReader::CollidingSystemType::PbPb)
        {
            fCollSystem = CollisionSystem::PbPb;
            std::cout << "Collision System set to be : PbPb" << std::endl;
        }
        else if (collSystem == ForestReader::CollidingSystemType::OO)
        {
            fCollSystem = CollisionSystem::OO;
            std::cout << "Collision System set to be : OO" << std::endl;
        }
        else
        {
            throw std::invalid_argument("HistoManagerDiJet::setCollisionSystem: the reader's collision system is not pp, pPb, PbPb or OO");
        }
        Log::done("HistoManagerDiJet: collision system");
    }
}

void HistoManagerDiJet::init()
{
    Log::section("HistoManagerDiJet: booking histograms");
    setCollisionSystem(*fReader);
    int nMultiplicityBins = fMultiplicityBins.size() - 1;
    int nHiHFEnergyBins = fHiHFEnergyBins.size() - 1;
    int nLeadPtBins = fPtBins.size() - 1;
    int nXjAjBins = fXjBins.size() - 1;

    double* multBinArray = fMultiplicityBins.data();
    double* hiHFEnergyBinArray = fHiHFEnergyBins.data();
    double* leadPtBins = fPtBins.data();
    double* XjBins = fXjBins.data();

    // Whether writeOutput saves a histogram, and in which folder, is stated where it is booked
    const bool mc = fIsMC;
    const bool qa = fConfig.saveQA;
    const bool event = fConfig.saveEvent;
    const bool inclusive = fConfig.saveInclusive;
    const bool recoDijet = fConfig.saveRecoDijet;
    const bool genDijet = fConfig.saveGenDijet;    // MC histograms only
    const bool unfolding = fConfig.saveUnfolding;  // MC histograms only
    const bool tracking = fConfig.saveTracking;
    const bool quenching = fConfig.saveQuenching;
    const bool pPb = fCollSystem == CollisionSystem::pPb;
    const bool notPbPb = fCollSystem != CollisionSystem::PbPb;
    const bool PbPbOrOO = fCollSystem == CollisionSystem::PbPb || fCollSystem == CollisionSystem::OO;
    const bool ppPPbOrOO = fCollSystem == CollisionSystem::pp || pPb || fCollSystem == CollisionSystem::OO;
    constexpr bool kAlways = true;
    constexpr bool kNever = false;  // filled, but not saved: their Write calls were commented out

    hRecoMultiplicity_W = book(Dir::Events, qa, new TH1D("hRecoMultiplicity_W", "Reco Multiplicity Weighted", 600, 0.0, 600.0));
    hCorrectedMultiplicity_W = book(Dir::Events, qa, new TH1D("hCorrectedMultiplicity_W", "Corrected Multiplicity Weighted", 600, 0.0, 600.0));
    hSelectedMultiplicity_W = book(Dir::Events, qa, new TH1D("hSelectedMultiplicity", "Multiplicity Distribution after selection Weighted", 600, 0., 600.));
    hInJetMultiplicity_W = book(Dir::Events, qa, new TH2D("hInJetMultiplicity_W", "Multiplicity in Jets", 30, 0., 30., 600, 0., 600.));

    hImpactParameter_W = book(Dir::Events, qa && mc, new TH1D("hImpactParameter_W", "Impact Parameter Weighted", 150, 0, 15));
    hImpactParameterVsHiBin_W = book(Dir::Events, qa && mc, new TH2D("hImpactParameterVsHiBin_W", "Impact Parameter vs HiBin Weighted", 200, 0., 200., 150, 0., 15.));
    hImpactParameterVsMultiplicity_W =
        book(Dir::Events, qa && mc, new TH2D("hImpactParameterVsMultiplicity_W", "Impact Parameter vs Multiplicity Weighted", 700, 0., 700., 150, 0., 15.));

    hHiBin = book(Dir::Events, qa, new TH1D("hHiBin", "HiBin Distribution", 200, 0.0, 200.0));
    hHiBin_W = book(Dir::Events, event && PbPbOrOO, new TH1D("hHiBin_W", "HiBin Distribution Weighted", 200, 0.0, 200.0));
    hVz = book(Dir::Events, qa, new TH1D("hVz", "Vz Distribution", 200, -20.0, 20.0));
    hVz_W = book(Dir::Events, event, new TH1D("hVz_W", "Vz Distribution Weighted", 200, -20.0, 20.0));
    hVzWithDijet_W = book(Dir::Events, event, new TH1D("hVzWithDijet_W", "Vz Distribution With Dijet Present Weighted", 200, -20.0, 20.0));
    // hNEventsInMult and hMultiplicities are saved with QA but never filled
    hNEventsInMult = book(Dir::Events, qa, new TH1D("hNEventsInMult", "Number of Events in Multiplicity Bins", 6, 0., 6.));
    hNDijetEvent = book(Dir::Quenching, qa, new TH1I("hNDijetEvent", "Number of Dijet Events", 2, 0, 2));
    hHiHF_PF = book(Dir::Events, qa, new TH1D("hHiHF_PF", "HiHF PF Distribution", 100, 0.0, 1000.0));
    hHiHF_PF_W = book(Dir::Events, qa, new TH1D("hHiHF_PF_W", "HiHF PF Distribution Weighted", 100, 0.0, 1000.0));
    hHiBinVsMultiplicity_W = book(Dir::Events, event && PbPbOrOO, new TH2D("hHiBinvsMultiplicity_W", "HiBin vs Multiplicity Weighted", 600, 0.0, 600., 200, 0.0, 200.));
    hHiBinVsCorrectedMultiplicity_W =
        book(Dir::Events, event && PbPbOrOO, new TH2D("hHiBinVsCorrectedMultiplicity_W", "HiBin vs Corrected Multiplicities Weighted", 600, 0., 600., 200, 0., 200.));
    if (fIsMC)
    {
        hGenMultiplicity_W = book(Dir::Events, qa, new TH1D("hGenMultiplicity_W", "Gen Multiplicity Weighted", 600, 0.0, 600.0));
        hSubEventMultiplicity_W = book(Dir::Events, qa, new TH1D("hSubEventMultiplicity_W", "Underlying Event Multiplicity Weighted", 600, 0., 600.));
        hGenInJetMultiplicity_W = book(Dir::Events, qa, new TH2D("hGenInJetMultiplicity_W", "Gen Multiplicity in Jets", 30, 0., 30., 600, 0., 600.));
        hPtHat = book(Dir::Events, qa, new TH1D("hPtHat", "#hat{p_{T}} Distribution", 100, 0.0, 1000.0));
        hPtHat_W = book(Dir::Events, event, new TH1D("hPtHat_W", "#hat{p_{T}} Distribution Weighted", 100, 0.0, 1000.0));
        hNGenDijetEvent = book(Dir::Quenching, qa, new TH1D("hNGenDijetEvent", "Number of Gen Dijet Events", 2, 0, 2));
    }

    const std::array MultBins{5000, 5000, 5000, 5000, 5000, 200, nMultiplicityBins};
    const std::array MultMin{0.0, 0.0, 0.0, 0.0, 0.0, 0.0, fMultiplicityBins[0]};
    const std::array MultMax{5000.0, 5000.0, 5000.0, 5000.0, 5000.0, 200.0, fMultiplicityBins[fMultiplicityBins.size() - 1]};
    hMultiplicities = bookSparse(Dir::Events, qa, "hMultiplicities", "Multiplicity Distribution", MultBins, MultMin, MultMax, {{6, multBinArray}});
    hMultiplicities_W = bookSparse(Dir::Events, event, "hMultiplicities_W", "Multiplicity Distribution with Weights", MultBins, MultMin, MultMax, {{6, multBinArray}});
    hMultiplicities_DiJet_W =
        bookSparse(Dir::Events, event, "hMultiplicities_DiJet_W", "Multiplicity Distribution with Dijet Present", MultBins, MultMin, MultMax, {{6, multBinArray}});

    const std::array JetBins{200, 52, 64, 5, nMultiplicityBins};
    const std::array JetMin{0.0, -5.2, -TMath::Pi(), -2.0, fMultiplicityBins[0]};
    const std::array JetMax{1000.0, 5.2, TMath::Pi(), 2.0, fMultiplicityBins[fMultiplicityBins.size() - 1]};
    hInclusiveUncorrectedRecoJets =
        bookSparse(Dir::Jets, inclusive, "hInclusiveUncorrectedRecoJets", "Inclusive Uncorrected Reco Jets", JetBins, JetMin, JetMax, {{4, multBinArray}});
    hInclusiveUncorrectedRecoJets_W =
        bookSparse(Dir::Jets, inclusive, "hInclusiveUncorrectedRecoJets_W", "Inclusive Uncorrected Reco Jets Weighted", JetBins, JetMin, JetMax, {{4, multBinArray}});
    hInclusiveRecoJetsLabFrame =
        bookSparse(Dir::Jets, inclusive && pPb, "hInclusiveRecoJetsLabFrame", "Inclusive Reco Jets in Lab Frame", JetBins, JetMin, JetMax, {{4, multBinArray}});
    hInclusiveRecoJetsLabFrame_W = bookSparse(Dir::Jets, inclusive && pPb, "hInclusiveRecoJetsLabFrame_W", "Inclusive Reco Jets in Lab Frame Weighted", JetBins, JetMin,
                                              JetMax, {{4, multBinArray}});
    hInclusiveRecoJetsCMFrame =
        bookSparse(Dir::Jets, inclusive, "hInclusiveRecoJetsCMFrame", "Inclusive Reco Jets in CM Frame", JetBins, JetMin, JetMax, {{4, multBinArray}});
    hInclusiveRecoJetsCMFrame_W =
        bookSparse(Dir::Jets, inclusive, "hInclusiveRecoJetsCMFrame_W", "Inclusive Reco Jets in CM Frame Weighted", JetBins, JetMin, JetMax, {{4, multBinArray}});
    hSelectedInclusiveRecoJetsMidRapidity_W = bookSparse(Dir::Jets, inclusive, "hSelectedInclusiveRecoJetsMidRapidity_W",
                                                         "Inclusive Reco Jets (JetPt > 50.0) MidRapidity Weighted", JetBins, JetMin, JetMax, {{4, multBinArray}});
    if (fIsMC)
    {
        hInclusiveGenJetsLabFrame =
            bookSparse(Dir::Jets, inclusive && pPb, "hInclusiveGenJetsLabFrame", "Inclusive Gen Jets in Lab Frame", JetBins, JetMin, JetMax, {{4, multBinArray}});
        hInclusiveGenJetsLabFrame_W = bookSparse(Dir::Jets, inclusive && pPb, "hInclusiveGenJetsLabFrame_W", "Inclusive Gen Jets in Lab Frame Weighted", JetBins, JetMin,
                                                 JetMax, {{4, multBinArray}});
        hInclusiveGenJetsCMFrame =
            bookSparse(Dir::Jets, inclusive, "hInclusiveGenJetsCMFrame", "Inclusive Gen Jets in CM Frame", JetBins, JetMin, JetMax, {{4, multBinArray}});
        hInclusiveGenJetsCMFrame_W =
            bookSparse(Dir::Jets, inclusive, "hInclusiveGenJetsCMFrame_W", "Inclusive Gen Jets in CM Frame Weighted", JetBins, JetMin, JetMax, {{4, multBinArray}});
        hSelectedInclusiveGenJetsMidRapidity_W = bookSparse(Dir::Jets, inclusive, "hSelectedInclusiveGenJetsMidRapidity_W",
                                                            "Inclusive Gen Jets (JetPt > 50.0) MidRapidity Weighted", JetBins, JetMin, JetMax, {{4, multBinArray}});
        hInclusiveRefJetsLabFrame =
            bookSparse(Dir::Jets, inclusive && pPb, "hInclusiveRefJetsLabFrame", "Inclusive Ref Jets in Lab Frame", JetBins, JetMin, JetMax, {{4, multBinArray}});
        hInclusiveRefJetsLabFrame_W = bookSparse(Dir::Jets, inclusive && pPb, "hInclusiveRefJetsLabFrame_W", "Inclusive Ref Jets in Lab Frame Weighted", JetBins, JetMin,
                                                 JetMax, {{4, multBinArray}});
        hInclusiveRefJetsCMFrame =
            bookSparse(Dir::Jets, inclusive, "hInclusiveRefJetsCMFrame", "Inclusive Ref Jets in CM Frame", JetBins, JetMin, JetMax, {{4, multBinArray}});
        hInclusiveRefJetsCMFrame_W =
            bookSparse(Dir::Jets, inclusive, "hInclusiveRefJetsCMFrame_W", "Inclusive Ref Jets in CM Frame Weighted", JetBins, JetMin, JetMax, {{4, multBinArray}});
        hSelectedInclusiveRefJetsMidRapidity_W = bookSparse(Dir::Jets, inclusive, "hSelectedInclusiveRefJetsMidRapidity_W",
                                                            "Inclusive Ref Jets (JetPt > 50.0) MidRapidity Weighted", JetBins, JetMin, JetMax, {{4, multBinArray}});
    }
    hInclusiveRecoJetPtVsEtaCMFrame_W =
        book(Dir::Jets, inclusive, new TH2D("hInclusiveRecoJetPtVsEtaCMFrame_W", "Inclusive Reco Jet Pt vs Eta in CM Frame Weighted", 100, -5., 5., 200, 0., 1000.));
    hInclusiveRecoJetPtVsEtaLabFrame_W = book(
        Dir::Jets, inclusive && pPb, new TH2D("hInclusiveRecoJetPtVsEtaLabFrame_W", "Inclusive Reco Jet Pt vs Eta in Lab Frame Weighted", 100, -5., 5., 200, 0., 1000.));
    hInclusiveUnCorrectedRecoPtVsEtaCMFrame_W =
        book(Dir::Jets, inclusive,
             new TH2D("hInclusiveUnCorrectedRecoPtVsEtaCMFrame_W", "Inclusive Uncorrected Reco Jet Pt vs Eta in CM Frame Weighted", 100, -5., 5., 200, 0., 1000.));
    hInclusiveUnCorrectedRecoPtVsEtaLabFrame_W =
        book(Dir::Jets, inclusive && pPb,
             new TH2D("hInclusiveUnCorrectedRecoPtVsEtaLabFrame_W", "Inclusive Uncorrected Reco Jet Pt vs Eta in Lab Frame Weighted", 100, -5., 5., 200, 0., 1000.));

    const std::array JetFractionBins{200, 100, 64, 50, nMultiplicityBins};
    const std::array JetFractionMin{0.0, -5.0, -TMath::Pi(), 0.0, fMultiplicityBins[0]};
    const std::array JetFractionMax{1000.0, 5.0, TMath::Pi(), 50.0, fMultiplicityBins[fMultiplicityBins.size() - 1]};

    hJetFlavorFractions_W =
        bookSparse(Dir::Jets, inclusive, "hJetFlavorFractions_W", "Jet Flavor Fractions Weighted", JetFractionBins, JetFractionMin, JetFractionMax, {{4, multBinArray}});

    const std::array TrackBins{100, 60, 64, nMultiplicityBins};
    const std::array TrackMin{0.0, -3.0, -TMath::Pi(), fMultiplicityBins[0]};
    const std::array TrackMax{5.0, 3.0, TMath::Pi(), fMultiplicityBins[fMultiplicityBins.size() - 1]};

    hRecoTracks = bookSparse(Dir::Tracks, tracking, "hRecoTracks", "Reco Tracks", TrackBins, TrackMin, TrackMax, {{3, multBinArray}});
    hRecoTracks_W = bookSparse(Dir::Tracks, tracking, "hRecoTracks_W", "Reco Tracks Weighted", TrackBins, TrackMin, TrackMax, {{3, multBinArray}});
    hRecoTracks_Pt1_W = bookSparse(Dir::Tracks, tracking, "hRecoTracks_Pt1_W", "Reco Tracks Pt > 1.0 Weighted", TrackBins, TrackMin, TrackMax, {{3, multBinArray}});
    hGenTracks = bookSparse(Dir::Tracks, tracking && mc, "hGenTracks", "Gen Tracks", TrackBins, TrackMin, TrackMax, {{3, multBinArray}});
    hGenTracks_W = bookSparse(Dir::Tracks, tracking && mc, "hGenTracks_W", "Gen Tracks Weighted", TrackBins, TrackMin, TrackMax, {{3, multBinArray}});
    hGenTracks_Pt1_W = bookSparse(Dir::Tracks, tracking && mc, "hGenTracks_Pt1_W", "Gen Tracks Pt > 1.0 Weighted", TrackBins, TrackMin, TrackMax, {{3, multBinArray}});

    const std::array LeadSLeadJetBins{200, 50, 32, 200, 50, 32, nMultiplicityBins, 100};
    const std::array LeadSLeadJetMin{0.0, -5.0, -TMath::Pi(), 0.0, -5.0, -TMath::Pi(), fMultiplicityBins[0], 0.0};
    const std::array LeadSLeadJetMax{1000.0, 5.0, TMath::Pi(), 1000.0, 5.0, TMath::Pi(), fMultiplicityBins[fMultiplicityBins.size() - 1], 1000.0};

    hLeadSubLeadJets =
        bookSparse(Dir::Jets, recoDijet && qa, "hLeadSubLeadJets", "Lead vs SubLead Pt", LeadSLeadJetBins, LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
    hLeadSubLeadJets_W = bookSparse(Dir::Jets, recoDijet && qa, "hLeadSubLeadJets_W", "Lead vs SubLead Pt Weighted", LeadSLeadJetBins, LeadSLeadJetMin, LeadSLeadJetMax,
                                    {{6, multBinArray}});
    hLeadSubLeadJetsPtHat_W = bookSparse(Dir::Jets, recoDijet, "hLeadSubLeadJetsPtHat_W", "Lead vs SubLead Pt with PtHat Weighted", LeadSLeadJetBins, LeadSLeadJetMin,
                                         LeadSLeadJetMax, {{6, multBinArray}});

    hLeadSubLeadJets_MidRapidity_W = bookSparse(Dir::Jets, recoDijet && qa, "hLeadSubLeadJets_MidRapidity_W", "Lead vs SubLead Pt MidRapidity Weighted", LeadSLeadJetBins,
                                                LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
    hLeadSubLeadJets_WithDijet_W = bookSparse(Dir::Jets, recoDijet, "hLeadSubLeadJets_WithDijet_W", "Lead vs SubLead Pt With Dijet Weighted", LeadSLeadJetBins,
                                              LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
    hLeadSubLeadJets_WithDijet_DiJetW = bookSparse(Dir::Jets, kNever, "hLeadSubLeadJets_WithDijet_DiJetW", "Lead vs SubLead Pt With Dijet With DiJetWeighted",
                                                   LeadSLeadJetBins, LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
    hAverageRecoPt_W = book(Dir::Jets, inclusive, new TH1D("hAverageRecoPt_W", "Average Reco Jet Pt", 200, 0.0, 1000.));
    hLeadPtVsHiHFPlus_WithDijet_W =
        book(Dir::Jets, recoDijet,
             new TH2D("hLeadPtvsHiHFPlus_WithDijet_W", "Leading Pt vs HiHFP+ with Dijet Weighted", nHiHFEnergyBins, hiHFEnergyBinArray, 200, 0.0, 500.0));
    if (fIsMC)
    {
        hGenLeadingVsGenSubLeading_WO_DiJet_W =
            book(Dir::Jets, kNever, new TH2D("hGenLeadingVsGenSubLeading_WO_DiJet_W", "Gen Leading vs Gen SubLeading Jet", 100, 0., 1000., 100, 0., 1000.));
        hGenLeadGenSubLeadJets = bookSparse(Dir::Jets, genDijet && qa, "hGenLeadGenSubLeadJets", "Gen Lead vs Gen SubLead Pt", LeadSLeadJetBins, LeadSLeadJetMin,
                                            LeadSLeadJetMax, {{6, multBinArray}});
        hGenLeadGenSubLeadJets_W = bookSparse(Dir::Jets, genDijet && qa, "hGenLeadGenSubLeadJets_W", "Gen Lead vs Gen SubLead Pt Weighted", LeadSLeadJetBins,
                                              LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});

        hGenLeadGenSubLeadJetsPtHat_W = bookSparse(Dir::Jets, genDijet, "hGenLeadGenSubLeadJetsPtHat_W", "Gen Lead vs Gen SubLead Pt PtHat Weighted", LeadSLeadJetBins,
                                                   LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});

        hGenLeadGenSubLeadJets_MidRapidity_W =
            bookSparse(Dir::Jets, genDijet && qa, "hGenLeadGenSubLeadJets_MidRapidity_W", "Gen Lead vs Gen SubLead Pt MidRapidity Weighted", LeadSLeadJetBins,
                       LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
        hGenLeadGenSubLeadJets_WithDijet_W = bookSparse(Dir::Jets, genDijet, "hGenLeadGenSubLeadJets_WithDijet_W", "Gen Lead vs Gen SubLead Pt With Dijet Weighted",
                                                        LeadSLeadJetBins, LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
        hGenLeadGenSubLeadJets_WithDijet_DiJetW =
            bookSparse(Dir::Jets, kNever, "hGenLeadGenSubLeadJets_WithDijet_DiJetW", "Gen Lead vs Gen SubLead Pt With Dijet With DiJetWeighted", LeadSLeadJetBins,
                       LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
        hRefLeadRefSubLeadJets = bookSparse(Dir::Jets, genDijet && qa, "hRefLeadRefSubLeadJets", "Ref Lead vs Ref SubLead Pt", LeadSLeadJetBins, LeadSLeadJetMin,
                                            LeadSLeadJetMax, {{6, multBinArray}});
        hRefLeadRefSubLeadJets_W = bookSparse(Dir::Jets, genDijet && qa, "hRefLeadRefSubLeadJets_W", "Ref Lead vs Ref SubLead Pt Weighted", LeadSLeadJetBins,
                                              LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
        hRefLeadRefSubLeadJets_MidRapidity_W =
            bookSparse(Dir::Jets, genDijet && qa, "hRefLeadRefSubLeadJets_MidRapidity_W", "Ref Lead vs Ref SubLead Pt MidRapidity Weighted", LeadSLeadJetBins,
                       LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
        hRefLeadRefSubLeadJets_WithDijet_W = bookSparse(Dir::Jets, genDijet, "hRefLeadRefSubLeadJets_WithDijet_W", "Ref Lead vs Ref SubLead Pt With Dijet Weighted",
                                                        LeadSLeadJetBins, LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
        hRefLeadRefSubLeadJets_WithDijet_DiJetW =
            bookSparse(Dir::Jets, kNever, "hRefLeadRefSubLeadJets_WithDijet_DiJetW", "Ref Lead vs Ref SubLead Pt With Dijet With DiJetWeighted", LeadSLeadJetBins,
                       LeadSLeadJetMin, LeadSLeadJetMax, {{6, multBinArray}});
        hAverageGenPt_W = book(Dir::Jets, inclusive, new TH1D("hAverageGenPt_W", "Average Gen Jet Pt", 200, 0.0, 1000.));

        hGenLeadPtVsHiHFPlus_WithDijet_W =
            book(Dir::Jets, genDijet,
                 new TH2D("hGenLeadPtvsHiHFPlus_WithDijet_W", "Gen Leading Pt vs HiHFP+ with Dijet Weighted", nHiHFEnergyBins, hiHFEnergyBinArray, 200, 0.0, 500.0));
    }

    const std::array DphiBins{0.0,
                              TMath::Pi() / 5.,
                              TMath::Pi() / 3.,
                              (3. / 7.) * TMath::Pi(),
                              TMath::Pi() / 2.,
                              (4. / 7.) * TMath::Pi(),
                              (3. / 5.) * TMath::Pi(),
                              1.93731547,
                              1.98967535,
                              2.04203522,
                              2.0943951,
                              2.14675498,
                              2.19911486,
                              2.25147474,
                              2.30383461,
                              2.35619449,
                              2.40855437,
                              2.46091425,
                              2.51327412,
                              2.565634,
                              2.61799388,
                              2.67035376,
                              2.72271363,
                              2.77507351,
                              2.82743339,
                              2.87979327,
                              2.93215314,
                              2.98451302,
                              3.0368729,
                              3.08923278,
                              TMath::Pi()};
    const int nDphiBins = static_cast<int>(DphiBins.size()) - 1;  // 30 bins

    // const int nXjAjBins = 40;  // number of bins
    // double XjBins[nXjAjBins + 1] = {0.0,  0.025, 0.05, 0.075, 0.1,  0.125, 0.15, 0.175, 0.2,  0.225, 0.25, 0.275, 0.3,  0.325,
    //                                 0.35, 0.375, 0.4,  0.425, 0.45, 0.475, 0.5,  0.525, 0.55, 0.575, 0.6,  0.625, 0.65, 0.675,
    //                                 0.7,  0.725, 0.75, 0.775, 0.8,  0.825, 0.85, 0.875, 0.9,  0.925, 0.95, 0.975, 1.0};

    const std::array XjBins_ER{0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0, 1.1, 1.2, 1.3, 1.4, 1.5};
    const int nXjAjBins_ER = static_cast<int>(XjBins_ER.size()) - 1;  // 15 bins

    // const int nLeadPtBins = 8;
    // double leadPtBins[nLeadPtBins + 1] = {25.0, 50., 55., 60., 65., 70., 80., 90., 200.};

    const std::array QuenchBins{nXjAjBins, nDphiBins, 200, 200, nMultiplicityBins, 100};
    const std::array QuenchMin{0.0, 0.0, 0.0, 0.0, fMultiplicityBins[0], 0.0};
    const std::array QuenchMax{1.0, TMath::Pi(), 1000.0, 1000.0, fMultiplicityBins[fMultiplicityBins.size() - 1], 1000.0};

    const std::array QuenchBinsWithDijet{nXjAjBins, 500, 500, nMultiplicityBins, 100};
    const std::array QuenchMinWithDijet{0.0, 0.0, 0.0, fMultiplicityBins[0], 0.0};
    const std::array QuenchMaxWithDijet{1.0, 1000.0, 1000.0, fMultiplicityBins[fMultiplicityBins.size() - 1], 1000.0};

    hRecoQuenching_W = bookSparse(Dir::Quenching, quenching, "hRecoQuenching_W", "Reco Quenching", QuenchBins, QuenchMin, QuenchMax,
                                  {{0, XjBins}, {1, DphiBins.data()}, {4, multBinArray}});
    hRecoQuenching_WithDijet_W = bookSparse(Dir::Quenching, quenching, "hRecoQuenching_WithDijet_W", "Reco Quenching With Dijet Present", QuenchBinsWithDijet,
                                            QuenchMinWithDijet, QuenchMaxWithDijet, {{0, XjBins}, {3, multBinArray}});
    hDeltaPhi_W = book(Dir::Quenching, qa, new TH1D("hDeltaPhi_W", "Delta Phi Distribution Weighted", nDphiBins, DphiBins.data()));
    hDeltaPhi_WithDiJet_W = book(Dir::Quenching, qa, new TH1D("hDeltaPhi_WithDiJet_W", "Delta Phi Distribution With Dijet Present Weighted", nDphiBins, DphiBins.data()));
    hMultVsXj_W =
        book(Dir::Quenching, quenching, new TH3D("hMultVsXj_W", "Xj Distribution Weighted", nXjAjBins, XjBins, nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
    hMultVsXj_DiJetW = book(Dir::Quenching, quenching && notPbPb,
                            new TH3D("hMultVsXj_DiJetW", "Xj Distribution DijetWeighted", nXjAjBins, XjBins, nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
    hMultVsXj_HiHFW =
        book(Dir::Quenching, quenching && notPbPb, new TH2D("hMultVsXj_HiHFW", "Xj Distribution HiHFWeighted", nXjAjBins, XjBins, nMultiplicityBins, multBinArray));
    hHiHFVsXj_W =
        book(Dir::Quenching, quenching, new TH2D("hHiHFVsXj_W", "Xj Distribution vs HiHF Energy Weighted", nXjAjBins, XjBins, nHiHFEnergyBins, hiHFEnergyBinArray));
    hHiHFVsXj_HiHFW = book(Dir::Quenching, quenching && notPbPb,
                           new TH2D("hHiHFVsXj_HiHFW", "Xj Distribution vs HiHF Energy HiHFWeighted", nXjAjBins, XjBins, nHiHFEnergyBins, hiHFEnergyBinArray));

    if (fIsMC)
    {
        // Saved once if either is on (before: written twice, as cycles ;1 and ;2, when both were)
        hGenQuenching_W = bookSparse(Dir::Quenching, quenching || qa, "hGenQuenching_W", "Gen Quenching", QuenchBins, QuenchMin, QuenchMax,
                                     {{0, XjBins}, {1, DphiBins.data()}, {4, multBinArray}});
        hGenQuenching_WithDijet_W = bookSparse(Dir::Quenching, quenching || qa, "hGenQuenching_WithDijet_W", "Gen Quenching With Dijet Present", QuenchBinsWithDijet,
                                               QuenchMinWithDijet, QuenchMaxWithDijet, {{0, XjBins}, {3, multBinArray}});
        hGenDeltaPhi_W = book(Dir::Quenching, qa, new TH1D("hGenDeltaPhi_W", "Gen Delta Phi Distribution Weighted", nDphiBins, DphiBins.data()));
        hGenDeltaPhi_WithDiJet_W =
            book(Dir::Quenching, qa, new TH1D("hGenDeltaPhi_WithDiJet_W", "Gen Delta Phi Distribution With Dijet Present Weighted", nDphiBins, DphiBins.data()));
        hRefDeltaPhi_W = book(Dir::Quenching, qa, new TH1D("hRefDeltaPhi_W", "Ref Delta Phi Distribution Weighted", nDphiBins, DphiBins.data()));
        hRefDeltaPhi_WithDiJet_W =
            book(Dir::Quenching, qa, new TH1D("hRefDeltaPhi_WithDiJet_W", "Ref Delta Phi Distribution With Diejt Present Weighted", nDphiBins, DphiBins.data()));
        hMultVsRefXj_W = book(Dir::Quenching, quenching,
                              new TH3D("hMultVsRefXj_W", "RefXj Distribution Weighted", nXjAjBins, XjBins, nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
        hMultVsRefXj_DiJetW =
            book(Dir::Quenching, quenching && ppPPbOrOO,
                 new TH3D("hMultVsRefXj_DiJetW", "RefXj Distribution XjWeighted", nXjAjBins, XjBins, nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
        hMultVsMatchedRefXj_W =
            book(Dir::Quenching, quenching,
                 new TH3D("hMultVsMatchedRefXj_W", "Matched RefXj Distribution Weighted", nXjAjBins, XjBins, nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
        hMultVsMatchedRefXj_DiJetW = book(Dir::Quenching, quenching && ppPPbOrOO,
                                          new TH3D("hMultVsMatchedRefXj_DiJetW", "Matched RefXj Distribution DiJet Weighted", nXjAjBins, XjBins, nMultiplicityBins,
                                                   multBinArray, nLeadPtBins, leadPtBins));
        hMultVsGenXj_W = book(Dir::Quenching, quenching,
                              new TH3D("hMultVsGenXj_W", "Gen Xj Distribution Weighted", nXjAjBins, XjBins, nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
        hMultVsGenXj_DiJetW =
            book(Dir::Quenching, quenching && ppPPbOrOO,
                 new TH3D("hMultVsGenXj_DiJetW", "Gen Xj Distribution DijetWeighted", nXjAjBins, XjBins, nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
        hMultVsMatchedRecoXj_W =
            book(Dir::Quenching, quenching,
                 new TH3D("hMultVsMatchedRecoXj_W", "Matched RecoXj Distribution", nXjAjBins, XjBins, nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
        hMultVsUnflippedMatchedRecoXj_W = book(Dir::Quenching, qa,
                                               new TH3D("hMultVsUnflippedMatchedRecoXj_W", "Matched Unflipped RecoXj Distribution", nXjAjBins_ER, XjBins_ER.data(),
                                                        nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
        hMultVsUnflippedMatchedRefXj_W = book(Dir::Quenching, qa,
                                              new TH3D("hMultVsUnflippedMatchedRefXj_W", "Matched Unflipped RefXj Distribution", nXjAjBins_ER, XjBins_ER.data(),
                                                       nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));
        hMultVsUnflippedMatchedRefXj_DiJetW = book(Dir::Quenching, qa,
                                                   new TH3D("hMultVsUnflippedMatchedRefXj_DiJetW", "Matched Unflipped RefXj Distribution DiJet Weighted", nXjAjBins_ER,
                                                            XjBins_ER.data(), nMultiplicityBins, multBinArray, nLeadPtBins, leadPtBins));

        hLeadPtVsRecoXj_W = book(Dir::Quenching, quenching, new TH2D("hLeadPtVsRecoXj_W", "Lead Pt vs Reco Xj Weighted", nXjAjBins, XjBins, nLeadPtBins, leadPtBins));
        hLeadPtVsRefXj_W = book(Dir::Quenching, quenching, new TH2D("hLeadPtVsRefXj_W", "Lead Pt vs Ref Xj Weighted", nXjAjBins, XjBins, nLeadPtBins, leadPtBins));
        hLeadPtVsGenXj_W = book(Dir::Quenching, quenching, new TH2D("hLeadPtVsGenXj_W", "Lead Pt vs Gen Xj Weighted", nXjAjBins, XjBins, nLeadPtBins, leadPtBins));
    }
    int nFlatBins = nLeadPtBins * nXjAjBins;
    std::vector<double> flatEdges(nFlatBins + 1);
    for (int i = 0; i <= nFlatBins; ++i)
    {
        flatEdges[i] = i + 0.5;
    }

    if (fIsMC)
    {
        hResponseMatrix_W =
            book(Dir::Unfolding, unfolding,
                 new TH3D("hResponseMatrix_W", "Response Matrix", nFlatBins, flatEdges.data(), nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hResponseMatrixA_W = book(
            Dir::Unfolding, unfolding,
            new TH3D("hResponseMatrixA_W", "Response Matrix for Sample A", nFlatBins, flatEdges.data(), nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hResponseMatrixB_W = book(
            Dir::Unfolding, unfolding,
            new TH3D("hResponseMatrixB_W", "Response Matrix for Sample B", nFlatBins, flatEdges.data(), nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));

        hTotalReco_W =
            book(Dir::Unfolding, unfolding, new TH2D("hTotalReco_W", "Total Reco Xj Flattened Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hTotalRecoA_W = book(Dir::Unfolding, unfolding,
                             new TH2D("hTotalRecoA_W", "Reco Xj Flattened for Sample A Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hTotalRecoB_W = book(Dir::Unfolding, unfolding,
                             new TH2D("hTotalRecoB_W", "Reco Xj Flattened for Sample B Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));

        hTotalTruth_W =
            book(Dir::Unfolding, unfolding, new TH2D("hTotalTruth_W", "Total Truth Xj Flattened Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hTotalTruthA_W = book(Dir::Unfolding, unfolding,
                              new TH2D("hTotalTruthA_W", "Truth Xj Flattened for Sample A Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hTotalTruthB_W = book(Dir::Unfolding, unfolding,
                              new TH2D("hTotalTruthB_W", "Truth Xj Flattened for Sample B Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));

        hMatchedGen_W = book(Dir::Unfolding, unfolding,
                             new TH2D("hMatchedGen_W", "Total Matched Gen Xj Flattened Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hMatchedGenA_W = book(Dir::Unfolding, unfolding,
                              new TH2D("hMatchedGenA_W", "Matched Gen Xj Flattened for Sample A Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hMatchedGenB_W = book(Dir::Unfolding, unfolding,
                              new TH2D("hMatchedGenB_W", "Matched Gen Xj Flattened for Sample B Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));

        hMatchedReco_W = book(Dir::Unfolding, unfolding,
                              new TH2D("hMatchedReco_W", "Total Matched Reco Xj Flattened Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hMatchedRecoA_W =
            book(Dir::Unfolding, unfolding,
                 new TH2D("hMatchedRecoA_W", "Matched Reco Xj Flattened for Sample A Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
        hMatchedRecoB_W =
            book(Dir::Unfolding, unfolding,
                 new TH2D("hMatchedRecoB_W", "Matched Reco Xj Flattened for Sample B Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));

        hValidationTruth_W = book(Dir::Unfolding, unfolding,
                                  new TH2D("hValidationTruth_W", "Modified Truth for Validation", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));
    }

    hTotalRecoFlat_W =
        book(Dir::Unfolding, kAlways, new TH2D("hTotalRecoFlat_W", "Total Reco Xj Flattened Weighted", nFlatBins, flatEdges.data(), nMultiplicityBins, multBinArray));

    hTotalRecoFlatHiHF_W = book(Dir::Unfolding, kAlways,
                                new TH2D("hTotalRecoFlatHiHF_W", "Total Reco Xj Flattened Weighted", nFlatBins, flatEdges.data(), nHiHFEnergyBins, hiHFEnergyBinArray));

    const std::array GenLeadGenSubLeadPtBins{0.0, 5.0, 10.,  15.,  20.,  25.,  30.,  35.,  40.,  45.,  50.,  55.,  60.,  65.,  70.,  75.,  80.,  85.,
                                             90., 95., 100., 110., 120., 130., 140., 150., 160., 170., 180., 190., 200., 220., 250., 300., 350., 400.};
    const int nGenLeadGenSubLeadPtBins = static_cast<int>(GenLeadGenSubLeadPtBins.size()) - 1;
    hLeadPtvsSubLeadPt_PtHatW = book(Dir::Jets, kNever,
                                     new TH2D("hLeadPtvsSubLeadPt_PtHatW", "Lead Pt vs SubLead Pt", nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data(),
                                              nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data()));
    hLeadPtvsSubLeadPt_DiJetW = book(Dir::Jets, kNever,
                                     new TH2D("hLeadPtvsSubLeadPt_DiJetW", "Lead Pt vs SubLead Pt Weighted", nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data(),
                                              nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data()));

    if (fIsMC)
    {
        hGenLeadPtvsGenSubLeadPt_PtHatW = book(Dir::Jets, kNever,
                                               new TH2D("hGenLeadPtvsGenSubLeadPt_PtHatW", "Gen Lead Pt vs Gen SubLead Pt", nGenLeadGenSubLeadPtBins,
                                                        GenLeadGenSubLeadPtBins.data(), nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data()));
        hGenLeadPtvsGenSubLeadPt_DiJetW = book(Dir::Jets, kNever,
                                               new TH2D("hGenLeadPtvsGenSubLeadPt_DiJetW", "Gen Lead Pt vs Gen SubLead Pt Weighted", nGenLeadGenSubLeadPtBins,
                                                        GenLeadGenSubLeadPtBins.data(), nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data()));

        hRefLeadPtvsRefSubLeadPt_PtHatW = book(Dir::Jets, kNever,
                                               new TH2D("hRefLeadPtvsRefSubLeadPt_PtHatW", "Ref Lead Pt vs Ref SubLead Pt", nGenLeadGenSubLeadPtBins,
                                                        GenLeadGenSubLeadPtBins.data(), nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data()));
        hRefLeadPtvsRefSubLeadPt_DiJetW = book(Dir::Jets, kNever,
                                               new TH2D("hRefLeadPtvsRefSubLeadPt_DiJetW", "Ref Lead Pt vs Ref SubLead Pt Weighted", nGenLeadGenSubLeadPtBins,
                                                        GenLeadGenSubLeadPtBins.data(), nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data()));

        hRefLeadPtVsRefSubLeadPtMatched_DiJetW =
            book(Dir::Jets, kNever,
                 new TH2D("hRefLeadPtvsRefSubLeadPtMatched_DiJetW", "Ref Lead Pt vs Ref SubLead Pt Matched", nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data(),
                          nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data()));
        hRefLeadPtVsRefSubLeadPtMatched_PtHatW =
            book(Dir::Jets, kNever,
                 new TH2D("hRefLeadPtvsRefSubLeadPtMatched_PtHatW", "Ref Lead Pt vs Ref SubLead Pt Matched Pt Weighted", nGenLeadGenSubLeadPtBins,
                          GenLeadGenSubLeadPtBins.data(), nGenLeadGenSubLeadPtBins, GenLeadGenSubLeadPtBins.data()));

        int nJetPtBins = 500;
        int nRatioBins = 200;
        int nJetEtaBins = 200;
        double ratioMin = 0.0, ratioMax = 2.0;
        double jetPtMin = 0.0, jetPtMax = 1000.;
        double etaMin = -5.0, etaMax = 5.0;

        std::vector<double> jetPtBins(nJetPtBins + 1);
        for (int i = 0; i <= nJetPtBins; ++i)
        {
            jetPtBins[i] = jetPtMin + i * (jetPtMax - jetPtMin) / nJetPtBins;
        }
        std::vector<double> jetEtaBins(nJetEtaBins + 1);
        for (int i = 0; i <= nJetEtaBins; ++i)
        {
            jetEtaBins[i] = etaMin + i * (etaMax - etaMin) / nJetEtaBins;
        }
        std::vector<double> ratioBins(nRatioBins + 1);
        for (int i = 0; i <= nRatioBins; ++i)
        {
            ratioBins[i] = ratioMin + i * (ratioMax - ratioMin) / nRatioBins;
        }
        hRecoJES_W = book(Dir::Jets, inclusive,
                          new TH3D("hRecoJES_W", "Reco JES Weighted", nRatioBins, ratioBins.data(), nJetPtBins, jetPtBins.data(), nMultiplicityBins, multBinArray));
        hRefJES_W = book(Dir::Jets, inclusive,
                         new TH3D("hRefJES_W", "Ref JES Weighted", nRatioBins, ratioBins.data(), nJetPtBins, jetPtBins.data(), nMultiplicityBins, multBinArray));
        hRecoJES_Eta_W =
            book(Dir::Jets, inclusive,
                 new TH3D("hRecoJES_Eta_W", "Reco JES Weighted", nRatioBins, ratioBins.data(), nJetEtaBins, jetEtaBins.data(), nMultiplicityBins, multBinArray));
        hRefJES_Eta_W =
            book(Dir::Jets, inclusive,
                 new TH3D("hRefJES_Eta_W", "Ref JES Weighted", nRatioBins, ratioBins.data(), nJetEtaBins, jetEtaBins.data(), nMultiplicityBins, multBinArray));
        hRecoJES_Eta_Pt100_W =
            book(Dir::Jets, inclusive,
                 new TH3D("hRecoJES_Eta_Pt100_W", "Reco JES Weighted", nRatioBins, ratioBins.data(), nJetEtaBins, jetEtaBins.data(), nMultiplicityBins, multBinArray));
        hRecoJES_Eta_Pt120_W =
            book(Dir::Jets, inclusive,
                 new TH3D("hRecoJES_Eta_Pt120_W", "Reco JES Weighted", nRatioBins, ratioBins.data(), nJetEtaBins, jetEtaBins.data(), nMultiplicityBins, multBinArray));
        hRefJES_Eta_Pt100_W =
            book(Dir::Jets, inclusive,
                 new TH3D("hRefJES_Eta_Pt100_W", "Ref JES Weighted", nRatioBins, ratioBins.data(), nJetEtaBins, jetEtaBins.data(), nMultiplicityBins, multBinArray));
        hRefJES_Eta_Pt120_W =
            book(Dir::Jets, inclusive,
                 new TH3D("hRefJES_Eta_Pt120_W", "Ref JES Weighted", nRatioBins, ratioBins.data(), nJetEtaBins, jetEtaBins.data(), nMultiplicityBins, multBinArray));
    }

    const std::array trkEtaBins{-2.4, -2.1, -1.8, -1.5, -1.3, -1.1, -0.9, -0.8, -0.7, -0.6, -0.5, -0.4, -0.3, -0.2, -0.1, 0.0,
                                0.1,  0.2,  0.3,  0.4,  0.5,  0.6,  0.7,  0.8,  0.9,  1.1,  1.3,  1.5,  1.8,  2.1,  2.4};
    const int nEtaBins = static_cast<int>(trkEtaBins.size()) - 1;
    const std::array trkPtBins{0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 1.0, 1.2, 1.4, 1.6, 2.0, 2.5, 3.0, 4.0, 5.0, 8.0, 12.0, 30.0, 300.0, 1000.0};
    const int nPtBins = static_cast<int>(trkPtBins.size()) - 1;
    hGenTrackPtVsEta = book(Dir::Tracks, tracking,
                            new TH3D("hGenTrackPtVsEta", "Gen Track Pt vs Eta", nEtaBins, trkEtaBins.data(), nPtBins, trkPtBins.data(), nMultiplicityBins, multBinArray));
    hGenTrackPtVsEta_W =
        book(Dir::Tracks, tracking,
             new TH3D("hGenTrackPtVsEta_W", "Gen Track Pt vs Eta Weighted", nEtaBins, trkEtaBins.data(), nPtBins, trkPtBins.data(), nMultiplicityBins, multBinArray));
    hTrackPtVsEta = book(Dir::Tracks, tracking,
                         new TH3D("hRecoTrackPtVsEta", "Reco Track Pt vs Eta", nEtaBins, trkEtaBins.data(), nPtBins, trkPtBins.data(), nMultiplicityBins, multBinArray));
    hTrackPtVsEta_W =
        book(Dir::Tracks, tracking,
             new TH3D("hRecoTrackPtVsEta_W", "Reco Track Pt vs Eta Weighted", nEtaBins, trkEtaBins.data(), nPtBins, trkPtBins.data(), nMultiplicityBins, multBinArray));
    hTrackPtVsEtaCorrected = book(Dir::Tracks, tracking,
                                  new TH3D("hRecoTrackPtVsEtaCorrected", "Reco Track Pt vs Eta Corrected", nEtaBins, trkEtaBins.data(), nPtBins, trkPtBins.data(),
                                           nMultiplicityBins, multBinArray));
    hTrackPtVsEtaCorrected_W = book(Dir::Tracks, tracking,
                                    new TH3D("hRecoTrackPtVsEtaCorrected_W", "Reco Track Pt vs Eta Corrected Weighted", nEtaBins, trkEtaBins.data(), nPtBins,
                                             trkPtBins.data(), nMultiplicityBins, multBinArray));

    hHiHFPlusVsHiHFMinus = book(Dir::Events, qa,
                                new TH2D("hHiHFPlusVsHiHFMinus", "Forward Calorimeter in Positive Eta (p-going)  vs Forward Calorimeter in Minus Eta (Pb-going)", 1000,
                                         0., 500., 1000, 0., 500.));
    hHiHFPlusVsHiHFMinus_W =
        book(Dir::Events, qa,
             new TH2D("hHiHFPlusVsHiHFMinus_W", "Forward Calorimeter in Positive Eta (p-going)  vs Forward Calorimeter in Minus Eta (Pb-going) Weighted", 1000, 0., 500.,
                      1000, 0., 500.));
    hHiHFPlusVsHiHFMinus_WithDijet_W =
        book(Dir::Events, qa,
             new TH2D("hHiHFPlusVsHiHFMinus_WithDijet_W",
                      "Forward Calorimeter in Positive Eta (p-going)  vs Forward Calorimeter in Minus Eta (Pb-going) With Dijet Present Weighted", 1000, 0., 500., 1000,
                      0., 500.));
    hHiHFPlusVsMultiplicity_W =
        book(Dir::Events, qa,
             new TH2D("hHiHFPlusVsMultiplicity_W", "Forward Calorimeter in Positive Eta (p-going)  vs Multiplicity Weighted", 1000, 0.0, 1000., 1000, 0.0, 500.));
    hHiHFMinusVsMultiplicity_W =
        book(Dir::Events, qa,
             new TH2D("hHiHFMinusVsMultiplicity_W", "Forward Calorimeter in Minus Eta (Pb-going)  vs Multiplicity Weighted", 1000, 0.0, 1000., 1000, 0.0, 500.));
    hHiHFPlusVsMultiplicity_WithDijet_W =
        book(Dir::Events, event,
             new TH2D("hHiHFPlusVsMultiplicity_WithDijet_W", "Forward Calorimeter in Positive Eta (p-going)  vs Multiplicity With Dijet Present Weighted", 1000, 0.0,
                      1000., 1000, 0.0, 500.));
    hHiHFMinusVsMultiplicity_WithDijet_W =
        book(Dir::Events, event,
             new TH2D("hHiHFMinusVsMultiplicity_WithDijet_W", "Forward Calorimeter in Minus Eta (Pb-going)  vs Multiplicity With Dijet Present Weighted", 1000, 0.0,
                      1000., 1000, 0.0, 500.));

    Log::done("HistoManagerDiJet: booking histograms");
}

THnSparseD* HistoManagerDiJet::bookSparse(Dir dir, bool save, const char* name, const char* title, int dim, const int* bins, const double* min, const double* max,
                                          std::initializer_list<std::pair<int, const double*>> variableAxes)
{
    auto* h = new THnSparseD(name, title, dim, bins, min, max);
    for (const auto& [axis, edges] : variableAxes)
    {
        if (axis < 0 || axis >= dim) throw std::out_of_range(std::string("HistoManagerDiJet::bookSparse: ") + name + " has no axis " + std::to_string(axis));
        h->GetAxis(axis)->Set(bins[axis], edges);
    }
    h->Sumw2();
    keep(dir, save, h);
    return h;
}

TH1D* HistoManagerDiJet::renamed(TH1D* projection, const char* name, const char* title)
{
    auto* h = static_cast<TH1D*>(projection->Clone(name));
    h->SetTitle(title);
    delete projection;
    return h;
}

void HistoManagerDiJet::projectHistograms()
{
    Log::section("HistoManagerDiJet: projecting histograms");

    // Every projection goes to the Projections folder; the first argument says whether writeOutput saves it
    const bool mc = fIsMC;
    const bool qa = fConfig.saveQA;
    const bool pPb = fCollSystem == CollisionSystem::pPb;
    const bool notPbPb = fCollSystem != CollisionSystem::PbPb;
    const bool ppOrPPb = fCollSystem == CollisionSystem::pp || pPb;
    const bool pPbOrOO = pPb || fCollSystem == CollisionSystem::OO;
    constexpr bool kAlways = true;
    auto project = [this](bool save, TH1D* projection, const char* name, const char* title) { keep(Dir::Projections, save, renamed(projection, name, title)); };

    std::cout << "====>Reco level histograms being projected" << std::endl;
    project(qa, hInclusiveRecoJetsCMFrame->Projection(0), "hInclusiveRecoJetPt", "Inclusive Reco Jet Pt");
    project(qa, hInclusiveRecoJetsCMFrame_W->Projection(0), "hInclusiveRecoJetPt_W", "Inclusive Reco Jet Pt Weighted");
    project(kAlways, hSelectedInclusiveRecoJetsMidRapidity_W->Projection(0), "hSelectedInclusiveRecoJetPt_MidRapidity_W",
            "Selected (Jet Pt > 50) Inclusive Reco Jet Pt MidRapidity Weighted");
    project(qa, hInclusiveRecoJetsCMFrame->Projection(1), "hInclusiveRecoJetEtaCMFrame", "Inclusive Reco Jet Eta CM Frame");
    project(kAlways, hInclusiveRecoJetsCMFrame_W->Projection(1), "hInclusiveRecoJetEtaCMFrame_W", "Inclusive Reco Jet Eta CM Frame Weighted");
    project(qa && pPb, hInclusiveRecoJetsLabFrame->Projection(1), "hInclusiveRecoJetEtaLabFrame", "Inclusive Reco Jet Eta Lab Frame");
    project(qa && pPb, hInclusiveRecoJetsLabFrame_W->Projection(1), "hInclusiveRecoJetEtaLabFrame_W", "Inclusive Reco Jet Eta Lab Frame Weighted");
    project(kAlways, hSelectedInclusiveRecoJetsMidRapidity_W->Projection(1), "hSelectedInclusiveRecoJetEtaMidRapidity_W",
            "Selected (Jet Pt > 50) Inclusive Reco Jet Eta MidRapidity Weighted");

    project(qa, hLeadSubLeadJets->Projection(0), "hLeadingRecoJetPt", "Leading Reco Jet Pt");
    project(qa, hLeadSubLeadJets_W->Projection(0), "hLeadingRecoJetPt_W", "Leading Reco Jet Pt Weighted");
    project(qa, hLeadSubLeadJets->Projection(3), "hSubLeadingRecoJetPt", "SubLeading Reco Jet Pt");
    project(qa, hLeadSubLeadJets_W->Projection(3), "hSubLeadingRecoJetPt_W", "SubLeading Reco Jet Pt Weighted");
    project(kAlways, hLeadSubLeadJets_WithDijet_W->Projection(0), "hLeadingRecoJetPtWithDijet_W", "Leading Reco Jet Pt With Dijet Present Weighted");
    project(kAlways, hLeadSubLeadJets_WithDijet_W->Projection(3), "hSubLeadingRecoJetPtWithDijet_W", "SubLeading Reco Jet Pt With Dijet Present Weighted");
    project(kAlways, hLeadSubLeadJets_WithDijet_DiJetW->Projection(0), "hLeadingRecoJetPtWithDijet_DiJetW", "Leading Reco Jet Pt With Dijet Present With DiJetWeighted");
    project(kAlways, hLeadSubLeadJets_WithDijet_DiJetW->Projection(3), "hSubLeadingRecoJetPtWithDijet_DiJetW",
            "SubLeading Reco Jet Pt With Dijet Present With DiJetWeighted");

    project(kAlways, hMultVsXj_W->ProjectionX(), "hXj_W", "Xj Projection C0 Weighted");
    project(notPbPb, hMultVsXj_DiJetW->ProjectionX(), "hXj_DiJetW", "Xj Projection C0 Dijet Weighted");

    project(qa, hHiHFPlusVsHiHFMinus->ProjectionX(), "hHiHFMinus", "Forward Calorimeter in Minus Eta (Pb-going)");
    project(qa, hHiHFPlusVsHiHFMinus->ProjectionY(), "hHiHFPlus", "Forward Calorimeter in Positive Eta (p-going)");
    project(qa, hHiHFPlusVsHiHFMinus_W->ProjectionX(), "hHiHFMinus_W", "Forward Calorimeter in Minus Eta (Pb-going) Weighted");
    project(qa, hHiHFPlusVsHiHFMinus_W->ProjectionY(), "hHiHFPlus_W", "Forward Calorimeter in Positive Eta (p-going) Weighted");
    project(qa, hHiHFPlusVsHiHFMinus_WithDijet_W->ProjectionX(), "hHiHFMinus_WithDijet_W", "Forward Calorimeter in Minus Eta (Pb-going) With Dijet Present Weighted");
    project(qa, hHiHFPlusVsHiHFMinus_WithDijet_W->ProjectionY(), "hHiHFPlus_WithDijet_W", "Forward Calorimeter in Positive Eta (p-going) With Dijet Present Weighted");

    if (mc)
    {
        std::cout << "====>Gen level histograms being projected" << std::endl;

        project(qa, hInclusiveGenJetsCMFrame->Projection(0), "hInclusiveGenJetPt", "Inclusive Gen Jet Pt");
        project(qa, hInclusiveGenJetsCMFrame_W->Projection(0), "hInclusiveGenJetPt_W", "Inclusive Gen Jet Pt Weighted");
        project(kAlways, hSelectedInclusiveGenJetsMidRapidity_W->Projection(0), "hSelectedInclusiveGenJetPt_MidRapidity_W",
                "Selected (Jet Pt > 50) Inclusive Gen Jet Pt MidRapidity Weighted");
        project(qa, hInclusiveGenJetsCMFrame->Projection(1), "hInclusiveGenJetEtaCMFrame", "Inclusive Gen Jet Eta CM Frame");
        project(kAlways, hInclusiveGenJetsCMFrame_W->Projection(1), "hInclusiveGenJetEtaCMFrame_W", "Inclusive Gen Jet Eta CM Frame Weighted");
        project(qa && pPb, hInclusiveGenJetsLabFrame->Projection(1), "hInclusiveGenJetEtaLabFrame", "Inclusive Gen Jet Eta Lab Frame");
        project(qa && pPb, hInclusiveGenJetsLabFrame_W->Projection(1), "hInclusiveGenJetEtaLabFrame_W", "Inclusive Gen Jet Eta Lab Frame Weighted");
        project(kAlways, hSelectedInclusiveGenJetsMidRapidity_W->Projection(1), "hSelectedInclusiveGenJetEtaMidRapidity_W",
                "Selected (Jet Pt > 50) Inclusive Gen Jet Eta MidRapidity Weighted");

        project(qa, hGenLeadGenSubLeadJets->Projection(0), "hLeadingGenJetPt", "Leading Gen Jet Pt");
        project(qa, hGenLeadGenSubLeadJets_W->Projection(0), "hLeadingGenJetPt_W", "Leading Gen Jet Pt Weighted");
        project(qa, hGenLeadGenSubLeadJets->Projection(3), "hSubLeadingGenJetPt", "SubLeading Gen Jet Pt");
        project(qa, hGenLeadGenSubLeadJets_W->Projection(3), "hSubLeadingGenJetPt_W", "SubLeading Gen Jet Pt Weighted");
        project(kAlways, hGenLeadGenSubLeadJets_WithDijet_W->Projection(0), "hLeadingGenJetPtWithDijet_W", "Leading Gen Jet Pt With Dijet Present Weighted");
        project(kAlways, hGenLeadGenSubLeadJets_WithDijet_W->Projection(3), "hSubLeadingGenJetPtWithDijet_W", "SubLeading Gen Jet Pt With Dijet Present Weighted");
        project(kAlways, hGenLeadGenSubLeadJets_WithDijet_DiJetW->Projection(0), "hLeadingGenJetPtWithDijet_DiJetW",
                "Leading Gen Jet Pt With Dijet Present With DiJetWeighted");
        project(kAlways, hGenLeadGenSubLeadJets_WithDijet_DiJetW->Projection(3), "hSubLeadingGenJetPtWithDijet_DiJetW",
                "SubLeading Gen Jet Pt With Dijet Present With DiJetWeighted");

        project(qa, hInclusiveRefJetsCMFrame->Projection(0), "hInclusiveRefJetPt", "Inclusive Ref Jet Pt");
        project(qa, hInclusiveRefJetsCMFrame_W->Projection(0), "hInclusiveRefJetPt_W", "Inclusive Ref Jet Pt Weighted");
        project(kAlways, hSelectedInclusiveRefJetsMidRapidity_W->Projection(0), "hSelectedInclusiveRefJetPt_MidRapidity_W",
                "Selected (Jet Pt > 50) Inclusive Ref Jet Pt MidRapidity Weighted");

        project(qa, hRefLeadRefSubLeadJets->Projection(0), "hLeadingRefJetPt", "Leading Ref Jet Pt");
        project(qa, hRefLeadRefSubLeadJets_W->Projection(0), "hLeadingRefJetPt_W", "Leading Ref Jet Pt Weighted");
        project(qa, hRefLeadRefSubLeadJets->Projection(3), "hSubLeadingRefJetPt", "SubLeading Ref Jet Pt");
        project(qa, hRefLeadRefSubLeadJets_W->Projection(3), "hSubLeadingRefJetPt_W", "SubLeading Ref Jet Pt Weighted");
        project(kAlways, hRefLeadRefSubLeadJets_WithDijet_W->Projection(0), "hLeadingRefJetPtWithDijet_W", "Leading Ref Jet Pt With Dijet Present Weighted");
        project(kAlways, hRefLeadRefSubLeadJets_WithDijet_W->Projection(3), "hSubLeadingRefJetPtWithDijet_W", "SubLeading Ref Jet Pt With Dijet Present Weighted");
        project(kAlways, hRefLeadRefSubLeadJets_WithDijet_DiJetW->Projection(0), "hLeadingRefJetPtWithDijet_DiJetW",
                "Leading Ref Jet Pt With Dijet Present With DiJetWeighted");
        project(kAlways, hRefLeadRefSubLeadJets_WithDijet_DiJetW->Projection(3), "hSubLeadingRefJetPtWithDijet_DiJetW",
                "SubLeading Ref Jet Pt With Dijet Present With DiJetWeighted");

        project(kAlways, hMultVsGenXj_W->ProjectionX(), "hGenXj_W", "Gen Xj Projection C0 Weighted");
        project(pPb, hMultVsGenXj_DiJetW->ProjectionX(), "hGenXj_DiJetW", "Gen Xj Projection C0 Dijet Weighted");
    }

    // Xj in one multiplicity (HF) bin. FindBin(i) is the bin that contains the value i, not bin i: kept as it was
    auto slice = [this](bool save, auto* h, int i, const TString& name, const TString& title)
    {
        TH1D* projection = h->ProjectionX(name, h->GetYaxis()->FindBin(i), h->GetYaxis()->FindBin(i));
        projection->SetTitle(title);
        keep(Dir::Projections, save, projection);
    };
    std::cout << " ====> Projecting Xj Histograms in Multiplicity Bins" << std::endl;
    for (int i = 0; i < static_cast<int>(fMultiplicityBins.size()) - 1; i++)
    {
        const int lo = static_cast<int>(fMultiplicityBins.at(i));
        const int hi = static_cast<int>(fMultiplicityBins.at(i + 1));
        slice(kAlways, hMultVsXj_W, i, Form("hXj_C%i_W", i), Form("Xj Projection for %i-%i Weighted", lo, hi));
        slice(notPbPb, hMultVsXj_DiJetW, i, Form("hXj_C%i_DiJetW", i), Form("Xj Projection %i-%i Dijet Weighted", lo, hi));
        slice(notPbPb, hMultVsXj_HiHFW, i, Form("hXj_C%i_HiHFW", i), Form("Xj Projection %i-%i HiHF Weighted", lo, hi));
        if (mc)
        {
            slice(kAlways, hMultVsGenXj_W, i, Form("hGenXj_C%i_W", i), Form("Gen Xj Projection %i-%i Weighted", lo, hi));
            slice(ppOrPPb, hMultVsGenXj_DiJetW, i, Form("hGenXj_C%i_DiJetW", i), Form("Gen Xj Projection %i-%i Dijet Weighted", lo, hi));
            slice(kAlways, hMultVsRefXj_W, i, Form("hRefXj_C%i_W", i), Form("Ref Xj Projection %i-%i Weighted", lo, hi));
            slice(ppOrPPb, hMultVsRefXj_DiJetW, i, Form("hRefXj_C%i_DiJetW", i), Form("Ref Xj Projection %i-%i Dijet Weighted", lo, hi));
            slice(kAlways, hMultVsMatchedRefXj_W, i, Form("hMatchedRefXj_C%i_W", i), Form("Matched Ref Xj Projection %i-%i Weighted", lo, hi));
            slice(ppOrPPb, hMultVsMatchedRefXj_DiJetW, i, Form("hMatchedRefXj_C%i_DiJetW", i), Form("Matched Ref Xj Projection %i-%i Dijet Weighted", lo, hi));
        }
    }
    std::cout << "=======>Projecting Xj Histograms in HiHFBins" << std::endl;
    for (int i = 0; i < static_cast<int>(fHiHFEnergyBins.size()) - 1; i++)
    {
        const float lo = static_cast<float>(fHiHFEnergyBins.at(i));
        const float hi = static_cast<float>(fHiHFEnergyBins.at(i + 1));
        slice(pPbOrOO, hHiHFVsXj_W, i, Form("hXj_HiHFC%i_W", i), Form("Xj Projection for HiHF %0.1f-%0.1f Weighted", lo, hi));
        slice(pPbOrOO, hHiHFVsXj_HiHFW, i, Form("hXj_HiHFC%i_HiHFW", i), Form("Xj Projection HiHF %0.1f-%0.1f HiHF Weighted", lo, hi));
    }
    Log::done("HistoManagerDiJet: projecting histograms");
}

void HistoManagerDiJet::writeOutput()
{
    Log::section("HistoManagerDiJet: writing histograms");

    // One folder per Dir, in this order, empty ones too; in each, the histograms to save in the order they were booked
    const std::vector<std::pair<Dir, const char*>> folders = {{Dir::Events, "Events"},       {Dir::Jets, "Jets"},           {Dir::Tracks, "Tracks"},
                                                              {Dir::Quenching, "Quenching"}, {Dir::Unfolding, "Unfolding"}, {Dir::Projections, "Projections"}};
    for (size_t f = 0; f < folders.size(); f++)
    {
        const auto& [dir, folder] = folders[f];
        if (f > 0) gDirectory->cd("..");
        gDirectory->mkdir(folder);
        gDirectory->cd(folder);
        int nWritten = 0;
        for (const Booked& b : fBooked)
        {
            if (b.dir != dir || !b.save) continue;
            b.object->Write();
            nWritten++;
        }
        std::cout << "  ===> " << folder << ": " << nWritten << " histograms written" << std::endl;
    }

    Log::done("HistoManagerDiJet: writing histograms");
}
