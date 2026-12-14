/**
 * @file ForestAODReader.cc
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief CMS ForestAOD reader
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

// Jet analysis headers
#include "../interface/ForestReader.h"

#include "../interface/Log.h"

// C++ headers
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
/// Paths of the forest trees read
const std::string kEventTree{"hiEvtAnalyzer/HiTree"};
const std::string kHltTree{"hltanalysis/HltTree"};
const std::string kSkimTree{"skimanalysis/HltTree"};
const std::string kGenParticleTree{"HiGenParticleAna/hi"};
const std::string kRhoTree{"ggHiNtuplizer/EventTree"};
std::string jetTree(const ForestConfig& c)
{
    return c.jetCollection + "/t";
}
std::string trackTree(const ForestConfig& c)
{
    return c.trackTree + "/trackTree";
}
}  // namespace

ClassImp(ForestReader)

    //_________________
    ForestReader::ForestReader(const ForestConfig& config) : fConfig{config}
{
    fConfig.validate();
}

//_________________
// The cuts, chains, calibration, jet ID and centrality are unique_ptr members. Every event returned by returnEvent()
// belongs to the caller (Manager deletes it)
ForestReader::~ForestReader() = default;

//_________________
int ForestReader::init()
{
    Log::section("ForestReader: initialising");
    int status = 0;
    if (!fEventCut || !fJetCut || !fTrackCut)
    {
        throw std::runtime_error("ForestReader::init(): set the event, jet and track cuts (setEventCut, setJetCut, setTrackCut) first");
    }
    // Without the quality branches every chi2/nHits/calo/MVA value would read as 0
    if (fConfig.useTracks && fTrackCut->needsTrackQuality() && !fConfig.readTrackQuality)
    {
        throw std::runtime_error("ForestReader::init(): the track cut uses chi2, hits, calorimeter matching or MVA: set ForestConfig::readTrackQuality");
    }

    setupChains();
    // Setup branches to read
    setupBranches();
    // Jet energy corrections (prints its setup and throws if a JEC/JEU file is missing), jet ID and centrality
    fCalibration = std::make_unique<JetCalibration>(fConfig);
    if (fConfig.useJetID && fConfig.useJets && !fJets.hasJetIdBranches()) fConfig.useJetID = false;  // warned at setupBranches
    if (fConfig.useJetID) fJetId = std::make_unique<JetId>(fConfig.system, fConfig.jetIDType);
    fCentrality = std::make_unique<Centrality>(fConfig);
    fEventCut->report();
    fJetCut->report();
    fTrackCut->report();

    Log::done("ForestReader: initialising");
    return status;
}

//_________________
void ForestReader::finish()
{
    if (fForest) fForest->printSummary(std::cerr);
    if (fEventCut)
    {
        std::cout << "EventCut: " << fEventCut->eventsPassed() << " events passed, " << fEventCut->eventsFailed() << " failed" << std::endl;
    }
}

//_________________
std::vector<std::string> ForestReader::treesToRead() const
{
    std::vector<std::string> trees{kEventTree};
    if (fConfig.readHlt()) trees.push_back(kHltTree);
    if (fConfig.readSkim()) trees.push_back(kSkimTree);
    if (fConfig.useJets) trees.push_back(jetTree(fConfig));
    if (fConfig.useTracks) trees.push_back(trackTree(fConfig));
    if (fConfig.isMC && fConfig.useGenParticles) trees.push_back(kGenParticleTree);
    if (fConfig.useRhoTree) trees.push_back(kRhoTree);
    return trees;
}

//_________________
void ForestReader::setupChains()
{
    Log::section("ForestReader: input files");
    // Vertex counting reads the track tree, so it is required then even if optionalTrackTree is set
    std::vector<std::string> optional;
    if (fConfig.useTracks && fConfig.optionalTrackTree && !fConfig.countVertices) optional.push_back(trackTree(fConfig));
    fForest = std::make_unique<ForestChain>(treesToRead(), optional);
    fForest->addInput(fConfig.inputFile, fConfig.xrootdPrefix);
    if (fConfig.useTracks && !fForest->tree(trackTree(fConfig)))
    {
        fConfig.useTracks = false;
        fConfig.readTrackQuality = false;
        Log::warning("ForestReader", "the input has no ", trackTree(fConfig), ": running without tracks (no reco tracks, in-jet multiplicity 0, event multiplicity ",
                     Event{}.multiplicity(), " for every event)");
    }
    fEvents2Read = fForest->entries();
    if (fConfig.maxEvents != -1 && fConfig.maxEvents < fEvents2Read)
        fEvents2Read = fConfig.maxEvents;
    else if (fConfig.maxEvents > fEvents2Read)
        Log::warning("ForestReader", "maxEvents ", fConfig.maxEvents, " is more than the input has: reading all ", fEvents2Read);
    std::cout << "Total number of events to read: " << fEvents2Read << std::endl;
    Log::done("ForestReader: input files");
}

//_________________
void ForestReader::setupBranches()
{
    // Each tree declares the branches the configuration needs and reads those the file has (ForestTrees.h)
    fEvt.attach(fForest->tree(kEventTree), fConfig);
    if (TChain* t = fForest->tree(kHltTree)) fHlt.attach(t, fConfig.triggers, fConfig);
    if (TChain* t = fForest->tree(kSkimTree)) fSkim.attach(t, fConfig.filters, fConfig);
    if (TChain* t = fForest->tree(jetTree(fConfig))) fJets.attach(t, fConfig);
    if (TChain* t = fForest->tree(trackTree(fConfig))) fTracks.attach(t, fConfig);
    if (TChain* t = fForest->tree(kGenParticleTree)) fGenParts.attach(t, fConfig);
    if (TChain* t = fForest->tree(kRhoTree)) fRho.attach(t, fConfig);

    const std::vector<std::pair<std::string, const BranchSet*>> sets{{kEventTree, &fEvt.branches},
                                                                     {kHltTree, &fHlt.branches},
                                                                     {kSkimTree, &fSkim.branches},
                                                                     {jetTree(fConfig), &fJets.branches},
                                                                     {trackTree(fConfig), &fTracks.branches},
                                                                     {kGenParticleTree, &fGenParts.branches},
                                                                     {kRhoTree, &fRho.branches}};
    // The branches the job cannot run without: stop with all of them named (the optional ones were warned about)
    std::string requiredMissing;
    for (const auto& [path, set] : sets)
        if (!set->requiredMissing().empty()) requiredMissing += "\n  " + set->requiredMissing();
    if (!requiredMissing.empty()) throw std::runtime_error("ForestReader: the job cannot run without these branches:" + requiredMissing);

    // A name that no tree reads is most likely a typo
    for (const std::string& name : fConfig.skipBranches)
    {
        if (std::none_of(sets.begin(), sets.end(), [&name](const auto& s) { return s.second->declares(name); }))
        {
            throw std::invalid_argument("ForestConfig::skipBranches: no tree reads a branch " + name + " with this configuration");
        }
    }

    Log::section("ForestReader: branches read");
    for (const auto& [path, set] : sets)
        if (fForest->tree(path)) set->print(std::cout);
    Log::done("ForestReader: branches read");
}

//_________________
void ForestReader::report()
{
    const ForestConfig& c = fConfig;
    std::ostringstream report;
    report << std::boolalpha;

    report << "\n===========ForestReader::Reporting Reader Setup===============\n";
    report << "Input                        :\t " << c.inputFile << "\n";
    if (!c.xrootdPrefix.empty()) report << "xrootd Prefix                :\t " << c.xrootdPrefix << "\n";
    report << "Events To Read               :\t " << (c.maxEvents == -1 ? std::string("all") : std::to_string(c.maxEvents)) << "\n";
    report << "Colliding System             :\t " << c.systemName() << (c.system == ForestConfig::System::pPb ? (c.isPbGoing ? " (Pb-going)" : " (p-going)") : "")
           << "\n";
    report << "Colliding Energy (GeV)       :\t " << c.energyGeV << "\n";
    report << "Is Monte Carlo               :\t " << c.isMC << "\n";
    report << "Is AOD                       :\t " << c.isAOD() << "\n";
    report << "Is MiniAOD                   :\t " << c.isMiniAOD() << "\n";
    report << "Is Skim                      :\t " << c.isSkim << "\n";
    report << "Use HLT Triggers             :\t " << c.readHlt() << "\n";
    for (std::size_t i = 0; i < c.triggers.size(); ++i) report << "\tTrigger " << i + 1 << "           :\t " << c.triggers[i] << "\n";
    report << "Use Skimming Branch          :\t " << c.readSkim() << "\n";
    for (std::size_t i = 0; i < c.filters.size(); ++i) report << "\tFilter " << i + 1 << "             :\t " << c.filters[i] << "\n";
    report << "Use Jet Branch               :\t " << c.useJets << "\n";
    report << "Jet Collection Name          :\t " << c.jetCollection << "\n";
    report << "Matched Jets Only            :\t " << c.matchedJetsOnly << "\n";
    report << "Use Track Branch             :\t " << c.useTracks
           << (c.useTracks ? " (" + c.trackTree + "/trackTree" + (c.optionalTrackTree && !c.countVertices ? ", only if the input has it" : "") + ")" : std::string())
           << "\n";
    report << "Count Primary Vertices       :\t " << c.countVertices << "\n";
    report << "Use Gen Tracks               :\t " << c.useGenParticles << "\n";
    if (!c.jecFiles.empty() || c.jeuType != 0) report << "JEC/JEU Directory            :\t " << c.auxDir << "/" << c.systemName() << "_" << c.energyGeV << "/JEC\n";
    for (std::size_t i = 0; i < c.jecFiles.size(); ++i) report << "JEC File " << i + 1 << "                   :\t " << c.jecFiles[i] << "\n";
    if (!c.jecFiles.empty())
    {
        report << "JEC Jet Area                 :\t " << Form("jtarea branch (constant %g if the branch is missing)", c.defaultJetArea) << "\n";
        report << "JEC Rho                      :\t " << (c.useRhoTree ? std::string("ggHiNtuplizer/EventTree rho") : std::string(Form("constant %g GeV", c.defaultRho)))
               << "\n";
    }
    report << "Extra pPb JES Requested      :\t " << c.applyPPbJES << "\n";
    report << "JEU Variation                :\t " << (c.jeuType == 0 ? "none" : (c.jeuType > 0 ? "up" : "down"))
           << (c.jeuType != 0 ? " (" + c.jeuFile + ")" : std::string()) << "\n";
    report << "Apply Jet Pt Smearing        :\t " << c.jerSmearing << "\n";
    if (c.jerSmearing)
    {
        report << "Jet Pt Smearing Type         :\t " << c.jerType << "\n";
        report << "Jet Pt Smearing Base Seed    :\t " << (c.jerSeed == 0 ? std::string("random (chosen in init)") : std::to_string(c.jerSeed)) << "\n";
    }
    report << "Apply Jet ID                 :\t " << c.useJetID << "\n";
    if (c.useJetID) report << "Jet ID Type                  :\t " << c.jetIDType << "\n";
    if (c.hiBinShift != 0) report << "hiBin Shift                  :\t " << c.hiBinShift << "\n";

    std::cout << report.str() << std::endl;
}

//_________________
bool ForestReader::readEvent()
{
    if (fEventsProcessed >= fEvents2Read)
    {
        Log::error("ForestReader::readEvent", "no entries left");
        fReaderStatus = 2;  // End of input stream
    }

    const long long i = fEventsProcessed++;
    if (fReaderStatus == 2) return false;
    // false also for an entry that cannot be read, and for the rest of its file (ForestChain::getEntry)
    return fForest->getEntry(i);
}

//_________________
std::unique_ptr<Event> ForestReader::returnEvent()
{
    if (!readEvent()) return nullptr;

    // Each jet and track is built here and copied into the event if it passes its cut
    auto event = std::make_unique<Event>();
    event->setEventNumber(fEventsProcessed + 1);

    event->setRunId(fEvt.run);
    event->setEventId(fEvt.event);
    event->setLumi(fEvt.lumi);
    event->setVz(fEvt.vz);
    event->setHiHFPlus(fEvt.hiHFPlus);
    event->setHiHFMinus(fEvt.hiHFMinus);
    if (fConfig.isMC)
    {
        event->setPtHat(fEvt.ptHat);
        event->setPtHatWeight(fEvt.ptHatWeight);
    }
    const int hiBin = fCentrality->hiBin(fEvt);
    if (fConfig.system == ForestConfig::System::OO && fConfig.isMC)
    {
        event->setImpactPara(fEvt.impactParameter);
    }
    event->setHiHFPF(fEvt.hiHFPF);
    event->setHiBin(hiBin);
    event->setHiBinShifted(fCentrality->shifted(hiBin));
    // Fill HLT branch
    if (fConfig.readHlt())
    {
        std::vector<std::pair<std::string, int>> iTriggerPairs;
        iTriggerPairs.clear();
        for (size_t i = 0; i < fConfig.triggers.size(); i++)
        {
            iTriggerPairs.push_back(std::make_pair(fHlt.names[i], fHlt.values[i]));
        }
        event->setTriggerNameAndValue(std::move(iTriggerPairs));
    }

    // Fill skimming branch
    if (fConfig.readSkim())
    {
        std::vector<std::pair<std::string, int>> iFilterPairs;
        iFilterPairs.clear();
        for (size_t i = 0; i < fConfig.filters.size(); i++)
        {
            iFilterPairs.push_back(std::make_pair(fSkim.names[i], fSkim.values[i]));
        }
        event->setSkimFilterNameAndValue(std::move(iFilterPairs));
    }
    // Create particle flow jet instances
    if (fConfig.useJets)
    {
        // Loop over generated jets
        if (fConfig.isMC && !event->isGenJetCollectionFilled())
        {
            // std::cout << "Gen Jets for New Event " << std::endl;
            event->genJetCollection()->reserve(fJets.nGen);
            for (int iGenJet{0}; iGenJet < fJets.nGen; iGenJet++)
            {
                GenJet jet;

                jet.setPt(fJets.genPt[iGenJet]);
                jet.setEta(fJets.genEta[iGenJet]);
                jet.setPhi(fJets.genPhi[iGenJet]);
                jet.setWTAEta(fJets.genWTAEta[iGenJet]);
                jet.setWTAPhi(fJets.genWTAPhi[iGenJet]);

                if (fJetCut && !fJetCut->pass(jet)) continue;
                event->genJetCollection()->push_back(jet);

            }  // for (int iGenJet{0}; iGenJet<fNPFGenJets; iGenJet++)

            // Projection from filling the collection several times
            event->setGenJetCollectionIsFilled();
        }  // if ( fConfig.isMC )

        // Loop over reconstructed jets

        event->recoJetCollection()->reserve(fJets.nRef);
        for (int iJet{0}; iJet < fJets.nRef; iJet++)
        {
            // MC: reconstructed jets without a matched gen jet (refpt < 0) are dropped on request
            if (fConfig.isMC && fConfig.matchedJetsOnly && fJets.refPt[iJet] < 0) continue;
            RecoJet jet;

            // Reco
            if (fJetId) jet.setJetID(fJetId->pass(fJets, iJet));
            // std::cout << "New Reco Jet" << std::endl;
            // std::cout << " Raw Pt : " << fJets.rawPt[iJet] << std::endl;
            jet.setPt(fJets.rawPt[iJet]);
            jet.setEta(fJets.eta[iJet]);
            jet.setPhi(fJets.phi[iJet]);
            jet.setWTAEta(fJets.wtaEta[iJet]);
            jet.setWTAPhi(fJets.wtaPhi[iJet]);
            // JEC (and the extra pPb JES), JER smearing (MC), JEC uncertainty (data): JetCalibration
            const JetCalibration::Jet calibJet{fJets.rawPt[iJet], fJets.eta[iJet], fJets.phi[iJet], fJets.hasArea() ? fJets.area[iJet] : fConfig.defaultJetArea,
                                               fJets.refPt[iJet]};
            const double pTcorr = fCalibration->correctedPt(calibJet, fConfig.useRhoTree ? fRho.rho : fConfig.defaultRho);
            jet.setPtJECCorr(pTcorr);

            if (fConfig.isMC)
            {
                jet.setRefJetPt(fJets.refPt[iJet]);
                // std::cout << " New Ref Jet" << std::endl;
                // std::cout << "Ref Pt : " << fJets.refPt[iJet] << " Corrected Pt : " << pTcorr << std::endl;
                for (int iGenJet{0}; iGenJet < fJets.nGen; iGenJet++)
                {
                    if (fabs(fJets.refPt[iJet] - fJets.genPt[iGenJet]) < 1e-6)
                    {
                        // std::cout << "Gen Pt : " << fJets.genPt[iGenJet] << std::endl;
                        // std::cout << "Gen Eta : " << fJets.genEta[iGenJet] << " Gen Phi : " << fJets.genPhi[iGenJet] << std::endl;
                        jet.setRefJetEta(fJets.genEta[iGenJet]);
                        jet.setRefJetPhi(fJets.genPhi[iGenJet]);
                    }
                }

                jet.setJetPartonFlavor(fJets.refPartonFlavor[iJet]);
                jet.setJetPartonFlavorForB(fJets.refPartonFlavorForB[iJet]);
            }
            else
            {
                jet.setRefJetPt(-1);
                jet.setRefJetEta(-99);
                jet.setRefJetPhi(-99);
                jet.setJetPartonFlavor(-99);
                jet.setJetPartonFlavorForB(-99);
            }

            // Check front-loaded cut
            if (fJetCut && !fJetCut->pass(jet)) continue;
            event->recoJetCollection()->push_back(jet);
        }
    }

    if (fConfig.useGenParticles && fConfig.isMC)
    {
        int iGenMult = 0;
        event->genTrackCollection()->reserve(fGenParts.pt.size());
        for (int iGenTrack{0}; iGenTrack < static_cast<int>(fGenParts.pt.size()); iGenTrack++)
        {
            GenTrack track;
            track.setTrackPt(fGenParts.pt.at(iGenTrack));
            track.setTrackEta(fGenParts.eta.at(iGenTrack));
            track.setTrackPhi(fGenParts.phi.at(iGenTrack));
            track.setTrackChg(fGenParts.charge.at(iGenTrack));
            track.setTrackPDGID(fGenParts.pdg.at(iGenTrack));
            track.setTrackSube(fGenParts.sube.at(iGenTrack));

            if (fTrackCut && !fTrackCut->pass(track)) continue;
            iGenMult++;
            event->genTrackCollection()->push_back(track);
        }
        event->setGenMultiplicity(iGenMult);
    }

    if (fConfig.useTracks)
    {
        int iRecoMult = 0;
        event->trackCollection()->reserve(fTracks.size());
        for (int iTrack{0}; iTrack < fTracks.size(); iTrack++)
        {
            const Track track = fTracks.makeTrack(iTrack);
            if (fTrackCut && !fTrackCut->pass(track)) continue;
            iRecoMult++;
            event->trackCollection()->push_back(track);
        }
        event->setMultiplicity(iRecoMult);
    }

    // Number of reconstructed primary vertices without the fake (beam-spot) one; the size of isFakeVtx is nVtx
    if (fConfig.countVertices)
    {
        event->setNVertices(fTracks.nGoodVertices());
    }

    if ((fConfig.system == ForestConfig::System::OO) && fConfig.isSkim)
    {
        event->setMultiplicity(fEvt.nTrkOff);
        event->setCorrectedNtrkoff(fEvt.genNTrkOff);
        event->setSubEventMultiplicity(fEvt.subEventMultiplicity);
        event->setPYTHIAMultiplicity(fEvt.pythiaMultiplicity);
        event->setGenMultiplicity(fEvt.genMultiplicity);
    }
    if (!fEventCut->pass(*event)) return nullptr;
    return event;
}
