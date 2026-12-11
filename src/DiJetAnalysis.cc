/**
 * @file DiJetAnalysis.cc
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief Dijet analysis for pPb and PbPb
 * @version 0.1
 * @date 2024-08-28
 *
 * @copyright Copyright (c) 2024
 *
 */

// Jet Analysis Header
#include "../interface/DiJetAnalysis.h"

#include "../interface/Log.h"

// C++ headers
#include <array>
#include <stdexcept>
#include <tuple>

ClassImp(DiJetAnalysis)

    namespace
{
    template <typename JetIterator, typename Extractor>
    DijetInfo FindDijet(JetIterator begin, JetIterator end, Extractor extractKinematics)
    {
        DijetInfo info;
        if (begin == end) return info;

        for (auto it = begin; it != end; ++it)
        {
            JetKinematics currentJet = extractKinematics(*it);

            if (currentJet.pt > info.lead.pt)
            {
                info.subLead = info.lead;
                info.lead = currentJet;
            }
            else if (currentJet.pt > info.subLead.pt)
            {
                info.subLead = currentJet;
            }
        }
        return info;
    }

    /// @brief Leading and subleading jet pT, eta and phi, the multiplicity bin and pT-hat: the axes of the
    /// leading-subleading sparses (hLeadSubLeadJets*, hRefLeadRefSubLeadJets*, hGenLeadGenSubLeadJets*)
    std::array<double, 8> dijetAxes(const DijetInfo& dijet, const double multiplicityBin, const double ptHat)
    {
        return {dijet.lead.pt, dijet.lead.eta, dijet.lead.phi, dijet.subLead.pt, dijet.subLead.eta, dijet.subLead.phi, multiplicityBin, ptHat};
    }

    /// @brief Banner of a processing step (verbose mode)
    void printBanner(const char* step)
    {
        std::cout << "+++++++++++++++++++++++++++++++++++++++++++++++++++" << std::endl;
        std::cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << std::endl;
        std::cout << "================Processing " << step << "==================" << std::endl;
        std::cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << std::endl;
        std::cout << "+++++++++++++++++++++++++++++++++++++++++++++++++++" << std::endl;
    }

    /// @brief Fills a histogram of the whole sample and the same histogram of the half (A or B) the event is in
    template <class HistogramPtr, class... Values>
    void fillWithHalf(HistogramPtr all, HistogramPtr halfA, HistogramPtr halfB, bool inA, Values... values)
    {
        all->Fill(values...);
        (inA ? halfA : halfB)->Fill(values...);
    }
}  // namespace

DiJetAnalysis::DiJetAnalysis() : BaseAnalysis()
{
}

DiJetAnalysis::~DiJetAnalysis()
{
}

void DiJetAnalysis::init()
{
    Log::section("DiJetAnalysis: initialising");
    report();

    CollSystem(*fReader);

    SetUpTrackingEfficiency(fTrkEffTable);

    if (fUseDijetWeight)
    {
        SetUpDijetWeight(fDijetWeightTable);
    }
    SetUpWeightFunctions();

    Log::done("DiJetAnalysis: initialising");
}

void DiJetAnalysis::SetUpWeightFunctions()
{
    Log::section("DiJetAnalysis: weight functions for " + fCollSystem);
    std::cout << "Use VertexZ Weights : " << std::boolalpha << fDoVzWeight << std::endl;
    std::cout << "Use Multiplicity Weights : " << std::boolalpha << fUseMultiplicityWeight << std::endl;
    std::cout << "Use HiHF Weights : " << std::boolalpha << fUseHiHFWeight << std::endl;
    std::cout << "Use JetPt Weights : " << std::boolalpha << fUseJetPtWeight << std::endl;
    if (fSystem == CollisionSystem::pPb && fIsMC)
    {
        if (fDoVzWeight)
        {
            std::cout << "DiJetAnalysis::SetUpWeightFunctions Setting up Vertex Z Weight Function" << std::endl;
            fVertexZWeight = std::make_unique<TF1>("fVertexZWeight", "pol8", -15.1, 15.1, TF1::EAddToList::kNo);
            fVertexZWeight->SetParameters(0.856516, -0.0159813, 0.00436628, -0.00012862, 2.61129e-05, -4.16965e-07, 1.73711e-08, -3.11953e-09, 6.24993e-10);
        }
        if (fUseMultiplicityWeight)
        {
            std::cout << "DiJetAnalysis::SetUpWeightFunctions Setting up Multiplicity Weight Functions" << std::endl;
            fMultWeightFunctions[0] = std::make_unique<TF1>("fMultWeightFunctions0", "pol2", 10, 60, TF1::EAddToList::kNo);
            fMultWeightFunctions[0]->SetParameters(9.94057e-01, -1.44680e-02, 2.23186e-04);
            fMultWeightFunctions[1] = std::make_unique<TF1>("fMultWeightFunctions1", "pol3", 60, 250, TF1::EAddToList::kNo);
            fMultWeightFunctions[1]->SetParameters(-8.19857e-01, 4.86311e-02, -4.12493e-04, 1.12352e-06);
            // fMultWeightFunctions[2] = new TF1("fMultWeightFunctions2", "pol2", 186, 260,
            // TF1::EAddToList::kNo);
            // fMultWeightFunctions[2]->SetParameters(-1.76375e+00, 1.13405e-02, 1.22664e-05);
        }
    }
    if (fSystem == CollisionSystem::OO)
    {
        if (fUseHiHFWeight && !fIsMC)
        {
            std::cout << "DiJetAnalysis::SetUpWeightFunctions Setting up HiHF Weight Function" << std::endl;
            fHiHFWeight = std::make_unique<TF1>("fHiHFWeight", "pol3", 20, 150, TF1::EAddToList::kNo);
            fHiHFWeight->SetParameters(9.03662e+00, -1.76712e-01, 1.18221e-03, -2.68303e-06);
        }
        if (fUseCentralityWeight && fIsMC)
        {
            std::cout << "DiJetAnalysis::SetUpWeightFunctions Setting up Centrality Weight Functions" << std::endl;
            fCentWeightFunctions[0] = std::make_unique<TF1>("fCentWeightFunctions0", "pol3", 0, 30, TF1::EAddToList::kNo);
            fCentWeightFunctions[0]->SetParameters(1.19999e+01, 7.01699e-01, -4.39143e-02, 6.78303e-04);
            fCentWeightFunctions[1] = std::make_unique<TF1>("fCentWeightFunctions1", "pol3", 30, 180, TF1::EAddToList::kNo);
            fCentWeightFunctions[1]->SetParameters(2.27178e+01, -4.09285e-01, 2.53942e-03, -5.29161e-06);
        }
    }
    if (fSystem == CollisionSystem::pp)
    {
        if (fIsMC && fUseJetPtWeight)
        {
            std::cout << "DiJetAnalysis::SetUpWeightFunctions Setting up JetPt Weight Functions" << std::endl;
            fJetPtWeight = std::make_unique<TF1>("fJetPtWeight", "pol2", 50, 500, TF1::EAddToList::kNo);
            fJetPtWeight->SetParameters(9.54788e-01, 6.57695e-04);
        }
    }
    Log::done("DiJetAnalysis: weight functions for " + fCollSystem);
}

void DiJetAnalysis::SetUpDijetWeight(const std::string& dijetWeightTable)
{
    if (!fUseDijetWeight)
    {
        std::cout << "DiJetAnalysis::SetUpDijetWeight Dijet Weighting is not enabled. Skipping setup." << std::endl;
        return;
    }
    std::string typeStr = "Unknown";
    if (fWeightType == DijetWeightType::Reco)
        typeStr = "Reco";
    else if (fWeightType == DijetWeightType::Ref)
        typeStr = "Ref";
    else if (fWeightType == DijetWeightType::Gen)
        typeStr = "Gen";
    Log::section("DiJetAnalysis: dijet weight (" + typeStr + ")");
    std::cout << "Dijet Weight Table: " << dijetWeightTable << std::endl;
    std::unique_ptr<TFile> localWeightFile(TFile::Open(dijetWeightTable.c_str(), "OPEN"));
    if (!localWeightFile || localWeightFile->IsZombie())
    {
        throw std::runtime_error("DiJetAnalysis::SetUpDijetWeight: cannot open the dijet weight table " + dijetWeightTable);
    }
    TH2D* hDijetWeight = nullptr;
    if (fWeightType == DijetWeightType::Reco)
    {
        hDijetWeight = (TH2D*)localWeightFile->Get("Reco");
    }
    else if (fWeightType == DijetWeightType::Ref)
    {
        hDijetWeight = (TH2D*)localWeightFile->Get("Ref");
    }
    else if (fWeightType == DijetWeightType::Gen)
    {
        hDijetWeight = (TH2D*)localWeightFile->Get("Gen");
    }
    else
    {
        throw std::invalid_argument("DiJetAnalysis::SetUpDijetWeight: set the dijet weight type (Reco, Ref or Gen)");
    }

    if (!hDijetWeight)
    {
        throw std::runtime_error("DiJetAnalysis::SetUpDijetWeight: no " + typeStr + " histogram in " + dijetWeightTable);
    }

    fXBinCount = hDijetWeight->GetNbinsX();
    fYBinCount = hDijetWeight->GetNbinsY();
    std::cout << "Dijet Weight Histogram has " << fXBinCount << " bins in X and " << fYBinCount << " bins in Y" << std::endl;
    fXBinEdges.resize(fXBinCount + 1);
    fYBinEdges.resize(fYBinCount + 1);
    fBinContent.resize(fXBinCount * fYBinCount);
    std::cout << "Dijet Weight Histogram X Axis Edges : " << std::endl;
    std::cout << "\t\t\t\t\t";

    for (int i = 0; i < fXBinCount + 1; i++)
    {
        fXBinEdges[i] = hDijetWeight->GetXaxis()->GetBinLowEdge(i + 1);
        std::cout << fXBinEdges[i] << "  ";
    }
    std::cout << std::endl;
    std::cout << "Dijet Weight Histogram Y Axis Edges : " << std::endl;
    std::cout << "\t\t\t\t\t";
    for (int i = 0; i < fYBinCount + 1; i++)
    {
        fYBinEdges[i] = hDijetWeight->GetYaxis()->GetBinLowEdge(i + 1);
        std::cout << fYBinEdges[i] << "  ";
    }
    std::cout << std::endl;
    for (int i = 1; i <= fXBinCount; i++)
    {
        for (int j = 1; j <= fYBinCount; j++)
        {
            fBinContent[(i - 1) * fYBinCount + (j - 1)] = hDijetWeight->GetBinContent(i, j);
        }
    }
    Log::done("DiJetAnalysis: dijet weight (" + typeStr + ")");
}

