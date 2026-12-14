/**
 * @file ForestAODReader.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief CMS ForestAOD reader
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef ForestReader_h
#define ForestReader_h

// ROOT headers
#include "Rtypes.h"
#include "TChain.h"
#include "TF1.h"
#include "TString.h"
// JetAnalysis headers
#include "BaseReader.h"
#include "Centrality.h"
#include "Event.h"
#include "EventCut.h"
#include "ForestChain.h"
#include "ForestConfig.h"
#include "ForestTrees.h"
#include "JetCalibration.h"
#include "JetCorrector.h"
#include "JetCut.h"
#include "JetId.h"
#include "JetUncertainty.h"
#include "TFile.h"
#include "TrackCut.h"

// C++ headers
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <list>
#include <memory>
#include <string>
#include <utility>
#include <vector>
//_________________
class ForestReader : public BaseReader
{
   public:
    /// @brief The colliding system (name kept for DiJetAnalysis and HistoManagerDiJet)
    using CollidingSystemType = ForestConfig::System;

    /// @brief Reader of the sample described by config, which is checked here (ForestConfig::validate throws if it is not consistent)
    explicit ForestReader(const ForestConfig& config);
    /// @brief Destructor
    virtual ~ForestReader();

    /// @brief  Initialize input
    int init() override;
    /// @brief Finish (print final information)
    void finish() override;
    /// @brief Read the next event and fill its jets and tracks; nullptr if the event fails the event cut or cannot be read
    std::unique_ptr<Event> returnEvent() override;
    /// @brief Report event from reader
    void report() override;

    /// @brief Event, jet and track selections applied while reading; the reader owns them. All three are needed (init() throws otherwise)
    void setEventCut(std::unique_ptr<EventCut> cut) { fEventCut = std::move(cut); }
    void setJetCut(std::unique_ptr<JetCut> cut) { fJetCut = std::move(cut); }
    void setTrackCut(std::unique_ptr<TrackCut> cut) { fTrackCut = std::move(cut); }

    /// @brief The configuration of this reader
    const ForestConfig& config() const { return fConfig; }
    CollidingSystemType getCollidingSystem() const { return fConfig.system; }
    /// @brief Return amount of events to read
    long long nEventsTotal() const override { return fEvents2Read; }
    /// @brief JER base seed in use (after init(), the one chosen if ForestConfig::jerSeed was 0)
    std::uint64_t jerSeed() const { return fCalibration ? fCalibration->jerSeed() : fConfig.jerSeed; }

   private:
    /// @brief Paths of the trees the configuration reads, the event tree first
    std::vector<std::string> treesToRead() const;
    /// Chain the trees over the input files (ForestChain) and set the number of events to read
    void setupChains();
    /// Declare and bind the branches of every chain (ForestTrees.h) and print what is read
    void setupBranches();

    /// @brief Read the next entry of every tree; false at the end of the input or if the entry cannot be read
    bool readEvent();

    /// @brief What to read and how (fixed at construction)
    ForestConfig fConfig;  //!

    /// @brief Number of events to process from input file(s)
    long long fEvents2Read{0};
    /// @brief How many events were processed
    long long fEventsProcessed{0};

    //
    // Branches of each tree and the buffers they are read into (ForestTrees.h)
    //
    EventTreeData fEvt;             //!
    FlagTreeData fHlt;              //!
    FlagTreeData fSkim;             //!
    JetTreeData fJets;              //!
    TrackTreeData fTracks;          //!
    GenParticleTreeData fGenParts;  //!
    RhoTreeData fRho;               //!

    /// @brief The trees read, chained over the input files (set up in init). Declared after the buffers above, so that the
    /// chains, which hold their addresses, are deleted first
    std::unique_ptr<ForestChain> fForest;  //!

    /// @brief Event, jet and track cuts
    std::unique_ptr<EventCut> fEventCut;  //!
    std::unique_ptr<JetCut> fJetCut;      //!
    std::unique_ptr<TrackCut> fTrackCut;  //!

    /// @brief Jet energy corrections, jet ID (null without ForestConfig::useJetID) and centrality, set up in init()
    std::unique_ptr<JetCalibration> fCalibration;  //!
    std::unique_ptr<JetId> fJetId;                 //!
    std::unique_ptr<Centrality> fCentrality;       //!

    ClassDefOverride(ForestReader, 1)
};

#endif  // #define ForestReader_h