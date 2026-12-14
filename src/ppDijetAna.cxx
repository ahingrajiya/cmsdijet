/**
 * @file ppDijetAnalysis.cxx
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief Dijet Analyzer for ppRef Data and PYTHIA MC
 * @version 0.1
 * @date 2025-02-27
 *
 * @copyright Copyright (c) 2025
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
    int collEnergyGeV{5020};
    TString collSystem{"pp"};
    int collYear{2018};
    TString jetBranchName{"ak4PFJetAnalyzer"};
    std::vector<double> multiplicityBins = {0.0, 10.0, 60., 120., 185., 250., 400.};
    std::vector<double> hiHFBins = {0., 10., 20., 30., 40., 50., 70., 90., 120., 150., 1000.};
    std::vector<double> ptBins = {0.0, 20.0, 30.0, 40.0, 50.0, 60., 70., 80., 90., 100., 120., 140., 160., 200.};
    // std::vector<double> ptBins = {0.0, 20.0, 30.0, 40.0, 50.0, 70., 100., 200.};
    std::vector<double> xjBins = {0.0,  0.025, 0.05, 0.075, 0.1,  0.125, 0.15, 0.175, 0.2,  0.225, 0.25, 0.275, 0.3,  0.325,
                                  0.35, 0.375, 0.4,  0.425, 0.45, 0.475, 0.5,  0.525, 0.55, 0.575, 0.6,  0.625, 0.65, 0.675,
                                  0.7,  0.725, 0.75, 0.775, 0.8,  0.825, 0.85, 0.875, 0.9,  0.925, 0.95, 0.975, 1.0};
    std::vector<std::string> filters{"pBeamScrapingFilter", "pPAprimaryVertexFilter", "HBHENoiseFilterResultRun2Loose"};
    // std::string path2DijetWeight = "../aux_files/pp_5020/Dijet_Weight/PYTHIA_DiJetWeight_Table.root";
    std::string path2DijetWeight = "../aux_files/pp_5360/Dijet_Weight/DiJetWeight.root";
    HistoConfig writeConfig = {true, true, true, true, false, true, false, true};

    if (argc < 5)
    {
        std::cerr << "Too few arguments passed. Terminating !" << std::endl;
        std::cerr << "Usage: " << "./ppDijetAna inputFileList outputFileName isMC collEnergyGeV [maxVertices]" << std::endl;
        return -1;
    }

    inFileName = argv[1];
    oFileName = argv[2];
    isMC = atoi(argv[3]);
    collEnergyGeV = atoi(argv[4]);
    // Optional pileup rejection: keep only events with 1 to maxVertices reconstructed non-fake primary vertices
    // (1 = exactly one vertex). 0 or absent: no cut
    const int maxVertices = (argc > 5) ? atoi(argv[5]) : 0;

    if (collEnergyGeV == 5360)
    {
        collYear = 2024;
    }
    else
    {
        collYear = 2018;
    }

    if (collYear == 2024)
    {
        JECFiles.push_back("Prompt24HIpp_V1_MC_L1FastJet_AK4PF.txt");
        JECFiles.push_back("Prompt24HIpp_V1_MC_L2Relative_AK4PF.txt");
        if (!isMC) JECFiles.push_back("Prompt24HIpp_V1_DATA_L2Residual_AK4PF.txt");
    }
    if (collYear == 2018)
    {
        JECFiles.push_back("Spring18_ppRef5TeV_V6_MC_L2Relative_AK4PF.txt");
        if (!isMC) JECFiles.push_back("Spring18_ppRef5TeV_V6_DATA_L2L3Residual_AK4PF.txt");
    }

    // Initialize package manager
    auto manager = std::make_unique<Manager>();

    // Initialize event cuts
    auto eventCut = std::make_unique<EventCut>();
    eventCut->setVz(-15., 15.);
    eventCut->setMultiplicity(0, 10000);
    if (maxVertices > 0) eventCut->setNVertices(1, maxVertices);
    // if (isMC)
    // {
    //     eventCut->setPtHat(50., 10000.);
    // }
    // eventCut->setVerbose();

    // Initialize jet cuts
    auto jetCut = std::make_unique<JetCut>();
    jetCut->setEta(-5.0, 5.0);
    jetCut->setPt(0., 5360.);
    // jetCut->setVerbose();

    // Initialize track cuts
    auto trackCut = std::make_unique<TrackCut>();
    trackCut->setPt(0.5, 1000.);
    trackCut->setEta(-2.4, 2.4);
    trackCut->setPtErr(0.1);
    trackCut->setDXY(3.0);
    trackCut->setDZ(3.0);
    trackCut->setHighPurity();

    ForestConfig config;
    config.inputFile = inFileName.Data();
    config.fileType = ForestConfig::FileType::MiniAOD;
    config.system = ForestConfig::System::pp;
    config.energyGeV = collEnergyGeV;
    config.isMC = isMC;
    config.useJets = true;
    config.jetCollection = jetBranchName.Data();
    config.useJetID = true;
    config.jetIDType = 2;
    config.jecFiles = JECFiles;
    if (collYear == 2024)
    {
        // L1FastJet needs rho. ppRef data forests store it in ggHiNtuplizer/EventTree; the PYTHIA forest does not,
        // so MC uses a fixed value. This L1 depends on rho only through (rho + 50), so the fixed value matters little.
        config.useRhoTree = !isMC;
        config.defaultRho = 1.5;  // mean rho of the 2024 ppRef data forest
    }
    if (collEnergyGeV == 8160 || collEnergyGeV == 5360) config.xrootdPrefix = ForestConfig::kVanderbiltXrootd;
    if (collEnergyGeV == 5360)
    {
        config.useTracks = true;
        config.trackTree = "ppTracks";
        config.optionalTrackTree = true;  // a PYTHIA production without the track tree runs without tracks (warning)
    }
    config.countVertices = (maxVertices > 0);  // needs the track tree (5360 only)
    if (isMC && collEnergyGeV == 5020) config.filters = filters;

    auto ownedReader = std::make_unique<ForestReader>(config);
    ForestReader* reader = ownedReader.get();  // the manager owns the reader; the analysis and histograms use it
    reader->setEventCut(std::move(eventCut));
    reader->setJetCut(std::move(jetCut));
    reader->setTrackCut(std::move(trackCut));

    manager->setEventReader(std::move(ownedReader));

    auto hm = std::make_unique<HistoManagerDiJet>();
    hm->setIsMC(isMC);
    hm->setMultiplicityBins(multiplicityBins);
    hm->setHiHFEnergyBins(hiHFBins);
    hm->setPtBins(ptBins);
    hm->setXjBins(xjBins);
    hm->setForestReader(reader);
    hm->setConfig(writeConfig);

    // Initialize analysis
    auto ownedAnalysis = std::make_unique<DiJetAnalysis>();
    DiJetAnalysis* analysis = ownedAnalysis.get();  // the manager owns the analysis
    analysis->addHistoManager(hm.get());
    analysis->setReader(reader);
    analysis->setIsMC(isMC);
    analysis->setLeadJetEtaRange(-2.1, 2.1);
    analysis->setSubLeadJetEtaRange(-2.1, 2.1);
    analysis->setMultiplicityRange(0., 10000.);
    analysis->setMultiplicityType(0);
    analysis->setLeadJetPt(50.);
    analysis->setSubLeadJetPt(20.);
    analysis->setDeltaPhi(7 * M_PI / 8);
    analysis->setInclusiveCorrectedJetPtMin(20.);
    analysis->setInclusiveJetEtaRange(-2.1, 2.1);
    analysis->setMinTrkPt(0.5);
    analysis->setTrkEtaRange(-2.4, 2.4);
    analysis->doInJetMultiplicity();
    analysis->setUnfolding(true, ptBins, xjBins);

    // analysis->setUseJetPtWeight();

    // if (isMC)
    // {
    //     analysis->setUseDijetWeight();
    //     analysis->setDijetWeightType(DijetWeightType::Gen);
    //     analysis->setDijetWeightTable(path2DijetWeight);
    // }

    manager->addAnalysis(std::move(ownedAnalysis));
    manager->init();
    hm->init();

    analysis->setNEventsInSample(reader->nEventsTotal());
    manager->performAnalysis();
    manager->finish();

    auto outFile = std::make_unique<TFile>(oFileName, "RECREATE");
    hm->projectHistograms();
    hm->writeOutput();
    outFile->Close();
    return 0;
}