int DiJetAnalysis::BinBinarySearch(const std::vector<double>& binEdges, const double& bin)
{
    int lowBin = 0;
    int highBin = binEdges.size() - 2;

    while (lowBin <= highBin)
    {
        int midBin = (highBin + lowBin) / 2;

        if (bin >= binEdges[midBin] && bin < binEdges[midBin + 1])
        {
            return midBin;  // Found the bin
        }
        else if (bin < binEdges[midBin])
        {
            highBin = midBin - 1;
        }
        else
        {
            lowBin = midBin + 1;
        }
    }
    return -1;
}

double DiJetAnalysis::uniform01()
{
    return dist_(gen_);
}

float DiJetAnalysis::CalculateDijetWeight(const DijetInfo& recoDijet, const DijetInfo& genDijet)
{
    if (!fUseDijetWeight) return 1.0f;

    bool recoDijetPass = recoDijet.isValidDijet && recoDijet.deltaPhi > fDeltaPhi;
    if (!recoDijetPass)
    {
        return 1.0f;
    }

    if (fWeightType == DijetWeightType::Reco)
    {
        return getDijetWeight(recoDijet.lead.pt, recoDijet.subLead.pt);
    }
    else if (fWeightType == DijetWeightType::Ref)
    {
        float matchedLead = recoDijet.lead.matchPt;
        float matchedSubLead = recoDijet.subLead.matchPt;

        if (matchedLead < matchedSubLead)
        {
            std::swap(matchedLead, matchedSubLead);
        }
        return getDijetWeight(matchedLead, matchedSubLead);
    }
    else if (fWeightType == DijetWeightType::Gen)
    {
        float weight = getDijetWeight(genDijet.lead.pt, genDijet.subLead.pt);
        if (fSystem == CollisionSystem::pp || fSystem == CollisionSystem::OO)
        {
            // weight *= getWeightMultiplier(genDijet.xj);
            weight = getWeightMultiplier(genDijet.xj);
        }
        return weight;
    }

    return 1.0f;
}

void DiJetAnalysis::SetUpTrackingEfficiency(std::vector<std::string> trackingEfficiencyTable)
{
    if (fSystem == CollisionSystem::pp)
    {
        std::cout << "DiJetAnalysis: no tracking efficiency correction for pp (the corrected multiplicity counts the tracks)" << std::endl;
        return;
    }
    const bool hasTables = fSystem == CollisionSystem::PbPb || fSystem == CollisionSystem::pPb || fSystem == CollisionSystem::OO;
    if (!hasTables || trackingEfficiencyTable.empty())
    {
        Log::warning("DiJetAnalysis::SetUpTrackingEfficiency", "no tracking efficiency table for ", fCollSystem);
        return;
    }
    const std::string title = "DiJetAnalysis: tracking efficiency for " + fCollSystem;
    Log::section(title);
    if (fSystem == CollisionSystem::PbPb)
    {
        std::cout << "Tracking Efficiency Table: " << trackingEfficiencyTable[0] << std::endl;
        fTrkEffPbPb = std::make_unique<TrkEff2018PbPb>("general", "", false, trackingEfficiencyTable[0]);
    }
    else if (fSystem == CollisionSystem::pPb)
    {
        std::cout << "Tracking Efficiency Table: " << trackingEfficiencyTable[0] << std::endl;
        fTrkEffpPb = std::make_unique<TrkEfficiencypPb>(trackingEfficiencyTable[0], fUEType);
    }
    else
    {
        if (trackingEfficiencyTable.size() < 2)
        {
            throw std::invalid_argument("DiJetAnalysis::SetUpTrackingEfficiency: OO needs two tables (minimum bias, QCD)");
        }
        std::cout << "Tracking Efficiency Table for MinimumBias : " << trackingEfficiencyTable[0] << std::endl;
        std::cout << "Tracking Efficiency Table for QCD : " << trackingEfficiencyTable[1] << std::endl;
        fTrkEffOO = std::make_unique<TrkEfficiencyOO>(trackingEfficiencyTable[0], trackingEfficiencyTable[1]);
    }
    Log::done(title);
}

std::pair<int, float> DiJetAnalysis::RecoCorrectedMultiplicity(const Event* event, const double& eventWeight, const double& multiplicityBin)
{
    if (fDebug)
    {
        std::cout << "DiJetAnalysis::CorrectedMultiplicity Calculating Corrected Multiplicity" << std::endl;
    }
    float iCorrectedMult = 0;
    int iRecoMult = 0;
    for (const Track& track : *event->trackCollection())
    {
        if (!isSelectedTrack(track)) continue;
        const double trackPt = track.TrkPt();
        const double trackEta = track.TrkEta();

        iRecoMult++;
        float iCorrectionFactor = 1.0;
        switch (fSystem)
        {
            case CollisionSystem::pp:
                iCorrectedMult += 1;
                break;
            case CollisionSystem::pPb:
            case CollisionSystem::PbPb:
            case CollisionSystem::OO:
                if (!hasTrackingEfficiency())
                {
                    static bool warned = false;  // once per job, not for every track
                    if (!warned)
                        Log::warning("DiJetAnalysis::RecoCorrectedMultiplicity", "no tracking efficiency table for ", fCollSystem, ": corrected multiplicity -1");
                    warned = true;
                    iCorrectedMult = -1;
                    continue;
                }
                iCorrectionFactor = trackingCorrection(trackPt, trackEta, event->hiBin());
                iCorrectedMult += iCorrectionFactor;
                break;
            default:  // unknown system: no correction and no closure histograms
                continue;
        }

        if (fDoTrackingClosures)
        {
            fHM->hTrackPtVsEta->Fill(trackEta, trackPt, multiplicityBin);
            fHM->hTrackPtVsEta_W->Fill(trackEta, trackPt, multiplicityBin, eventWeight);
            fHM->hTrackPtVsEtaCorrected->Fill(trackEta, trackPt, multiplicityBin, iCorrectionFactor);
            fHM->hTrackPtVsEtaCorrected_W->Fill(trackEta, trackPt, multiplicityBin, eventWeight * iCorrectionFactor);
        }
    }
    if (fDebug)
    {
        std::cout << "Corrected Multiplicity: " << iCorrectedMult << std::endl;
    }
    return {iRecoMult, iCorrectedMult};
}

bool DiJetAnalysis::isSelectedTrack(const Track& track) const
{
    const double trackPt = track.TrkPt();
    const double trackEta = track.TrkEta();
    const bool selected = trackPt > fMinTrkPt && trackEta >= fTrkEtaRange[0] && trackEta <= fTrkEtaRange[1];
    if (fDebug)
    {
        std::cout << Form("%5.2f < Track Pt: %5.2f , %5.2f < Track Eta: %5.2f < %5.2f \t %s \n", fMinTrkPt, trackPt, fTrkEtaRange[0], trackEta, fTrkEtaRange[1],
                          selected ? "True" : "False")
                  << std::endl;
    }
    return selected;
}

bool DiJetAnalysis::isSelectedTrack(const GenTrack& track) const
{
    const double trackPt = track.TrkPt();
    const double trackEta = track.TrkEta();
    const int trackCharge = track.TrkChg();
    const bool selected = trackPt > fMinTrkPt && trackEta >= fTrkEtaRange[0] && trackEta <= fTrkEtaRange[1] && trackCharge != 0;
    if (fDebug)
    {
        std::cout << Form("%5.2f < Track Pt: %5.2f , %5.2f <= Track Eta: %5.2f <= %5.2f, Track Charge = %i != 0 \t %s", fMinTrkPt, trackPt, fTrkEtaRange[0], trackEta,
                          fTrkEtaRange[1], trackCharge, selected ? "True" : "False")
                  << std::endl;
    }
    return selected;
}

bool DiJetAnalysis::hasTrackingEfficiency() const
{
    switch (fSystem)
    {
        case CollisionSystem::pPb:
            return fTrkEffpPb != nullptr;
        case CollisionSystem::PbPb:
            return fTrkEffPbPb != nullptr;
        case CollisionSystem::OO:
            return fTrkEffOO != nullptr;
        default:
            return false;
    }
}

