/**
 * @file ForestTrees.h
 * @brief The forest trees ForestReader reads: for each tree, the branches it needs and the buffers they are read into.
 *
 * Every branch is declared once, in the tree's attach(): add() for a branch the job cannot run without (init stops if the
 * file lacks it, naming every such branch), addOptional() for one that is read when the file has it: if not, init prints a
 * warning with what is used instead and the job runs on (forests of different productions differ, and skims drop some
 * branches, e.g. highPurity once the high-purity selection is applied). Only the branches that define the events and
 * objects (vertex, MC weight, centrality, jet and track kinematics, generated particles) are required.
 * ForestConfig::skipBranches switches off optional branches even when present.
 * To read a new branch: add a buffer here, one add()/addOptional() line in attach(), and use the buffer in ForestReader.
 */

#ifndef ForestTrees_h
#define ForestTrees_h

// ROOT headers
#include "TChain.h"
// JetAnalysis headers
#include "ForestConfig.h"
#include "Track.h"

// C++ headers
#include <functional>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

//_________________
/// @brief The branches read from one tree
class BranchSet
{
   public:
    BranchSet() = default;
    /// @brief Not copyable: the branches are bound to the addresses of the owner's buffers
    BranchSet(const BranchSet&) = delete;
    BranchSet& operator=(const BranchSet&) = delete;

    /// @brief A branch the reader cannot do without
    template <class T>
    void add(const std::string& name, T* address)
    {
        fBranches.push_back({name, true, "", [address](TChain* chain, const char* n) { chain->SetBranchAddress(n, address); }});
    }
    /// @brief A branch read when the file has it; ifMissing says what is used instead (printed in the report)
    template <class T>
    void addOptional(const std::string& name, T* address, const std::string& ifMissing)
    {
        fBranches.push_back({name, false, ifMissing, [address](TChain* chain, const char* n) { chain->SetBranchAddress(n, address); }});
    }

    /// @brief The same for a std::vector branch, read into *vector: ROOT binds such a branch through a pointer to the object,
    /// which is kept with the binding (the vector stays a plain member of its owner)
    template <class T>
    void add(const std::string& name, std::vector<T>* vector)
    {
        fBranches.push_back({name, true, "", vectorBinder(vector)});
    }
    template <class T>
    void addOptional(const std::string& name, std::vector<T>* vector, const std::string& ifMissing)
    {
        fBranches.push_back({name, false, ifMissing, vectorBinder(vector)});
    }

    /// @brief Switch off every branch of chain, then switch on and bind the declared ones that the file has and that are not in skip.
    /// Warns for each optional branch the file does not have; required ones missing or in skip are listed by requiredMissing()
    void attach(TChain* chain, const std::vector<std::string>& skip);
    /// @brief After attach: "<tree> lacks <branch>, <branch> (<file>)" for the required branches not read, or empty
    const std::string& requiredMissing() const { return fRequiredMissing; }
    /// @brief Whether the branch is read (after attach)
    bool isRead(const std::string& name) const;
    /// @brief Whether name is declared here
    bool declares(const std::string& name) const;
    /// @brief Branches read, missing and skipped
    void print(std::ostream& out) const;

   private:
    template <class T>
    static std::function<void(TChain*, const char*)> vectorBinder(std::vector<T>* vector)
    {
        auto pointer = std::make_shared<std::vector<T>*>(vector);
        return [pointer](TChain* chain, const char* n) { chain->SetBranchAddress(n, pointer.get()); };
    }

    struct Branch
    {
        std::string name;
        bool required;
        std::string ifMissing;
        std::function<void(TChain*, const char*)> bind;
        enum class State
        {
            NotAttached,
            Read,
            Missing,
            Skipped
        } state{State::NotAttached};
    };
    std::string fTreeName;
    std::vector<Branch> fBranches;
    std::string fRequiredMissing;
};

//_________________
/// @brief hiEvtAnalyzer/HiTree: event information
struct EventTreeData
{
    BranchSet branches;
    /// @brief Declare the branches config needs and bind them to chain
    void attach(TChain* chain, const ForestConfig& config);

    unsigned int run{0};
    unsigned long long event{0};
    unsigned int lumi{0};
    float vz{-999.f};
    /// @brief Forward calorimeter energy. hiHFminus is the Pb side in pPb (the branches are swapped accordingly, see declare)
    float hiHFPlus{-1.f};
    float hiHFMinus{-1.f};
    /// @brief PbPb only (OO centrality comes from hiHF_pf)
    int hiBin{-1};
    /// @brief OO: hiHF_pf, the HF energy the OO centrality table is made of
    float hiHFPF{-1.f};
    /// @brief MC
    float ptHatWeight{-1.f};
    float ptHat{-1.f};
    /// @brief OO MC: impact parameter
    float impactParameter{-1.f};
    /// @brief OO skims: multiplicities stored by the skimmer
    int nTrkOff{-1};
    int genNTrkOff{-1};
    int genMultiplicity{-1};
    int subEventMultiplicity{-1};
    int pythiaMultiplicity{-1};
};

//_________________
/// @brief hltanalysis/HltTree or skimanalysis/HltTree: one int per trigger or filter
struct FlagTreeData
{
    BranchSet branches;
    /// @brief Bind one branch per name; a flag the file does not have is not applied (it reads 1: every event passes it)
    void attach(TChain* chain, const std::vector<std::string>& flagNames, const ForestConfig& config);

    std::vector<std::string> names;
    std::vector<int> values;
};

