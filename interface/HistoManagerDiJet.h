/**
 * @file HistoManagerDiJet.h
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief Histogram Manager for Dijet Analysis
 * @version 0.1
 * @date 2024-08-28
 *
 * @copyright Copyright (c) 2024
 *
 */

#ifndef HistoManagerDiJet_h
#define HistoManagerDiJet_h

// Jet Analysis headers

#include "BaseHistoManager.h"

// ROOT Headers

#include "ForestReader.h"
#include "TDirectory.h"
#include "TH1.h"
#include "TH2.h"
#include "TH3.h"
#include "THnSparse.h"
#include "TList.h"
#include "TMath.h"
#include "TObject.h"
#include "TProfile.h"
#include "TString.h"

// C++ headers
#include <array>
#include <cstddef>
#include <initializer_list>
#include <utility>
#include <vector>

// Define the logical groups of your histograms
struct HistoConfig
{
    bool saveInclusive = true;   // Core inclusive jet plots
    bool saveRecoDijet = true;   // Main Reco dijet kinematic plots
    bool saveGenDijet = false;   // MC truth plots
    bool saveUnfolding = false;  // Huge response matrices
    bool saveQA = false;         // Multiplicities, Vz, etc.
    bool saveEvent = false;      // Event histograms
    bool saveTracking = false;   // Save Tracking histogram
    bool saveQuenching = false;  // Save quenching histograms
};

class HistoManagerDiJet : public BaseHistoManager
{
   public:
    ///@brief Constructor
    HistoManagerDiJet();
    ///@brief Destructor
    virtual ~HistoManagerDiJet();

    enum class CollisionSystem
    {
        Unknown,
        pp,
        pPb,
        PbPb,
        OO
    };
    ///@brief Initialize Histograms
    void init();
    ///@brief Use MC histograms
    void setIsMC(bool isMC) noexcept { fIsMC = isMC; }
    ///@brief Projection histograms
    void projectHistograms();
    ///@brief Write all historgams to output file
    void writeOutput();
    ///@brief Histogram manager report
    void report();
    ///@brief Set Multiplicity bins
    ///@param bins vector of bin boundaries
    void setMultiplicityBins(const std::vector<double>& bins) { fMultiplicityBins = std::move(bins); }
    /// @brief set Forward Calorimeter energy bins
    /// @param bins vector of bin boundaries
    void setHiHFEnergyBins(const std::vector<double>& bins) { fHiHFEnergyBins = std::move(bins); }
    /// @brief Set Pt bins. It could be average pt bins or leading pt bins
    /// @param bins vector of pt bin boundaries
    void setPtBins(const std::vector<double>& bins) { fPtBins = std::move(bins); }
    /// @brief set xj bins
    /// @param bins xj bin boundaries vector
    void setXjBins(const std::vector<double>& bins) { fXjBins = std::move(bins); }

    ///@brief Set Collision System
    void setForestReader(ForestReader* reader) { fReader = reader; }
    /// @brief Set writing config. Call it, setIsMC and setForestReader before init(): init decides what writeOutput saves
    /// @param config condifguration
    void setConfig(const HistoConfig& config) { fConfig = config; }

    TH1D* hPtHat{nullptr};
    TH1D* hPtHat_W{nullptr};
    TH1D* hHiBin{nullptr};
    TH1D* hHiBin_W{nullptr};
    TH1D* hVz{nullptr};
    TH1D* hVz_W{nullptr};
    TH1D* hNEventsInMult{nullptr};
    TH1D* hRecoMultiplicity_W{nullptr};
    TH1D* hCorrectedMultiplicity_W{nullptr};
    TH1D* hGenMultiplicity_W{nullptr};
    TH1D* hSubEventMultiplicity_W{nullptr};
    TH1D* hSelectedMultiplicity_W{nullptr};
    TH1D* hHiHF_PF{nullptr};
    TH1D* hHiHF_PF_W{nullptr};

    TH2D* hImpactParameterVsHiBin_W{nullptr};
    TH2D* hImpactParameterVsMultiplicity_W{nullptr};
    TH1D* hImpactParameter_W{nullptr};

    TH2D* hInJetMultiplicity_W{nullptr};
    TH2D* hGenInJetMultiplicity_W{nullptr};