float DiJetAnalysis::trackingCorrection(const double trackPt, const double trackEta, const int hiBin) const
{
    switch (fSystem)
    {
        case CollisionSystem::pPb:
            return fTrkEffpPb->getCorrection(trackPt, trackEta);
        case CollisionSystem::PbPb:
            return fTrkEffPbPb->getCorrection(trackPt, trackEta, hiBin);
        case CollisionSystem::OO:
            return fTrkEffOO->getCorrection(trackPt, trackEta, hiBin);
        default:
            return 1.0;
    }
}

std::pair<int, int> DiJetAnalysis::GenSubeMultiplicity(const Event* event, const double& eventWeight, const double& multiplicityBin)
{
    if (!fIsMC)
    {
        Log::warning("DiJetAnalysis::GenSubeMultiplicity", "called for data");
        return {-1, -1};
    }
    if (fDebug)
    {
        std::cout << "DiJetAnalysis::GenSubeMultiplicity Calculating Gen and Subevent Multiplicity" << std::endl;
        if (fSystem == CollisionSystem::pp)
        {
            std::cout << "DiJetAnalysis::GenSubeMultiplicity Calculating Only Gen Multiplicity for "
                         "PYTHIA. Subevent multiplicity can not be calculated for PYTHIA"
                      << std::endl;
        }
        if (fSystem == CollisionSystem::pPb)
        {
            std::cout << "DiJetAnalysis::GenSubeMultiplicity Calculating Only Gen Multiplicity for "
                         "PYTHIA+EPOS. \n Subevent multiplicity can not be calculated for PYTHIA + "
                         "EPOS as information is MISSING in the forest"
                      << std::endl;
        }
    }
    int iGenMult = 0;
    int iSubeMult = 0;
    for (const GenTrack& track : *event->genTrackCollection())
    {
        if (!isSelectedTrack(track)) continue;
        iGenMult++;
        if (fDoTrackingClosures)
        {
            const double trackPt = track.TrkPt();
            const double trackEta = track.TrkEta();
            fHM->hGenTrackPtVsEta->Fill(trackEta, trackPt, multiplicityBin);
            fHM->hGenTrackPtVsEta_W->Fill(trackEta, trackPt, multiplicityBin, eventWeight);
        }
        if (track.TrackSube() > 0) iSubeMult++;
    }
    if (fDebug)
    {
        std::cout << Form("Gen Multiplicity  : %i and Subevent Multiplicity : %i", iGenMult, iSubeMult) << std::endl;
    }
    return {iGenMult, iSubeMult};
}

double DiJetAnalysis::MultiplicityWeight(const double& multiplicity)
{
    if (!fIsMC || fSystem != CollisionSystem::pPb)
    {
        Log::warning("DiJetAnalysis::MultiplicityWeight", "pPb MC only: weight 1");
        return 1.0;
    }

    if (multiplicity < 10)
    {
        if (fDebug)
        {
            std::cout << "Multiplicity is out of range. Returning 1.0" << std::endl;
        }
        return 1.0;
    }
    else if (multiplicity < 60)
    {
        return fMultWeightFunctions[0]->Eval(multiplicity);
    }
    else if (multiplicity < 250)
    {
        return fMultWeightFunctions[1]->Eval(multiplicity);
    }
    else
    {
        if (fDebug)
        {
            std::cout << "Multiplicity is out of range. Returning 1.0" << std::endl;
        }
        return 1.0;
    }
}

float DiJetAnalysis::getDijetWeight(const double& leadPt, const double& subLeadPt)
{
    if (fDebug)
    {
        std::cout << "DiJetAnalysis::DijetWeight Calculating Dijet Weight" << std::endl;
    }
    if (!fIsMC)
    {
        Log::warning("DiJetAnalysis::getDijetWeight", "called for data: weight 0");
        return 0;
    }
    int xBin = BinBinarySearch(fXBinEdges, subLeadPt);
    int yBin = BinBinarySearch(fYBinEdges, leadPt);
    if (xBin < 0 || yBin < 0)
    {
        if (fDebug)
        {
            std::cout << "Bin Edges Out of Range for Lead Pt: " << leadPt << " and SubLead Pt: " << subLeadPt << std::endl;
            std::cout << "XBins: " << xBin << ", YBins: " << yBin << std::endl;
            std::cout << "Returning Dijet Weight = 1.0" << std::endl;
        }
        return 1.0;
    }
    if (fDebug)
    {
        std::cout << "Dijet Weight : " << fBinContent[xBin * fXBinCount + yBin] << std::endl;
    }
    return fBinContent[xBin * fXBinCount + yBin];
}

double DiJetAnalysis::EventWeight(const Event* event)
{
    if (fDebug)
    {
        std::cout << "DiJetAnalysis::EventWeight Calculating Event Weight" << std::endl;
    }
    if (!fIsMC)
    {
        if (fDebug)
        {
            std::cout << "Event Weight is calculated for MonteCarlo Only. MC is set to be FALSE." << std::endl;
            std::cout << "Returning Event Weight = 1" << std::endl;
        }
        return 1.0;
    }

    double ptHatWeight{1.};
    double eventWeight{1.};
    double vzWeight{1.};
    double ptHat = event->ptHat();
    double vertexZ = event->vz();
    double centWeight{1.};
    if (ptHat < 0)
    {
        return 1.0;
    }
    if (fSystem == CollisionSystem::pPb)
    {
        ptHatWeight = pPbptHatWeight(ptHat);
        if (fDoVzWeight)
        {
            vzWeight = fVertexZWeight->Eval(vertexZ);
            vzWeight = 1. / vzWeight;  // Inverse of the vertex Z weight
        }
    }
    else
    {
        ptHatWeight = event->ptHatWeight();
        if (fSystem == CollisionSystem::OO && fUsePtHatReweight) ptHatWeight *= OOPtHatReweight(ptHat);
    }
    centWeight = CentralityWeight(event->hiBin());
    eventWeight = ptHatWeight * vzWeight * centWeight;

    if (fDebug)
    {
        std::cout << "PtHat Weight : " << ptHatWeight << std::endl;
        std::cout << "Vz Weight : " << vzWeight << std::endl;
        std::cout << "Event Weight = PtHat Weight * Vz Weight * Centrality Weight = " << eventWeight << std::endl;
    }

    return eventWeight;
}

double DiJetAnalysis::pPbptHatWeight(const double& pthat)
{
    // Each tuple is {ptHatMin, ptHatMax, factor, eventCount}
    // Magic numbers are (cross section x Nevents generated). These are derived manually and fixed

    const std::vector<std::tuple<double, double, double, double>> ptHatBins = {{15.0, 30.0, 1.0404701e-06, 961104},
                                                                               {30.0, 50.0, 7.7966624e-08, 952110},
                                                                               {50.0, 80.0, 1.0016052e-08, 952554},
                                                                               {80.0, 120.0, 1.3018269e-09, 996844},
                                                                               {120.0, 170.0, 2.2648493e-10, 964681},
                                                                               {170.0, 220.0, 4.0879112e-11, 999260},
                                                                               {220.0, 280.0, 1.1898939e-11, 964336},
                                                                               {280.0, 370.0, 3.3364433e-12, 995036},
                                                                               {370.0, 460.0, 7.6612402e-13, 958160},
                                                                               {460.0, 540.0, 2.1341026e-13, 981427},
                                                                               {540.0, std::numeric_limits<double>::infinity(), 7.9191586e-14, 1000000}};

    for (const auto& [min, max, factor, events] : ptHatBins)
    {
        if (pthat > min && pthat <= max)
        {
            return (factor * events) / fNEventsInSample;
        }
    }

    Log::warning("DiJetAnalysis::pPbptHatWeight", "pT-hat ", pthat, " is outside the table: weight 1");
    return 1.0;  // fallback if ptHat is not in any range
}

void DiJetAnalysis::CollSystem(ForestReader& reader)
{
    ForestReader::CollidingSystemType collSystem = reader.getCollidingSystem();
    {
        Log::section("DiJetAnalysis: collision system");
        if (collSystem == ForestReader::CollidingSystemType::pp)
        {
            fSystem = CollisionSystem::pp;
            fCollSystem = "pp";
            std::cout << "Collision System set to be : pp" << std::endl;
        }
        else if (collSystem == ForestReader::CollidingSystemType::pPb)
        {
            fSystem = CollisionSystem::pPb;
            fCollSystem = "pPb";
            std::cout << "Collision System set to be : pPb" << std::endl;
            std::cout << "Using CM Frame for pPb : " << std::boolalpha << fUseCMFrame << std::endl;
            std::cout << "Eta Boost for pPb : " << fEtaBoost << std::endl;
            if (fIsPbGoing)
                std::cout << "Pb going to positive Eta direction" << std::endl;

            else
                std::cout << "Proton going to positive Eta direction" << std::endl;
        }
        else if (collSystem == ForestReader::CollidingSystemType::PbPb)
        {
            fSystem = CollisionSystem::PbPb;
            fCollSystem = "PbPb";
            std::cout << "Collision System set to : PbPb" << std::endl;
        }
        else if (collSystem == ForestReader::CollidingSystemType::OO)
        {
            fSystem = CollisionSystem::OO;
            fCollSystem = "OO";
            std::cout << "Collision System set to be : OO" << std::endl;
        }
        else
        {
            throw std::invalid_argument("DiJetAnalysis::CollSystem: the reader's collision system is not pp, pPb, PbPb or OO");
        }
        Log::done("DiJetAnalysis: collision system");
    }
}