//_________________
/// @brief <jetCollection>/t: reconstructed jets, and in MC the generated jets and the matched (ref) jets
struct JetTreeData
{
    static constexpr int kMaxJets = 1000;

    BranchSet branches;
    void attach(TChain* chain, const ForestConfig& config);
    /// @brief The jtarea branch is read (else the JEC gets ForestConfig::defaultJetArea)
    bool hasArea() const { return fHasArea; }
    /// @brief Every branch of the configured jet ID is read (else the jet ID cannot be applied)
    bool hasJetIdBranches() const { return fHasJetId; }

    int nRef{0};
    float rawPt[kMaxJets]{};
    float eta[kMaxJets]{};
    float phi[kMaxJets]{};
    float wtaEta[kMaxJets]{};
    float wtaPhi[kMaxJets]{};
    float area[kMaxJets]{};
    /// @brief Jet ID type 1
    float trackMax[kMaxJets]{};
    /// @brief Jet ID type 2: PF energy fractions and multiplicities
    float pfNHF[kMaxJets]{};
    float pfNEF[kMaxJets]{};
    float pfCHF[kMaxJets]{};
    float pfMUF[kMaxJets]{};
    float pfCEF[kMaxJets]{};
    int pfCHM[kMaxJets]{};
    int pfCEM[kMaxJets]{};
    int pfNHM[kMaxJets]{};
    int pfNEM[kMaxJets]{};
    int pfMUM[kMaxJets]{};
    /// @brief MC: pT and parton flavours of the matched generated jet (refpt < 0: no match); refparton_flavorForB stays 0
    /// (undefined) for every jet if the forest does not have it
    float refPt[kMaxJets]{};
    int refPartonFlavor[kMaxJets]{};
    int refPartonFlavorForB[kMaxJets]{};
    /// @brief MC: generated jets
    int nGen{0};
    float genPt[kMaxJets]{};
    float genEta[kMaxJets]{};
    float genPhi[kMaxJets]{};
    float genWTAEta[kMaxJets]{};
    float genWTAPhi[kMaxJets]{};

   private:
    bool fHasArea{false};
    bool fHasJetId{false};
};

//_________________
/// @brief <trackTree>/trackTree: reconstructed tracks. AOD forests store C arrays, MiniAOD forests std::vectors with other names
struct TrackTreeData
{
    static constexpr int kMaxTracks = 29999;

    BranchSet branches;
    void attach(TChain* chain, const ForestConfig& config);
    /// @brief Number of tracks in the current event
    int size() const { return fMiniAOD ? static_cast<int>(ptV.size()) : nTrk; }
    /// @brief Track i of the current event
    Track makeTrack(int i) const;
    /// @brief Non-fake primary vertices of the current event (MiniAOD isFakeVtx, ForestConfig::countVertices)
    int nGoodVertices() const;

    // AOD
    int nTrk{0};
    float ptA[kMaxTracks]{};
    float etaA[kMaxTracks]{};
    float phiA[kMaxTracks]{};
    float ptErrA[kMaxTracks]{};
    float dxyA[kMaxTracks]{};
    float dxyErrA[kMaxTracks]{};
    float dzA[kMaxTracks]{};
    float dzErrA[kMaxTracks]{};
    int chargeA[kMaxTracks]{};
    bool highPurityA[kMaxTracks]{};
    float chi2A[kMaxTracks]{};
    unsigned char ndofA[kMaxTracks]{};
    unsigned char nHitsA[kMaxTracks]{};
    unsigned char nLayersA[kMaxTracks]{};
    float pfEcalA[kMaxTracks]{};
    float pfHcalA[kMaxTracks]{};
    float mvaA[kMaxTracks]{};
    unsigned char algoA[kMaxTracks]{};

    // MiniAOD
    std::vector<float> ptV;
    std::vector<float> etaV;
    std::vector<float> phiV;
    std::vector<float> ptErrV;
    std::vector<float> dxyV;
    std::vector<float> dxyErrV;
    std::vector<float> dzV;
    std::vector<float> dzErrV;
    std::vector<char> chargeV;
    std::vector<bool> highPurityV;
    std::vector<float> normChi2V;
    std::vector<char> nHitsV;
    std::vector<char> nLayersV;
    std::vector<float> pfEcalV;
    std::vector<float> pfHcalV;
    std::vector<bool> isFakeVertexV;

   private:
    bool fMiniAOD{false};
    /// @brief highPurity is read; otherwise every track is taken as high purity (skims keep only those)
    bool fHasHighPurity{false};
    /// @brief The track-quality branches are declared (ForestConfig::readTrackQuality)
    bool fQuality{false};
};

//_________________
/// @brief HiGenParticleAna/hi: generated particles (MC)
struct GenParticleTreeData
{
    BranchSet branches;
    void attach(TChain* chain, const ForestConfig& config);

    std::vector<float> pt;
    std::vector<float> eta;
    std::vector<float> phi;
    std::vector<int> charge;
    std::vector<int> pdg;
    std::vector<int> sube;
};

//_________________
/// @brief ggHiNtuplizer/EventTree: rho for the L1FastJet JEC (ForestConfig::useRhoTree)
struct RhoTreeData
{
    BranchSet branches;
    void attach(TChain* chain, const ForestConfig& config)
    {
        branches.add("rho", &rho);
        branches.attach(chain, config.skipBranches);
    }

    float rho{-1.f};
};

#endif  // ForestTrees_h