    THnSparseD* hMultiplicities{nullptr};
    THnSparseD* hMultiplicities_W{nullptr};
    THnSparseD* hMultiplicities_DiJet_W{nullptr};

    THnSparseD* hInclusiveUncorrectedRecoJets{nullptr};
    THnSparseD* hInclusiveUncorrectedRecoJets_W{nullptr};
    THnSparseD* hInclusiveRecoJetsLabFrame{nullptr};
    THnSparseD* hInclusiveRecoJetsLabFrame_W{nullptr};
    THnSparseD* hInclusiveRecoJetsCMFrame{nullptr};
    THnSparseD* hInclusiveRecoJetsCMFrame_W{nullptr};
    THnSparseD* hSelectedInclusiveRecoJetsMidRapidity_W{nullptr};

    THnSparseD* hJetFlavorFractions_W{nullptr};

    THnSparseD* hInclusiveRefJetsLabFrame{nullptr};
    THnSparseD* hInclusiveRefJetsLabFrame_W{nullptr};
    THnSparseD* hInclusiveRefJetsCMFrame{nullptr};
    THnSparseD* hInclusiveRefJetsCMFrame_W{nullptr};
    THnSparseD* hSelectedInclusiveRefJetsMidRapidity_W{nullptr};

    THnSparseD* hInclusiveGenJetsLabFrame{nullptr};
    THnSparseD* hInclusiveGenJetsLabFrame_W{nullptr};
    THnSparseD* hInclusiveGenJetsCMFrame{nullptr};
    THnSparseD* hInclusiveGenJetsCMFrame_W{nullptr};
    THnSparseD* hSelectedInclusiveGenJetsMidRapidity_W{nullptr};

    THnSparseD* hLeadSubLeadJets{nullptr};
    THnSparseD* hLeadSubLeadJets_W{nullptr};
    THnSparseD* hLeadSubLeadJetsPtHat_W{nullptr};
    THnSparseD* hRefLeadRefSubLeadJets{nullptr};
    THnSparseD* hRefLeadRefSubLeadJets_W{nullptr};
    THnSparseD* hGenLeadGenSubLeadJets{nullptr};
    THnSparseD* hGenLeadGenSubLeadJets_W{nullptr};
    THnSparseD* hGenLeadGenSubLeadJetsPtHat_W{nullptr};
    THnSparseD* hLeadSubLeadJets_MidRapidity_W{nullptr};
    THnSparseD* hGenLeadGenSubLeadJets_MidRapidity_W{nullptr};
    THnSparseD* hRefLeadRefSubLeadJets_MidRapidity_W{nullptr};
    THnSparseD* hLeadSubLeadJets_WithDijet_W{nullptr};
    THnSparseD* hGenLeadGenSubLeadJets_WithDijet_W{nullptr};
    THnSparseD* hRefLeadRefSubLeadJets_WithDijet_W{nullptr};
    THnSparseD* hLeadSubLeadJets_WithDijet_DiJetW{nullptr};
    THnSparseD* hGenLeadGenSubLeadJets_WithDijet_DiJetW{nullptr};
    THnSparseD* hRefLeadRefSubLeadJets_WithDijet_DiJetW{nullptr};
    TH2D* hLeadPtVsHiHFPlus_WithDijet_W{nullptr};
    TH2D* hGenLeadPtVsHiHFPlus_WithDijet_W{nullptr};

    TH2D* hLeadPtvsSubLeadPt_DiJetW{nullptr};
    TH2D* hLeadPtvsSubLeadPt_PtHatW{nullptr};
    TH2D* hRefLeadPtvsRefSubLeadPt_DiJetW{nullptr};
    TH2D* hRefLeadPtvsRefSubLeadPt_PtHatW{nullptr};
    TH2D* hRefLeadPtVsRefSubLeadPtMatched_PtHatW{nullptr};
    TH2D* hRefLeadPtVsRefSubLeadPtMatched_DiJetW{nullptr};
    TH2D* hGenLeadPtvsGenSubLeadPt_DiJetW{nullptr};
    TH2D* hGenLeadPtvsGenSubLeadPt_PtHatW{nullptr};