double DiJetAnalysis::DeltaPhi(const double& phi1, const double& phi2)
{
    double dPhi = phi1 - phi2;
    if (dPhi > TMath::Pi())
    {
        dPhi += -2 * TMath::Pi();
    }
    else if (dPhi <= -TMath::Pi())
    {
        dPhi += 2 * TMath::Pi();
    }
    if (fDebug)
    {
        std::cout << Form("Delta Phi: %f", dPhi) << std::endl;
    }
    return dPhi;
}

double DiJetAnalysis::Asymmetry(const float& leadJetPt, const float& subLeadJetPt)
{
    if (fDebug)
    {
        std::cout << "DiJetAnalysis::Asymmetry : " << subLeadJetPt / leadJetPt << std::endl;
    }
    return subLeadJetPt / leadJetPt;
}

double DiJetAnalysis::HiHFWeight(const double& hiHF)
{
    if (fSystem != CollisionSystem::OO) return 1.0;
    if (fHiHFWeight == nullptr)
    {
        return 1.0;
    }
    if (hiHF < 20 || hiHF > 150)
    {
        return 1.0;
    }
    else
    {
        return fHiHFWeight->Eval(hiHF);
    }
}

float DiJetAnalysis::MoveToCMFrame(const float jetEta) const
{
    if (fSystem != CollisionSystem::pPb)
    {
        return jetEta;
    }
    float jetEtaCM = jetEta;
    if (fUseCMFrame)
    {
        jetEtaCM = jetEta + fEtaBoost;
        if (flipPPbZ()) jetEtaCM = -jetEtaCM;
    }
    if (fDebug)
    {
        std::cout << Form("Jet Eta: %f, Jet Eta CM: %f", jetEta, jetEtaCM) << std::endl;
    }

    return jetEtaCM;
}

float DiJetAnalysis::MoveToLabFrame(const float jetEta) const
{
    float jetEtaLab = jetEta;
    if (fSystem == CollisionSystem::pPb)
    {
        if (flipPPbZ()) jetEtaLab = -jetEtaLab;
    }
    else
    {
        jetEtaLab = jetEta + fEtaBoost;
    }
    if (fDebug)
    {
        std::cout << Form("Jet Eta: %f, Jet Eta Lab: %f", jetEta, jetEtaLab) << std::endl;
    }

    return jetEtaLab;
}

double DiJetAnalysis::CentralityWeight(const int& centrality)
{
    if (fSystem != CollisionSystem::OO || !fIsMC || !fUseCentralityWeight) return 1.0;

    return OODijetCentralityWeight(centrality);
}

bool DiJetAnalysis::CheckDijet(const float& leadpt, const float& leadeta, const float& subleadpt, const float& subleadeta, const bool& leadID, const bool& subleadID)
{
    bool isDijetPt = false;
    if (leadpt > fLeadJetPtLow && subleadpt > fSubLeadJetPtLow)
    {
        if (fDebug)
        {
            std::cout << Form(
                             "DiJet Pt Requirement Satisfied. Leading Jet pt = %f > %f and Sub "
                             "Leading Jet Pt =  %f > %f",
                             leadpt, fLeadJetPtLow, subleadpt, fSubLeadJetPtLow)
                      << std::endl;
        }
        isDijetPt = true;
    }
    bool isDijetLeadEta = false;
    if (leadeta > fLeadJetEtaRange[0] && leadeta < fLeadJetEtaRange[1])
    {
        if (fDebug)
        {
            std::cout << Form(
                             "DiJet Leading Jet Eta Requirement Satisfied. %f < Leading Jet Eta = "
                             "%f < %f",
                             fLeadJetEtaRange[0], leadeta, fLeadJetEtaRange[1])
                      << std::endl;
        }
        isDijetLeadEta = true;
    }
    bool isDijetSubLeadEta = false;
    if (subleadeta > fSubLeadJetEtaRange[0] && subleadeta < fSubLeadJetEtaRange[1])
    {
        if (fDebug)
        {
            std::cout << Form(
                             "DiJet Subleading Jet Eta Requirement Satisfied. %f < Sub Leading Jet "
                             "Eta = %f < %f",
                             fSubLeadJetEtaRange[0], subleadeta, fSubLeadJetEtaRange[1])
                      << std::endl;
        }
        isDijetSubLeadEta = true;
    }
    bool isDijetID = false;
    if (leadID && subleadID)
    {
        if (fDebug)
        {
            std::cout << Form("DiJet ID Requirement Satisfied. Lead Jet ID : %i , Sub Lead Jet ID : %i ", leadID, subleadID) << std::endl;
        }
        isDijetID = true;
    }

    return (isDijetPt && isDijetLeadEta && isDijetSubLeadEta && isDijetID);
}

int DiJetAnalysis::GetDiJetRegion(const float& jetEta)
{
    if (jetEta > -3.3 && jetEta < -1.2)
    {
        return 1;
    }
    else if (jetEta > -1. && jetEta < 1.)
    {
        return 2;
    }
    else if (jetEta > 1.2 && jetEta < 3.3)
    {
        return 3;
    }
    else
    {
        return -1;
    }
}

float DiJetAnalysis::FlipVertexZ(const float vertexz) const
{
    if (fSystem == CollisionSystem::pPb && flipPPbZ()) return -vertexz;
    return vertexz;
}

double DiJetAnalysis::GetJetFlavor(const int& partonFlavor)
{
    if (!fIsMC)
    {
        return 1.0;
    }
    if (partonFlavor == 21)
    {
        return -1.;  // Gluon
    }
    else if (partonFlavor == 0)
    {
        return 0.;  // Quark
    }
    else
    {
        return 1.;  // Undefined
    }
}

void DiJetAnalysis::processEvent(const Event* event)
{
    if (fVerbose) printBanner("Events");
    reportProgress();
    if (!fHM)
    {
        throw std::runtime_error("Oops ! You are missing something ! It is Histogram Manager.");
    }
    double eventWeight = EventWeight(event);

    // Leading and subleading jets: reco, and in MC the generator-level partners of the reco jets (ref) and the gen jets
    const DijetInfo recoDijet = findRecoDijet(event);
    const DijetInfo refDijet = fIsMC ? findRefDijet(event) : DijetInfo{};
    const DijetInfo genDijet = fIsMC ? findGenDijet(event) : DijetInfo{};

    fDijetWeight = CalculateDijetWeight(recoDijet, genDijet);
    if (fSystem == CollisionSystem::pPb && fUseMultiplicityWeight)
    {
        eventWeight *= MultiplicityWeight(static_cast<double>(event->multiplicity()));
    }

    const EventMultiplicities mult = eventMultiplicities(event, eventWeight);
    fillEventHistograms(event, eventWeight, mult);

    processRecoJets(event, eventWeight, mult.selected, recoDijet, refDijet);
    if (fIsMC)
    {
        processGenJets(event, eventWeight, mult.selected, genDijet, recoDijet);
    }

    fillEventActivityHistograms(event, eventWeight, mult, recoDijet);

    // processRecoTracks(event, eventWeight, mult.selected);
    if (fIsMC)
    {
        // processGenTracks(event, eventWeight, mult.selected);
        if (fDoUnfolding)
        {
            unfolding(eventWeight, mult.selected, recoDijet, genDijet);
        }
    }
}

void DiJetAnalysis::reportProgress()
{
    fEventCounter++;
    if (fEventCounter < 50000) return;

    fCycleCounter++;
    std::cout << Form(
                     "DiJetAnalysis::processEvent [INFO] Events processed: %d out of %i. "
                     "Processed Sample fraction: %3.2f%%",
                     fCycleCounter * 50000, fNEventsInSample, static_cast<double>(fCycleCounter * 50000) * 100. / fNEventsInSample)
              << std::endl;
    fEventCounter = {0};
}

DijetInfo DiJetAnalysis::findRecoDijet(const Event* event)
{
    DijetInfo dijet = FindDijet(event->recoJetCollection()->begin(), event->recoJetCollection()->end(),
                                [&](const RecoJet& jet)
                                {
                                    JetKinematics k;
                                    k.pt = jet.ptJECCorr();
                                    k.eta = MoveToCMFrame(jet.eta());
                                    k.phi = jet.phi();
                                    k.id = jet.JetID();
                                    k.flavor = jet.JetPartonFlavorForB();
                                    if (fIsMC)
                                    {
                                        k.matchPt = jet.RefJetPt();
                                    }
                                    return k;
                                });
    selectDijet(dijet, true);
    return dijet;
}

DijetInfo DiJetAnalysis::findRefDijet(const Event* event)
{
    DijetInfo dijet = FindDijet(event->recoJetCollection()->begin(), event->recoJetCollection()->end(),
                                [&](const RecoJet& jet)
                                {
                                    JetKinematics k;
                                    k.pt = jet.RefJetPt();
                                    k.eta = MoveToCMFrame(jet.RefJetEta());
                                    k.phi = jet.RefJetPhi();
                                    k.id = true;
                                    k.flavor = jet.JetPartonFlavorForB();
                                    k.matchPt = jet.ptJECCorr();
                                    return k;
                                });
    selectDijet(dijet, false);
    return dijet;
}

DijetInfo DiJetAnalysis::findGenDijet(const Event* event)
{
    DijetInfo dijet = FindDijet(event->genJetCollection()->begin(), event->genJetCollection()->end(),
                                [&](const GenJet& jet)
                                {
                                    JetKinematics k;
                                    k.pt = jet.pt();
                                    k.eta = MoveToCMFrame(jet.eta());
                                    k.phi = jet.phi();
                                    k.id = true;
                                    return k;
                                });
    selectDijet(dijet, false);
    return dijet;
}

