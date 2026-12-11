/**
 * @file PbPbDijetAna.cxx
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief Dijet Analysis for the PbPb dataset
 * @version 0.1
 * @date 2024-10-14
 *
 * @copyright Copyright (c) 2024
 *
 */

#include "../interface/BaseAnalysis.h"
#include "../interface/DiJetAnalysis.h"
#include "../interface/Event.h"
#include "../interface/EventCut.h"
#include "../interface/ForestReader.h"
#include "../interface/HistoManagerDiJet.h"
#include "../interface/JetCut.h"
#include "../interface/Manager.h"
#include "../interface/TrackCut.h"

// C++ headers
#include <memory>
#include <utility>
int main(int argc, char* argv[])
{
    bool isMC{true};
    TString inFileName;
    TString oFileName;
    std::vector<std::string> JECFiles;
    TString path2JEC = "..";
    int collEnergyGeV{5020};
    TString collSystem{"PbPb"};
    TString jetBranchName{"akCs4PFJetAnalyzer"};
    std::vector<double> multiplicityBins = {-10., 0., 10., 20., 60., 100., 160., 180., 200.};
    std::vector<double> hiHFBins = {0., 10., 20., 30., 40., 50., 70., 90., 120., 150., 1000.};
    std::vector<double> ptBins = {50.0, 55., 60., 65., 70., 80., 90., 200.};
    std::vector<double> xjBins = {0.0,  0.025, 0.05, 0.075, 0.1,  0.125, 0.15, 0.175, 0.2,  0.225, 0.25, 0.275, 0.3,  0.325,
                                  0.35, 0.375, 0.4,  0.425, 0.45, 0.475, 0.5,  0.525, 0.55, 0.575, 0.6,  0.625, 0.65, 0.675,
                                  0.7,  0.725, 0.75, 0.775, 0.8,  0.825, 0.85, 0.875, 0.9,  0.925, 0.95, 0.975, 1.0};
    std::vector<std::string> filters{"collisionEventSelectionAOD", "phfCoincFilter2Th4", "pclusterCompatibilityFilter", "pprimaryVertexFilter",
                                     "HBHENoiseFilterResultRun2Loose"};
    std::vector<std::string> triggers{"HLT_HIPuAK4CaloJet80Eta5p1_v1"};
    std::string path2MultWeight = "../aux_files/PbPb_5020/Multiplicity_Weight/mult_weight_1p0.root";
    std::string path2DijetWeight = "../aux_files/pp_5020/Dijet_Weight/PYTHIA_DiJetWeight_Table.root";
    HistoConfig writeConfig = {false, true, true, true, false, true, false, true};
    std::vector<std::string> trkEfftable = {"../PbPb_TrackingEfficiencies/"};

    if (argc <= 1)
    {
        std::cerr << "Too few arguments passed. Terminating !" << std::endl;
        std::cerr << "Usage: " << "./PbPbDijetAna inputFileList outputFileName isMC" << std::endl;
        return -1;
    }

    inFileName = argv[1];
    oFileName = argv[2];
    isMC = atoi(argv[3]);

    JECFiles.push_back("Autumn18_HI_V8_MC_L2Relative_AK4PF.txt");

    if (!isMC)
    {
        JECFiles.push_back("Autumn18_HI_V8_DATA_L2L3Residual_AK4PF.txt");
    }

    // Initialize analysis manager
    auto manager = std::make_unique<Manager>();

    // Initialize event cuts
    auto eventCut = std::make_unique<EventCut>();
    eventCut->setVz(-15., 15.);
    eventCut->setMultiplicity(0, 10000);
    if (isMC)
    {
        eventCut->setPtHat(30., 1000.);
    }
    eventCut->setHiBin(0, 200);
    // eventCut->setVerbose();
    auto jetCut = std::make_unique<JetCut>();
    jetCut->setPt(0., 1000.);
    jetCut->setEta(-5., 5.);

    // Initialize track cuts
    auto trackCut = std::make_unique<TrackCut>();
    trackCut->setPt(0.5, 1000.);
    trackCut->setEta(-2.4, 2.4);
    trackCut->setPtErr(0.1);
    trackCut->setDXY(3.0);
    trackCut->setDZ(3.0);
    trackCut->setHighPurity();
    trackCut->setCharge();
    trackCut->setNHits();
    trackCut->setChi2();
    trackCut->setCaloMatching();
    trackCut->setMVAAlgo();
    // trackCut->setVerbose();

    ForestConfig config;
    config.inputFile = inFileName.Data();
    config.fileType = ForestConfig::FileType::AOD;
    config.system = ForestConfig::System::PbPb;
    config.energyGeV = collEnergyGeV;
    config.isMC = isMC;
    if (isMC)
    {
        config.useGenParticles = true;
        config.hiBinShift = -10;
    }
    config.filters = filters;
    config.useJets = true;
    config.jetCollection = jetBranchName.Data();
    config.jecFiles = JECFiles;
    config.useJetID = true;
    config.jetIDType = 1;

    auto ownedReader = std::make_unique<ForestReader>(config);
    ForestReader* reader = ownedReader.get();  // the manager owns the reader; the analysis and histograms use it
    reader->setEventCut(std::move(eventCut));
    reader->setJetCut(std::move(jetCut));
    reader->setTrackCut(std::move(trackCut));
    manager->setEventReader(std::move(ownedReader));

    auto hm = std::make_unique<HistoManagerDiJet>();
    hm->setIsMC(isMC);
    hm->setMultiplicityBins(multiplicityBins);
    hm->setForestReader(reader);
    hm->setConfig(writeConfig);

    auto ownedAnalysis = std::make_unique<DiJetAnalysis>();
    DiJetAnalysis* analysis = ownedAnalysis.get();  // the manager owns the analysis
    analysis->setReader(reader);
    analysis->addHistoManager(hm.get());
    analysis->setIsMC(isMC);
    analysis->setLeadJetEtaRange(-1.6, 1.6);
    analysis->setSubLeadJetEtaRange(-1.6, 1.6);
    analysis->setMultiplicityRange(0., 10000.);
    analysis->setMultiplicityType(4);
    analysis->setDeltaPhi(2. * TMath::Pi() / 3);
    analysis->setLeadJetPt(100.);
    analysis->setSubLeadJetPt(50.);
    analysis->setTrackingTable(trkEfftable);
    analysis->setMinTrkPt(1.0);
    analysis->setTrkEtaRange(-2.4, 2.4);
    analysis->doInJetMultiplicity();
    analysis->setInclusiveCorrectedJetPtMin(50.);
    analysis->setInclusiveJetEtaRange(-1.6, 1.6);

    manager->addAnalysis(std::move(ownedAnalysis));
    manager->init();
    hm->init();
    analysis->setNEventsInSample(reader->nEventsTotal());
    manager->performAnalysis();
    manager->finish();

    auto oFile = std::make_unique<TFile>(oFileName, "RECREATE");
    hm->projectHistograms();
    hm->writeOutput();
    oFile->Close();

    return 0;
}