    TH2D* hInclusiveRecoJetPtVsEtaLabFrame_W{nullptr};
    TH2D* hInclusiveRecoJetPtVsEtaCMFrame_W{nullptr};
    TH2D* hInclusiveUnCorrectedRecoPtVsEtaLabFrame_W{nullptr};
    TH2D* hInclusiveUnCorrectedRecoPtVsEtaCMFrame_W{nullptr};

    TH3D* hRecoJES_W{nullptr};
    TH3D* hRefJES_W{nullptr};
    TH3D* hRecoJES_Eta_W{nullptr};
    TH3D* hRefJES_Eta_W{nullptr};
    TH3D* hRecoJES_Eta_Pt100_W{nullptr};
    TH3D* hRefJES_Eta_Pt100_W{nullptr};
    TH3D* hRecoJES_Eta_Pt120_W{nullptr};
    TH3D* hRefJES_Eta_Pt120_W{nullptr};

    TH2D* hGenLeadingVsGenSubLeading_WO_DiJet_W{nullptr};

    THnSparseD* hRecoQuenching_W{nullptr};
    THnSparseD* hGenQuenching_W{nullptr};
    THnSparseD* hRecoQuenching_WithDijet_W{nullptr};
    THnSparseD* hGenQuenching_WithDijet_W{nullptr};

    TH2D* hMultVsXj_HiHFW{nullptr};
    TH2D* hHiHFVsXj_W{nullptr};
    TH2D* hHiHFVsXj_HiHFW{nullptr};

    TH3D* hMultVsXj_W{nullptr};
    TH3D* hMultVsXj_DiJetW{nullptr};
    TH3D* hMultVsMatchedRefXj_W{nullptr};
    TH3D* hMultVsMatchedRefXj_DiJetW{nullptr};
    TH3D* hMultVsUnflippedMatchedRefXj_W{nullptr};
    TH3D* hMultVsUnflippedMatchedRefXj_DiJetW{nullptr};
    TH3D* hMultVsRefXj_W{nullptr};
    TH3D* hMultVsRefXj_DiJetW{nullptr};
    TH3D* hMultVsMatchedRecoXj_W{nullptr};
    TH3D* hMultVsUnflippedMatchedRecoXj_W{nullptr};
    TH3D* hMultVsGenXj_W{nullptr};
    TH3D* hMultVsGenXj_DiJetW{nullptr};

    TH1D* hVzWithDijet_W{nullptr};
    TH1D* hDeltaPhi_W{nullptr};
    TH1D* hDeltaPhi_WithDiJet_W{nullptr};
    TH1D* hRefDeltaPhi_W{nullptr};
    TH1D* hRefDeltaPhi_WithDiJet_W{nullptr};
    TH1D* hGenDeltaPhi_W{nullptr};
    TH1D* hGenDeltaPhi_WithDiJet_W{nullptr};
    TH1I* hNDijetEvent{nullptr};
    TH1D* hNGenDijetEvent{nullptr};

    TH3D* hTrackPtVsEta{nullptr};
    TH3D* hTrackPtVsEta_W{nullptr};
    TH3D* hGenTrackPtVsEta{nullptr};
    TH3D* hGenTrackPtVsEta_W{nullptr};
    TH3D* hTrackPtVsEtaCorrected{nullptr};
    TH3D* hTrackPtVsEtaCorrected_W{nullptr};
    THnSparseD* hRecoTracks{nullptr};
    THnSparseD* hRecoTracks_W{nullptr};
    THnSparseD* hRecoTracks_Pt1_W{nullptr};
    THnSparseD* hGenTracks{nullptr};
    THnSparseD* hGenTracks_W{nullptr};
    THnSparseD* hGenTracks_Pt1_W{nullptr};

    TH2D* hHiHFPlusVsHiHFMinus{nullptr};
    TH2D* hHiHFPlusVsHiHFMinus_W{nullptr};
    TH2D* hHiHFPlusVsHiHFMinus_WithDijet_W{nullptr};

    TH2D *hHiHFPlusVsMultiplicity_W{nullptr}, *hHiHFMinusVsMultiplicity_W{nullptr};
    TH2D *hHiHFPlusVsMultiplicity_WithDijet_W{nullptr}, *hHiHFMinusVsMultiplicity_WithDijet_W{nullptr};