void DiJetAnalysis::selectDijet(DijetInfo& dijet, const bool useJetID)
{
    const bool leadID = useJetID ? dijet.lead.id : true;
    const bool subLeadID = useJetID ? dijet.subLead.id : true;
    dijet.isValidDijet = CheckDijet(dijet.lead.pt, dijet.lead.eta, dijet.subLead.pt, dijet.subLead.eta, leadID, subLeadID);
    if (dijet.isValidDijet)
    {
        dijet.deltaPhi = TMath::Abs(DeltaPhi(dijet.lead.phi, dijet.subLead.phi));
        dijet.xj = Asymmetry(dijet.lead.pt, dijet.subLead.pt);
    }
}

EventMultiplicities DiJetAnalysis::eventMultiplicities(const Event* event, const double eventWeight)
{
    // TODO : Please fix this nonsense of iMultiplicityBin
    // The tracking-closure histograms are binned in the multiplicity of the event, or in centrality for type 4
    const double closureBin = (fMultiplicityType == 4) ? static_cast<double>(event->hiBinWithShift()) : static_cast<double>(event->multiplicity());

    EventMultiplicities mult;
    mult.reco = event->multiplicity();
    std::tie(mult.recoInRange, mult.corrected) = RecoCorrectedMultiplicity(event, eventWeight, closureBin);
    if (fIsMC)
    {
        std::tie(mult.gen, mult.sube) = GenSubeMultiplicity(event, eventWeight, closureBin);
    }
    mult.selected = selectedMultiplicity(event, mult);
    return mult;
}

double DiJetAnalysis::selectedMultiplicity(const Event* event, const EventMultiplicities& mult) const
{
    switch (fMultiplicityType)
    {
        case 0:
            return mult.reco;
        case 1:
            return mult.gen;
        case 2:
            return mult.corrected;
        case 3:  // generated: all charged particles in pp and pPb, those of the underlying event in PbPb, 0 in OO
            return (fSystem == CollisionSystem::pPb || fSystem == CollisionSystem::pp) ? mult.gen : (fSystem == CollisionSystem::PbPb ? mult.sube : 0);
        case 4:
            return event->hiBinWithShift();
        case 5:
            return event->hiHFPlus();
        default:
            return 0;
    }
}

void DiJetAnalysis::fillEventHistograms(const Event* event, const double eventWeight, const EventMultiplicities& mult)
{
    if (fIsMC)
    {
        fHM->hPtHat->Fill(event->ptHat());
        fHM->hPtHat_W->Fill(event->ptHat(), eventWeight);
    }

    fHM->hHiBin->Fill(event->hiBinWithShift());
    fHM->hHiBin_W->Fill(event->hiBinWithShift(), eventWeight);
    fHM->hHiHF_PF->Fill(event->hiHFPF());
    fHM->hHiHF_PF_W->Fill(event->hiHFPF(), eventWeight);

    fHM->hRecoMultiplicity_W->Fill(mult.reco, eventWeight * fDijetWeight);
    fHM->hCorrectedMultiplicity_W->Fill(mult.corrected, eventWeight * fDijetWeight);
    if (fIsMC)
    {
        fHM->hGenMultiplicity_W->Fill(mult.gen, eventWeight * fDijetWeight);
        fHM->hSubEventMultiplicity_W->Fill(mult.sube, eventWeight * fDijetWeight);
    }

    if (fMultiplicityRange[0] < mult.selected && mult.selected < fMultiplicityRange[1])
    {
        fHM->hSelectedMultiplicity_W->Fill(mult.selected, eventWeight * fDijetWeight);
    }
}

void DiJetAnalysis::fillEventActivityHistograms(const Event* event, const double eventWeight, const EventMultiplicities& mult, const DijetInfo& recoDijet)
{
    double iVertexZ = event->vz();
    if (fSystem == CollisionSystem::pPb)
    {
        iVertexZ = FlipVertexZ(iVertexZ);
    }
    fHM->hVz->Fill(iVertexZ);
    fHM->hVz_W->Fill(iVertexZ, eventWeight * fDijetWeight);

    double Multiplicities[7] = {static_cast<double>(mult.reco),
                                static_cast<double>(mult.gen),
                                static_cast<double>(mult.recoInRange),
                                static_cast<double>(mult.corrected),
                                static_cast<double>(mult.sube),
                                static_cast<double>(event->hiBinWithShift()),
                                mult.selected};

    fHM->hMultiplicities_W->Fill(Multiplicities, eventWeight);
    fHM->hHiHFPlusVsHiHFMinus->Fill(event->hiHFMinus(), event->hiHFPlus());
    fHM->hHiHFPlusVsHiHFMinus_W->Fill(event->hiHFMinus(), event->hiHFPlus(), eventWeight);
    fHM->hHiHFPlusVsMultiplicity_W->Fill(mult.selected, event->hiHFPlus(), eventWeight);
    fHM->hHiHFMinusVsMultiplicity_W->Fill(mult.selected, event->hiHFMinus(), eventWeight);
    if (!isBackToBack(recoDijet)) return;

    fHM->hMultiplicities_DiJet_W->Fill(Multiplicities, eventWeight);
    fHM->hHiHFPlusVsHiHFMinus_WithDijet_W->Fill(event->hiHFMinus(), event->hiHFPlus(), eventWeight * HiHFWeight(event->hiHFPlus()));
    fHM->hHiHFPlusVsMultiplicity_WithDijet_W->Fill(mult.reco, event->hiHFPlus(), eventWeight);
    fHM->hHiHFMinusVsMultiplicity_WithDijet_W->Fill(mult.reco, event->hiHFMinus(), eventWeight);
    if (fSystem == CollisionSystem::OO)
    {
        fHM->hHiBinVsMultiplicity_W->Fill(mult.reco, event->hiBinWithShift());
        fHM->hHiBinVsCorrectedMultiplicity_W->Fill(mult.corrected, event->hiBinWithShift());

        float impactPara = event->impactParameter();
        fHM->hImpactParameter_W->Fill(impactPara, eventWeight);
        fHM->hImpactParameterVsHiBin_W->Fill(event->hiBinWithShift(), impactPara, eventWeight);
        fHM->hImpactParameterVsMultiplicity_W->Fill(mult.reco, impactPara, eventWeight);
    }
}

template <class TrackCollection>
int DiJetAnalysis::tracksInJet(const float jetEta, const float jetPhi, const TrackCollection& tracks)
{
    int iInJetMult = 0;
    for (const auto& track : tracks)
    {
        float trackEta = track.TrkEta();
        float trackPhi = track.TrkPhi();

        float dR = std::sqrt(std::pow(jetEta - trackEta, 2) + std::pow(DeltaPhi(jetPhi, trackPhi), 2));

        if (dR <= 0.4)
        {
            iInJetMult++;
        }
    }
    return iInJetMult;
}

void DiJetAnalysis::processRecoJets(const Event* event, const double& eventWeight, const double& multiplicityBin, const DijetInfo& recoDijet, const DijetInfo& refDijet)
{
    if (event->recoJetCollection()->empty())
    {
        if (fVerbose)
        {
            std::cout << "No RecoJets found in the event. Skipping RecoJet processing." << std::endl;
        }
        return;
    }
    if (fVerbose) printBanner("RecoJets");

    for (const RecoJet& jet : *event->recoJetCollection())
    {
        fillRecoJet(event, jet, eventWeight, multiplicityBin);
    }

    fillRecoDijet(event, recoDijet, eventWeight, multiplicityBin);
    if (fIsMC)
    {
        fillRefDijet(event, refDijet, eventWeight, multiplicityBin);
    }
}

void DiJetAnalysis::fillRecoJet(const Event* event, const RecoJet& jet, const double eventWeight, const double multiplicityBin)
{
    float jetPt = jet.ptJECCorr();
    float jetEta = jet.eta();
    float jetPhi = jet.phi();
    float rawPt = jet.pt();
    double jetFlavor = jet.JetPartonFlavorForB();

    if (fIsMC)
    {
        fillJetEnergyScale(jet, eventWeight, multiplicityBin);
    }
    if (fDoInJetMult && jetPt > fSubLeadJetPtLow)
    {
        fHM->hInJetMultiplicity_W->Fill(tracksInJet(jetEta, jetPhi, *event->trackCollection()), event->multiplicity(), eventWeight);
    }

    float jetEtaCM = MoveToCMFrame(jetEta);
    // double jetFlavor = GetJetFlavor(jet.JetPartonFlavorForB());

    double JetQuantities[5] = {jetPt, jetEtaCM, jetPhi, jetFlavor, multiplicityBin};
    double JetQuantitiesLab[5] = {jetPt, jetEta, jetPhi, jetFlavor, multiplicityBin};
    double UnCorrJetQuantities[5] = {rawPt, jetEta, jetPhi, jetFlavor, multiplicityBin};

    fHM->hInclusiveRecoJetsCMFrame->Fill(JetQuantities);
    fHM->hInclusiveRecoJetsCMFrame_W->Fill(JetQuantities, eventWeight);
    if (jetPt > fInclusiveCorrectedJetPtMin && jetEtaCM < fInclusiveJetEtaRange[1] && jetEtaCM > fInclusiveJetEtaRange[0])
    {
        fHM->hSelectedInclusiveRecoJetsMidRapidity_W->Fill(JetQuantities, eventWeight);
    }

    fHM->hInclusiveUncorrectedRecoJets->Fill(UnCorrJetQuantities);
    fHM->hInclusiveUncorrectedRecoJets_W->Fill(UnCorrJetQuantities, eventWeight);
    fHM->hInclusiveUnCorrectedRecoPtVsEtaCMFrame_W->Fill(jetEtaCM, rawPt, eventWeight);
    fHM->hInclusiveRecoJetPtVsEtaCMFrame_W->Fill(jetEtaCM, jetPt, eventWeight);
    if (fSystem == CollisionSystem::pPb)
    {
        fHM->hInclusiveRecoJetsLabFrame->Fill(JetQuantitiesLab);
        fHM->hInclusiveRecoJetsLabFrame_W->Fill(JetQuantitiesLab, eventWeight);
        fHM->hInclusiveUnCorrectedRecoPtVsEtaLabFrame_W->Fill(jetEta, rawPt, eventWeight);
        fHM->hInclusiveRecoJetPtVsEtaLabFrame_W->Fill(jetEta, jetPt, eventWeight);
    }

    if (fIsMC)
    {
        fillRefJet(jet, jetFlavor, eventWeight, multiplicityBin);
    }
}

