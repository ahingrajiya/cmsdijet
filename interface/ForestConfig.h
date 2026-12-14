/**
 * @file ForestConfig.h
 * @brief Everything ForestReader needs to know about a sample: the input, what to read from it and how to correct the jets.
 *
 * Fill it in the driver and give it to the ForestReader constructor, which checks it with validate().
 */

#ifndef ForestConfig_h
#define ForestConfig_h

// C++ headers
#include <cstdint>
#include <string>
#include <vector>

//_________________
struct ForestConfig
{
    enum class FileType
    {
        AOD,
        MiniAOD,
        kUndefined
    };

    enum class System
    {
        pp,
        pPb,
        PbPb,
        OO,
        kUndefined
    };

    /// @brief xrootd redirector of the files stored at Vanderbilt (for xrootdPrefix)
    static constexpr const char* kVanderbiltXrootd = "root://xrootd-vanderbilt.sites.opensciencegrid.org/";

    //
    // Input
    //

    /// @brief A forest (.root) or a text file listing forests, one per line
    std::string inputFile;
    /// @brief Prepended to every file of a file list (e.g. kVanderbiltXrootd for /store/... paths); empty: none
    std::string xrootdPrefix;
    /// @brief Events to read; -1: all
    long long maxEvents{-1};

    //
    // Sample
    //

    FileType fileType{FileType::kUndefined};
    /// @brief OO skim: the event multiplicities are read from the skimmer's branches (nTrkOff, genMult, ...) instead of counted
    bool isSkim{false};
    System system{System::kUndefined};
    /// @brief pPb only: Pb goes to positive eta (swaps hiHFplus and hiHFminus)
    bool isPbGoing{false};
    int energyGeV{0};
    bool isMC{false};

    //
    // Trees and branches to read
    //

    /// @brief HLT paths stored in the event (hltanalysis/HltTree); the tree is read only if this is not empty
    std::vector<std::string> triggers;
    /// @brief Event filters stored in the event (skimanalysis/HltTree); the tree is read only if this is not empty
    std::vector<std::string> filters;
    /// @brief Read <jetCollection>/t
    bool useJets{false};
    std::string jetCollection{"ak4PFJetAnalyzer"};
    /// @brief MC: drop reconstructed jets without a matched gen jet (refpt < 0)
    bool matchedJetsOnly{false};
    /// @brief Read <trackTree>/trackTree
    bool useTracks{false};
    std::string trackTree{"PbPbTracks"};
    /// @brief Also read the track-quality branches (chi2, ndof, hits, layers, pfEcal, pfHcal, MVA, algo) when the file has them
    bool readTrackQuality{false};
    /// @brief Count the non-fake primary vertices (Event::nVertices) from isFakeVtx of the MiniAOD track tree
    bool countVertices{false};
    /// @brief Read the tracks only if the input has the track tree, as the first file chained shows: without it the job
    /// warns and runs without tracks (no reco tracks; the event multiplicity keeps its default). Not with countVertices,
    /// which needs the tree: then it stays required
    bool optionalTrackTree{false};
    /// @brief MC: read the generated particles (HiGenParticleAna/hi)
    bool useGenParticles{false};
    /// @brief Read rho for the L1FastJet JEC from ggHiNtuplizer/EventTree; otherwise defaultRho is used
    bool useRhoTree{false};
    /// @brief Branches not to read even when the file has them, by branch name (e.g. "highPurity"). Only optional branches
    /// can be skipped; init() lists the branches read, missing and skipped, and what is used instead (see ForestTrees.h)
    std::vector<std::string> skipBranches;

    //
    // Jet corrections and jet ID
    //

    /// @brief Directory holding <system>_<energy>/JEC/ (the JEC and JEU files); the default is relative to the working directory
    std::string auxDir{"../aux_files"};
    /// @brief JEC text files, in <auxDir>/<system>_<energy>/JEC/, applied in this order; empty: no JEC
    std::vector<std::string> jecFiles;
    /// @brief Rho (GeV) given to the JEC when it is not read from a tree
    float defaultRho{0.f};
    /// @brief Jet area given to the JEC when the jet tree has no jtarea branch (pi * 0.4^2)
    float defaultJetArea{0.503f};
    /// @brief pPb only: extra JES correction after the JEC (applied to akCs4PFJetAnalyzer jets only, see JetCalibration)
    bool applyPPbJES{false};
    bool useJetID{false};
    /// @brief 1: trackMax / raw pT (PbPb), 2: PF composition (pp, pPb, OO)
    int jetIDType{0};

    /// @brief MC, pPb only: JER smearing of the reconstructed jet pT
    bool jerSmearing{false};
    /// @brief 0: nominal, 1: JER up, -1: JER down
    int jerType{0};
    /// @brief Base seed of the smearing; each jet's number is fixed by it and the jet's raw pT, eta and phi. 0: random, chosen in init
    std::uint64_t jerSeed{1729};

    /// @brief Data only: jet energy uncertainty variation. 0: none, 1: up, -1: down
    int jeuType{0};
    /// @brief JEU text file, in <auxDir>/<system>_<energy>/JEC/
    std::string jeuFile;

    //
    // Centrality
    //

    /// @brief Added to hiBin (Event::hiBinWithShift)
    int hiBinShift{0};

    //
    // Helpers
    //

    bool isAOD() const { return fileType == FileType::AOD; }
    bool isMiniAOD() const { return fileType == FileType::MiniAOD; }
    bool readHlt() const { return !triggers.empty(); }
    bool readSkim() const { return !filters.empty(); }
    /// @brief "pp", "pPb", "PbPb", "OO" (as in the aux_files directory names)
    const char* systemName() const;

    /// @brief Throw std::invalid_argument listing every inconsistent or missing setting
    void validate() const;
};

#endif  // ForestConfig_h