    TH3D* hResponseMatrix_W{nullptr};
    TH3D* hResponseMatrixA_W{nullptr};
    TH3D* hResponseMatrixB_W{nullptr};

    TH2D* hTotalReco_W{nullptr};
    TH2D* hTotalRecoA_W{nullptr};
    TH2D* hTotalRecoB_W{nullptr};
    TH2D* hTotalRecoFlat_W{nullptr};
    TH2D* hTotalRecoFlatHiHF_W{nullptr};

    TH2D* hTotalTruth_W{nullptr};
    TH2D* hTotalTruthA_W{nullptr};
    TH2D* hTotalTruthB_W{nullptr};
    TH2D* hValidationTruth_W{nullptr};

    TH2D* hMatchedReco_W{nullptr};
    TH2D* hMatchedRecoA_W{nullptr};
    TH2D* hMatchedRecoB_W{nullptr};

    TH2D* hMatchedGen_W{nullptr};
    TH2D* hMatchedGenA_W{nullptr};
    TH2D* hMatchedGenB_W{nullptr};

    TH2D* hLeadPtVsRecoXj_W{nullptr};
    TH2D* hLeadPtVsRefXj_W{nullptr};
    TH2D* hLeadPtVsGenXj_W{nullptr};

    TH1D* hAverageRecoPt_W{nullptr};
    TH1D* hAverageGenPt_W{nullptr};

    TH2D* hHiBinVsMultiplicity_W{nullptr};
    TH2D* hHiBinVsCorrectedMultiplicity_W{nullptr};

   private:
    void setCollisionSystem(const ForestReader& reader);
    bool fIsMC{false};
    CollisionSystem fCollSystem{CollisionSystem::Unknown};

    ForestReader* fReader{nullptr};

    std::vector<double> fMultiplicityBins{};
    std::vector<double> fHiHFEnergyBins{};
    std::vector<double> fPtBins{};
    std::vector<double> fXjBins{};

    /// @brief Output folders, created by writeOutput in this order
    enum class Dir
    {
        Events,
        Jets,
        Tracks,
        Quenching,
        Unfolding,
        Projections
    };
    /// @brief A histogram (or projection), its folder and whether writeOutput saves it
    struct Booked
    {
        TObject* object;
        Dir dir;
        bool save;
    };
    /// @brief Everything booked or projected, in that order; writeOutput writes from here
    std::vector<Booked> fBooked{};  //!

    /// @brief Register a histogram made elsewhere (a projection), without Sumw2
    void keep(Dir dir, bool save, TObject* object) { fBooked.push_back({object, dir, save}); }
    /// @brief Sumw2 a new histogram and register it: hFoo = book(Dir::Jets, saveIt, new TH1D(...)). It is taken out of
    /// gDirectory (whichever file that is when booking), so closing that file cannot delete it; writeOutput writes it
    template <class H>
    H* book(Dir dir, bool save, H* h)
    {
        h->SetDirectory(nullptr);
        h->Sumw2();
        keep(dir, save, h);
        return h;
    }
    /// @brief Make a THnSparseD, give the listed axes variable bins (edges of bins[axis] bins), Sumw2 and register it
    THnSparseD* bookSparse(Dir dir, bool save, const char* name, const char* title, int dim, const int* bins, const double* min, const double* max,
                           std::initializer_list<std::pair<int, const double*>> variableAxes);
    /// @brief The same, with the dimension taken from the axis arrays (number of bins, lower and upper edge of each axis),
    /// which must have the same length
    template <std::size_t N>
    THnSparseD* bookSparse(Dir dir, bool save, const char* name, const char* title, const std::array<int, N>& bins, const std::array<double, N>& min,
                           const std::array<double, N>& max, std::initializer_list<std::pair<int, const double*>> variableAxes)
    {
        return bookSparse(dir, save, name, title, static_cast<int>(N), bins.data(), min.data(), max.data(), variableAxes);
    }
    /// @brief Clone a projection under a new name and title, and delete the original
    TH1D* renamed(TH1D* projection, const char* name, const char* title);

    HistoConfig fConfig;

    ClassDef(HistoManagerDiJet, 2)
};

#endif