void DiJetAnalysis::fillJetEnergyScale(const RecoJet& jet, const double eventWeight, const double multiplicityBin)
{
    float jetPt = jet.ptJECCorr();
    float jetEta = jet.eta();
    float refPt = jet.RefJetPt();
    float refEta = jet.RefJetEta();
    float refPhi = jet.RefJetPhi();

    if (TMath::Abs(refEta) < 2.0 && refPt > 15)
    {
        fHM->hRecoJES_W->Fill(jetPt / refPt, jetPt, multiplicityBin, eventWeight);
        fHM->hRefJES_W->Fill(jetPt / refPt, refPt, multiplicityBin, eventWeight);
        if (refPt > 20.0)
        {
            fHM->hRecoJES_Eta_W->Fill(jetPt / refPt, jetEta, multiplicityBin, eventWeight);
            fHM->hRefJES_Eta_W->Fill(jetPt / refPt, refEta, multiplicityBin, eventWeight);
            if (refPt > 100)
            {
                fHM->hRecoJES_Eta_Pt100_W->Fill(jetPt / refPt, jetEta, multiplicityBin, eventWeight);
                fHM->hRefJES_Eta_Pt100_W->Fill(jetPt / refPt, refEta, multiplicityBin, eventWeight);
            }
            if (refPt > 120)
            {
                fHM->hRefJES_Eta_Pt120_W->Fill(jetPt / refPt, refEta, multiplicityBin, eventWeight);
                fHM->hRecoJES_Eta_Pt120_W->Fill(jetPt / refPt, jetEta, multiplicityBin, eventWeight);
            }
        }
    }
    if (TMath::Abs(refEta) < 3.0 && refPt > 30)
    {
        double JetFractions[5] = {refPt, refEta, refPhi, static_cast<double>(TMath::Abs(jet.JetPartonFlavorForB())), multiplicityBin};
        fHM->hJetFlavorFractions_W->Fill(JetFractions, eventWeight);
    }
}

void DiJetAnalysis::fillRefJet(const RecoJet& jet, const double jetFlavor, const double eventWeight, const double multiplicityBin)
{
    float refPt = jet.RefJetPt();
    float refEta = jet.RefJetEta();
    float refPhi = jet.RefJetPhi();
    // refEta is the eta of the gen jet with pT == refpt (no refeta branch needed); -999 when that gen jet
    // was not stored (refpt below the forest's gen-jet threshold), which fails every eta cut below
    float refEtaCM = MoveToCMFrame(refEta);

    double RefJetQuantities[5] = {refPt, refEtaCM, refPhi, jetFlavor, multiplicityBin};
    double RefJetQuantitiesLab[5] = {refPt, MoveToLabFrame(refEta), refPhi, jetFlavor, multiplicityBin};

    fHM->hInclusiveRefJetsCMFrame->Fill(RefJetQuantities);
    fHM->hInclusiveRefJetsCMFrame_W->Fill(RefJetQuantities, eventWeight);
    if (fSystem == CollisionSystem::pPb)
    {
        fHM->hInclusiveRefJetsLabFrame->Fill(RefJetQuantitiesLab);
        fHM->hInclusiveRefJetsLabFrame_W->Fill(RefJetQuantitiesLab, eventWeight);
    }
    if (refPt > fInclusiveCorrectedJetPtMin && refEtaCM < fInclusiveJetEtaRange[1] && refEtaCM > fInclusiveJetEtaRange[0])
    {
        fHM->hSelectedInclusiveRefJetsMidRapidity_W->Fill(RefJetQuantities, eventWeight);
    }
}

void DiJetAnalysis::fillRecoDijet(const Event* event, const DijetInfo& recoDijet, const double eventWeight, const double multiplicityBin)
{
    const auto axes = dijetAxes(recoDijet, multiplicityBin, event->ptHat());
    if (recoDijet.lead.pt > fLeadJetPtLow && recoDijet.subLead.pt > fSubLeadJetPtLow)
    {
        fHM->hLeadSubLeadJets->Fill(axes.data());
        fHM->hLeadSubLeadJets_W->Fill(axes.data(), eventWeight);
    }
    fHM->hLeadSubLeadJetsPtHat_W->Fill(axes.data(), eventWeight);
    if (!recoDijet.isValidDijet) return;

    fHM->hLeadSubLeadJets_MidRapidity_W->Fill(axes.data(), eventWeight);
    fHM->hDeltaPhi_W->Fill(recoDijet.deltaPhi, eventWeight);

    double QuenchingQuantities[6] = {recoDijet.xj, recoDijet.deltaPhi, recoDijet.lead.pt, recoDijet.subLead.pt, multiplicityBin, event->ptHat()};
    fHM->hRecoQuenching_W->Fill(QuenchingQuantities, eventWeight);

    if (isBackToBack(recoDijet))
    {
        fillBackToBackRecoDijet(event, recoDijet, eventWeight, multiplicityBin);
    }
}

void DiJetAnalysis::fillBackToBackRecoDijet(const Event* event, const DijetInfo& recoDijet, const double eventWeight, const double multiplicityBin)
{
    double jetPt = (fUseAveragePt) ? averagePt(recoDijet.lead.pt, recoDijet.subLead.pt) : recoDijet.lead.pt;
    double leadPtWeight = jetPtWeight(recoDijet.lead.pt);
    fHM->hDeltaPhi_WithDiJet_W->Fill(recoDijet.deltaPhi, eventWeight);
    fHM->hMultVsXj_W->Fill(recoDijet.xj, multiplicityBin, jetPt, eventWeight * leadPtWeight);
    fHM->hMultVsXj_DiJetW->Fill(recoDijet.xj, multiplicityBin, jetPt, eventWeight * fDijetWeight);
    fHM->hMultVsXj_HiHFW->Fill(recoDijet.xj, multiplicityBin, eventWeight * HiHFWeight(event->hiHFPlus()));
    fHM->hHiHFVsXj_W->Fill(recoDijet.xj, event->hiHFPlus(), eventWeight);
    fHM->hHiHFVsXj_HiHFW->Fill(recoDijet.xj, event->hiHFPlus(), eventWeight * HiHFWeight(event->hiHFPlus()));
    fHM->hAverageRecoPt_W->Fill(averagePt(recoDijet.lead.pt, recoDijet.subLead.pt), eventWeight);
    const auto axes = dijetAxes(recoDijet, multiplicityBin, event->ptHat());
    fHM->hLeadSubLeadJets_WithDijet_W->Fill(axes.data(), eventWeight * leadPtWeight);
    fHM->hLeadSubLeadJets_WithDijet_DiJetW->Fill(axes.data(), eventWeight * fDijetWeight);

    fHM->hLeadPtvsSubLeadPt_PtHatW->Fill(recoDijet.subLead.pt, recoDijet.lead.pt, eventWeight);
    fHM->hLeadPtvsSubLeadPt_DiJetW->Fill(recoDijet.subLead.pt, recoDijet.lead.pt, eventWeight * fDijetWeight);
    fHM->hVzWithDijet_W->Fill(event->vz(), eventWeight);

    double QuenchingQuantitiesWithDijet[5] = {recoDijet.xj, recoDijet.lead.pt, recoDijet.subLead.pt, multiplicityBin, event->ptHat()};
    fHM->hRecoQuenching_WithDijet_W->Fill(QuenchingQuantitiesWithDijet, eventWeight);
    fHM->hNDijetEvent->Fill(1);
    fHM->hLeadPtVsHiHFPlus_WithDijet_W->Fill(event->hiHFPlus(), recoDijet.lead.pt, eventWeight);
    if (fIsMC)
    {
        fHM->hLeadPtVsRecoXj_W->Fill(recoDijet.xj, recoDijet.lead.pt, eventWeight);
        fillMatchedRefXj(recoDijet, eventWeight, multiplicityBin);
    }

    int recoFlatBin = getFlattenedIndex(recoDijet.xj, recoDijet.lead.pt, fXjBins, fPtBins);
    if (recoFlatBin != -1)
    {
        fHM->hTotalRecoFlat_W->Fill(recoFlatBin, multiplicityBin, eventWeight);
        fHM->hTotalRecoFlatHiHF_W->Fill(recoFlatBin, event->hiHFPlus(), eventWeight);
    }
}

void DiJetAnalysis::fillMatchedRefXj(const DijetInfo& recoDijet, const double eventWeight, const double multiplicityBin)
{
    double matchedRefXj = Asymmetry(recoDijet.lead.matchPt, recoDijet.subLead.matchPt);
    fHM->hMultVsUnflippedMatchedRefXj_W->Fill(matchedRefXj, multiplicityBin, recoDijet.lead.matchPt, eventWeight);
    fHM->hMultVsUnflippedMatchedRefXj_DiJetW->Fill(matchedRefXj, multiplicityBin, recoDijet.lead.matchPt, eventWeight * fDijetWeight);
    double maxMatchedPt = recoDijet.lead.matchPt;
    double minMatchedPt = recoDijet.subLead.matchPt;
    if (matchedRefXj > 1.0)
    {
        matchedRefXj = 1.0 / matchedRefXj;
        maxMatchedPt = recoDijet.subLead.matchPt;
        minMatchedPt = recoDijet.lead.matchPt;
    }

    fHM->hMultVsMatchedRefXj_W->Fill(matchedRefXj, multiplicityBin, maxMatchedPt, eventWeight);
    fHM->hMultVsMatchedRefXj_DiJetW->Fill(matchedRefXj, multiplicityBin, maxMatchedPt, eventWeight * fDijetWeight);
    fHM->hRefLeadPtVsRefSubLeadPtMatched_PtHatW->Fill(minMatchedPt, maxMatchedPt, eventWeight);
    fHM->hRefLeadPtVsRefSubLeadPtMatched_DiJetW->Fill(minMatchedPt, maxMatchedPt, eventWeight * fDijetWeight);
    fHM->hLeadPtVsRefXj_W->Fill(matchedRefXj, maxMatchedPt, eventWeight);
}

void DiJetAnalysis::fillRefDijet(const Event* event, const DijetInfo& refDijet, const double eventWeight, const double multiplicityBin)
{
    const auto axes = dijetAxes(refDijet, multiplicityBin, event->ptHat());
    fHM->hRefLeadRefSubLeadJets->Fill(axes.data());
    fHM->hRefLeadRefSubLeadJets_W->Fill(axes.data(), eventWeight);
    if (!refDijet.isValidDijet) return;

    fHM->hRefLeadRefSubLeadJets_MidRapidity_W->Fill(axes.data(), eventWeight);
    fHM->hRefDeltaPhi_W->Fill(refDijet.deltaPhi, eventWeight);
    if (!isBackToBack(refDijet)) return;

    fHM->hRefDeltaPhi_WithDiJet_W->Fill(refDijet.deltaPhi, eventWeight);
    fHM->hRefLeadRefSubLeadJets_WithDijet_W->Fill(axes.data(), eventWeight);
    fHM->hRefLeadRefSubLeadJets_WithDijet_DiJetW->Fill(axes.data(), eventWeight * fDijetWeight);

    fHM->hRefLeadPtvsRefSubLeadPt_PtHatW->Fill(refDijet.subLead.pt, refDijet.lead.pt, eventWeight);
    fHM->hRefLeadPtvsRefSubLeadPt_DiJetW->Fill(refDijet.subLead.pt, refDijet.lead.pt, eventWeight * fDijetWeight);

    double matchedRecoXj = Asymmetry(refDijet.lead.matchPt, refDijet.subLead.matchPt);
    fHM->hMultVsUnflippedMatchedRecoXj_W->Fill(matchedRecoXj, multiplicityBin, refDijet.lead.matchPt, eventWeight);
    double maxMatchedRecoPt = refDijet.lead.matchPt;
    if (matchedRecoXj > 1.0)
    {
        matchedRecoXj = 1.0 / matchedRecoXj;
        maxMatchedRecoPt = refDijet.subLead.matchPt;
    }
    fHM->hMultVsMatchedRecoXj_W->Fill(matchedRecoXj, multiplicityBin, maxMatchedRecoPt, eventWeight);
    fHM->hMultVsRefXj_W->Fill(refDijet.xj, multiplicityBin, refDijet.lead.pt, eventWeight);
    fHM->hMultVsRefXj_DiJetW->Fill(refDijet.xj, multiplicityBin, refDijet.lead.pt, eventWeight * fDijetWeight);
}

void DiJetAnalysis::processGenJets(const Event* event, const double& eventWeight, const double& multiplicityBin, const DijetInfo& genDijet, const DijetInfo& recoDijet)
{
    if (event->genJetCollection()->empty())
    {
        if (fVerbose)
        {
            std::cout << "No GenJets found in the event. Skipping GenJet processing." << std::endl;
        }
        return;
    }
    if (fVerbose) printBanner("GenJets");

    for (const GenJet& jet : *event->genJetCollection())
    {
        fillGenJet(event, jet, eventWeight, multiplicityBin);
    }

    // Gen leading vs subleading pT in events with a back-to-back reco dijet
    if (isBackToBack(recoDijet))
    {
        fHM->hGenLeadPtvsGenSubLeadPt_PtHatW->Fill(genDijet.subLead.pt, genDijet.lead.pt, eventWeight);
        fHM->hGenLeadPtvsGenSubLeadPt_DiJetW->Fill(genDijet.subLead.pt, genDijet.lead.pt, eventWeight * fDijetWeight);
    }
    fillGenDijet(event, genDijet, eventWeight, multiplicityBin);
}

void DiJetAnalysis::fillGenJet(const Event* event, const GenJet& jet, const double eventWeight, const double multiplicityBin)
{
    float genJetPt = jet.pt();
    float genJetEta = jet.eta();
    float genJetPhi = jet.phi();

    if (fDoInJetMult)
    {
        fHM->hGenInJetMultiplicity_W->Fill(tracksInJet(genJetEta, genJetPhi, *event->genTrackCollection()), event->multiplicity(), eventWeight);
    }

    float genJetEtaCM = MoveToCMFrame(genJetEta);
    double jetFlavor = 1.0;  // Placeholder for jet flavor in gen jets
    double JetQuantities[5] = {genJetPt, genJetEtaCM, genJetPhi, jetFlavor, multiplicityBin};
    double JetQuantitiesLab[5] = {genJetPt, MoveToLabFrame(genJetEta), genJetPhi, jetFlavor, multiplicityBin};
    fHM->hInclusiveGenJetsCMFrame->Fill(JetQuantities);
    fHM->hInclusiveGenJetsCMFrame_W->Fill(JetQuantities, eventWeight);
    if (fSystem == CollisionSystem::pPb)
    {
        fHM->hInclusiveGenJetsLabFrame->Fill(JetQuantitiesLab);
        fHM->hInclusiveGenJetsLabFrame_W->Fill(JetQuantitiesLab, eventWeight);
    }
    if (genJetPt > fInclusiveCorrectedJetPtMin && genJetEtaCM < fInclusiveJetEtaRange[1] && genJetEtaCM > fInclusiveJetEtaRange[0])
    {
        fHM->hSelectedInclusiveGenJetsMidRapidity_W->Fill(JetQuantities, eventWeight);
    }
}

void DiJetAnalysis::fillGenDijet(const Event* event, const DijetInfo& genDijet, const double eventWeight, const double multiplicityBin)
{
    const auto axes = dijetAxes(genDijet, multiplicityBin, event->ptHat());
    if (genDijet.lead.pt > fLeadJetPtLow && genDijet.subLead.pt > fSubLeadJetPtLow)
    {
        fHM->hGenLeadGenSubLeadJets->Fill(axes.data());
        fHM->hGenLeadGenSubLeadJets_W->Fill(axes.data(), eventWeight);
    }
    fHM->hGenLeadGenSubLeadJetsPtHat_W->Fill(axes.data(), eventWeight);
    if (!genDijet.isValidDijet) return;

    fHM->hGenLeadGenSubLeadJets_MidRapidity_W->Fill(axes.data(), eventWeight);
    fHM->hGenDeltaPhi_W->Fill(genDijet.deltaPhi, eventWeight);

    double QuenchingQuantities[6] = {genDijet.xj, genDijet.deltaPhi, genDijet.lead.pt, genDijet.subLead.pt, multiplicityBin, event->ptHat()};
    fHM->hGenQuenching_W->Fill(QuenchingQuantities, eventWeight);
    fHM->hGenLeadPtVsHiHFPlus_WithDijet_W->Fill(event->hiHFPlus(), genDijet.lead.pt, eventWeight);
    if (!isBackToBack(genDijet)) return;

    fHM->hGenDeltaPhi_WithDiJet_W->Fill(genDijet.deltaPhi, eventWeight);
    fHM->hMultVsGenXj_W->Fill(genDijet.xj, multiplicityBin, genDijet.lead.pt, eventWeight);
    fHM->hMultVsGenXj_DiJetW->Fill(genDijet.xj, multiplicityBin, genDijet.lead.pt, eventWeight * fDijetWeight);
    fHM->hNGenDijetEvent->Fill(1);

    double QuenchingQuantitiesWithDijet[5] = {genDijet.xj, genDijet.lead.pt, genDijet.subLead.pt, multiplicityBin, event->ptHat()};
    fHM->hGenQuenching_WithDijet_W->Fill(QuenchingQuantitiesWithDijet, eventWeight);
    fHM->hLeadPtVsGenXj_W->Fill(genDijet.xj, genDijet.lead.pt, eventWeight);
    fHM->hGenLeadGenSubLeadJets_WithDijet_W->Fill(axes.data(), eventWeight);
    fHM->hGenLeadGenSubLeadJets_WithDijet_DiJetW->Fill(axes.data(), eventWeight * fDijetWeight);
}

void DiJetAnalysis::processRecoTracks(const Event* event, const double& eventWeight, const double& multiplicityBin)
{
    if (event->trackCollection()->empty())
    {
        if (fVerbose)
        {
            std::cout << "No RecoTracks found in the event. Skipping RecoTrack processing." << std::endl;
        }
        return;
    }
    if (fVerbose) printBanner("RecoTracks");

    for (const Track& track : *event->trackCollection())
    {
        float trackPt = track.TrkPt();
        float trackEta = track.TrkEta();
        float trackPhi = track.TrkPhi();

        double trackQuantities[4] = {trackPt, trackEta, trackPhi, multiplicityBin};

        fHM->hRecoTracks->Fill(trackQuantities);
        fHM->hRecoTracks_W->Fill(trackQuantities, eventWeight);
        if (isSelectedTrack(track)) fHM->hRecoTracks_Pt1_W->Fill(trackQuantities, eventWeight);
    }
}

void DiJetAnalysis::processGenTracks(const Event* event, const double& eventWeight, const double& multiplicityBin)
{
    if (event->genTrackCollection()->empty())
    {
        if (fVerbose)
        {
            std::cout << "No GenTracks found in the event. Skipping GenTrack processing." << std::endl;
        }
        return;
    }
    if (fVerbose) printBanner("GenTracks");

    for (const GenTrack& track : *event->genTrackCollection())
    {
        double trackPt = track.TrkPt();
        double trackEta = track.TrkEta();
        double trackPhi = track.TrkPhi();

        double trackQuantities[4] = {trackPt, trackEta, trackPhi, multiplicityBin};
        fHM->hGenTracks->Fill(trackQuantities);
        fHM->hGenTracks_W->Fill(trackQuantities, eventWeight);
        if (isSelectedTrack(track)) fHM->hGenTracks_Pt1_W->Fill(trackQuantities, eventWeight);
    }
}

void DiJetAnalysis::unfolding(const double& eventWeight, const double& multBin, const DijetInfo& recoDijet, const DijetInfo& genDijet)
{
    const int genFlatBin = unfoldingBin(genDijet);
    const int recoFlatBin = unfoldingBin(recoDijet);
    // Sample A or B for the closure test: one random number per event
    const bool inSampleA = uniform01() <= 0.5;

    if (recoFlatBin != -1 && genFlatBin != -1 && dijetsMatch(recoDijet, genDijet))
    {
        fillResponse(recoFlatBin, genFlatBin, multBin, eventWeight, inSampleA);
    }
    if (recoFlatBin != -1)
    {
        fillWithHalf(fHM->hTotalReco_W, fHM->hTotalRecoA_W, fHM->hTotalRecoB_W, inSampleA, recoFlatBin, multBin, eventWeight);
    }
    if (genFlatBin != -1)
    {
        fillWithHalf(fHM->hTotalTruth_W, fHM->hTotalTruthA_W, fHM->hTotalTruthB_W, inSampleA, genFlatBin, multBin, eventWeight);
        fHM->hValidationTruth_W->Fill(genFlatBin, multBin, eventWeight * getWeightFactor(genDijet.xj));
    }
}

int DiJetAnalysis::unfoldingBin(const DijetInfo& dijet)
{
    if (!isBackToBack(dijet)) return -1;
    return getFlattenedIndex(dijet.xj, dijet.lead.pt, fXjBins, fPtBins);
}

bool DiJetAnalysis::dijetsMatch(const DijetInfo& recoDijet, const DijetInfo& genDijet)
{
    const bool leadWithLead = jetMatching(recoDijet.lead.eta, recoDijet.lead.phi, genDijet.lead.eta, genDijet.lead.phi) &&
                              jetMatching(recoDijet.subLead.eta, recoDijet.subLead.phi, genDijet.subLead.eta, genDijet.subLead.phi);
    if (leadWithLead) return true;
    // Leading and subleading jets swapped between reco and gen
    return jetMatching(recoDijet.lead.eta, recoDijet.lead.phi, genDijet.subLead.eta, genDijet.subLead.phi) &&
           jetMatching(recoDijet.subLead.eta, recoDijet.subLead.phi, genDijet.lead.eta, genDijet.lead.phi);
}

void DiJetAnalysis::fillResponse(int recoBin, int genBin, double multBin, double eventWeight, bool inSampleA)
{
    fillWithHalf(fHM->hResponseMatrix_W, fHM->hResponseMatrixA_W, fHM->hResponseMatrixB_W, inSampleA, recoBin, genBin, multBin, eventWeight);
    fillWithHalf(fHM->hMatchedReco_W, fHM->hMatchedRecoA_W, fHM->hMatchedRecoB_W, inSampleA, recoBin, multBin, eventWeight);
    fillWithHalf(fHM->hMatchedGen_W, fHM->hMatchedGenA_W, fHM->hMatchedGenB_W, inSampleA, genBin, multBin, eventWeight);
}

bool DiJetAnalysis::areDoublesEqual(const double& a, const double& b)
{
    return std::fabs(a - b) <= fEpsilon * std::max(std::fabs(a), std::fabs(b));
}

double DiJetAnalysis::averagePt(const double& leadpt, const double& subleadpt)
{
    return (leadpt + subleadpt) / 2.0;
}

int DiJetAnalysis::getBinIndex(const double value, const std::vector<double>& bins)
{
    if (bins.empty()) return -1;
    auto it = std::upper_bound(bins.begin(), bins.end(), value);
    int binIndex = std::distance(bins.begin(), it);
    return binIndex;
}

int DiJetAnalysis::getFlattenedIndex(const double xj, const double pt, const std::vector<double>& xjBins, const std::vector<double>& ptBins)
{
    int xjBinIndex = getBinIndex(xj, xjBins);
    int ptBinIndex = getBinIndex(pt, ptBins);

    int nXjBins = xjBins.size() - 1;
    int nPtBins = ptBins.size() - 1;

    if (xjBinIndex == 0 || xjBinIndex > nXjBins || ptBinIndex == 0 || ptBinIndex > nPtBins) return -1;
    int flatBin = (xjBinIndex - 1) * nPtBins + ptBinIndex;

    return flatBin;
}

bool DiJetAnalysis::jetMatching(const double& recoEta, const double& recoPhi, const double& genEta, const double& genPhi)
{
    double dist = sqrt(pow(recoEta - genEta, 2) + pow((recoPhi - genPhi), 2));
    if (dist < 0.2)
        return true;
    else
        return false;
}

float DiJetAnalysis::jetPtWeight(const double& recoLeadPt)
{
    if (!fIsMC) return 1.0;
    if (fSystem != CollisionSystem::pp) return 1.0;
    if (fJetPtWeight == nullptr) return 1.0;
    if (recoLeadPt < 50 || recoLeadPt > 500) return 1.0;

    return fJetPtWeight->Eval(recoLeadPt);
}
double DiJetAnalysis::getWeightMultiplier(double xj)
{
    return 1.0 - (0.10 / (1.0 + std::exp(-20. * (xj - 1.0))));
}

double DiJetAnalysis::getWeightFactor(double xj)
{
    return 1.0 + 1.0 * exp(-0.5 * pow((xj - 0.55) / 0.10, 2)) - 0.5 * exp(-0.5 * pow((xj - 0.95) / 0.07, 2));
}

void DiJetAnalysis::report()
{
    TString reportString = "\n===========DiJetAnalysis::Reporting Analysis Setup===============\n";
    reportString += Form("Is MC :                            :  %s \n", (fIsMC) ? "True" : "False");
    reportString += Form("Inclusive Jet Pt Cut               :  %5.2f \n", fInclusiveCorrectedJetPtMin);
    reportString += Form("Inclusive Jet Eta Range            :  %5.2f < eta < %5.2f \n", fInclusiveJetEtaRange[0], fInclusiveJetEtaRange[1]);
    reportString += Form("Leading Jet Pt Cut                 :  %5.2f \n", fLeadJetPtLow);
    reportString += Form("SubLeading Jet Pt Cut              :  %5.2f \n", fSubLeadJetPtLow);
    reportString += Form("Delta Phi Cut                      :  %5.2f \n", fDeltaPhi);
    reportString += Form("Leading Jet Eta Range              :  %5.2f < eta < %5.2f \n", fLeadJetEtaRange[0], fLeadJetEtaRange[1]);
    reportString += Form("SubLeading Jet Eta Range           :  %5.2f < eta < %5.2f \n", fSubLeadJetEtaRange[0], fSubLeadJetEtaRange[1]);
    reportString += Form("Do Dijet Weight                    :  %s \n", (fUseDijetWeight) ? "True" : "False");
    reportString += Form("Min Track Pt Cut                   :  %5.2f \n", fMinTrkPt);
    reportString += Form("Track Eta Range                    :  %5.2f < eta < %5.2f \n", fTrkEtaRange[0], fTrkEtaRange[1]);
    reportString += Form("Do InJet Multiplicity              :  %s \n", (fDoInJetMult) ? "True" : "False");
    reportString += Form("Use Vz Weights                     :  %s \n", (fDoVzWeight) ? "True" : "False");
    reportString += Form("Use Multiplicity Weights           :  %s \n", (fUseMultiplicityWeight) ? "True" : "False");
    reportString += Form("Underlying Event Type              :  %s \n", fUEType.c_str());
    reportString += Form("Do Tracking Closure                :  %s \n", (fDoTrackingClosures) ? "True" : "False");
    reportString += "===============================================================\n";

    std::cout << reportString.Data() << std::endl;

    // if () reportString
}

TList* DiJetAnalysis::getOutputList()
{
    TList* outputList = new TList();
    return outputList;
}

void DiJetAnalysis::finish()
{
    std::cout << "DiJetAnalysis::finish [INFO] Finishing the analysis" << std::endl;
}