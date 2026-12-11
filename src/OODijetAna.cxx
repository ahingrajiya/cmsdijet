/**
 * @file pPbDijetAna.cxx
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief Dijet Analysis for pPb MC and Data
 * @version 0.1
 * @date 2024-09-12
 *
 * @copyright Copyright (c) 2024
 *
 */

// Jet Analysis Headers
#include "../interface/DiJetAnalysis.h"
#include "../interface/EventCut.h"
#include "../interface/ForestReader.h"
#include "../interface/HistoManagerDiJet.h"
#include "../interface/JetCut.h"
#include "../interface/Manager.h"
#include "../interface/TrackCut.h"

// C++ headers
#include <memory>
#include <utility>

// ROOT headers
#include "TFile.h"
#include "TMath.h"

using namespace std;

void usage()
{
    std::cerr << "./programName inputFileList oFileName isMC isEmbedded \n";
}
int main(int argc, char* argv[])
{
    bool isMC{true};
    TString inFileName;
    int collEnergyGeV{5360};
    TString collSystem{"OO"};
    TString jetBranchNameEmbedded{"akCs4PFJetAnalyzer"};
    TString jetBranchNameUnembedded{"ak4PFJetAnalyzer"};
    TString oFileName{};
    std::vector<std::string> JECFiles;
    TString JEUFileName{};
    bool isEmbedded{true};
    bool unfold = true;
    std::vector<double> multiplicityBins = {0.0, 10., 20., 30., 40., 50., 60., 70., 80., 90., 100., 110., 120., 130., 140., 150., 160., 170., 180., 190., 200.};
    std::vector<double> hiHFBins = {0., 10., 20., 30., 40., 50., 70., 90., 120., 150., 180., 210., 250., 300., 350., 400., 450., 500., 550., 1000.};
    std::vector<double> ptBins = {0.0, 20.0, 30.0, 40.0, 50.0, 60., 70., 80., 90., 100., 120., 140., 160., 200.};
    // std::vector<double> ptBins = {0.0, 20.0, 30.0, 40.0, 50.0, 70., 100., 200.};
    std::vector<double> xjBins = {0.0,  0.025, 0.05, 0.075, 0.1,  0.125, 0.15, 0.175, 0.2,  0.225, 0.25, 0.275, 0.3,  0.325,
                                  0.35, 0.375, 0.4,  0.425, 0.45, 0.475, 0.5,  0.525, 0.55, 0.575, 0.6,  0.625, 0.65, 0.675,
                                  0.7,  0.725, 0.75, 0.775, 0.8,  0.825, 0.85, 0.875, 0.9,  0.925, 0.95, 0.975, 1.0};
    std::vector<std::string> filters{"pprimaryVertexFilter", "pphfCoincFilter2Th4"};  // pphfCoincFilterPF2Th4 pphfCoincFilter2Th4
    std::vector<std::string> filtersmc{"pprimaryVertexFilter"};
    std::vector<std::string> triggers{"HLT_MinimumBiasHF_OR_BptxAND_v1"};
    std::string UEType{"HIJING"};
    std::string path2DijetWeight = "../aux_files/pp_5360/Dijet_Weight/DiJetWeight.root";
    HistoConfig writeConfig = {true, false, false, false, false, false, false, false};
    std::vector<std::string> trkEffTable = {
        "../aux_files/OO_5360/trk_eff_table/Eff_OO_2025_Hijing_MB_Centrality_fromHihfpf_NoPU_3D_Nominal_Official.root",
        "../aux_files/OO_5360/trk_eff_table/Eff_OO_2025_PythiaHijing_QCD_pThat15_Centrality_fromHihfpf_NoPU_3D_Nominal_Official.root"};

    // Command line arguments
    /*
    inputFileList               - input file list with forest file paths
    outputFileName.root         - Output file name
    isMC                        - if it is Monte Carlo or Data
    isPbGoing                   - If it is PbGoing side or pGoing Side
    ptHatLow                    - Low PtHat cut (For MC Only)
    ptHatHigh                   - High PtHat cut (For MC Only)
    */

    if (argc <= 4)
    {
        std::cerr << "Too few arguments passed. Terminating !" << std::endl;
        usage();
        return -1;
    }
    else
    {
        inFileName = argv[1];
        oFileName = argv[2];
        isMC = atoi(argv[3]);
        isEmbedded = atoi(argv[4]);
    }

    JECFiles.push_back("Prompt25HIOO_V1_MC_L2Relative_AK4PF.txt");

    // Initialize package manager
    auto manager = std::make_unique<Manager>();

    // Initialize event cuts
    auto eventCut = std::make_unique<EventCut>();
    eventCut->setVz(-15., 15.);
    // eventCut->setVerbose();

    // Initialize jet cuts
    auto jetCut = std::make_unique<JetCut>();
    jetCut->setEta(-5.0, 5.0);
    jetCut->setPt(0., 5360.);
    // jetCut->setVerbose();

    // Initiazlize Track Cuts

    auto trackCut = std::make_unique<TrackCut>();
    trackCut->setPt(0.4, 1000.);
    trackCut->setEta(-2.4, 2.4);
    trackCut->setPtErr(0.1);
    trackCut->setDXY(3.0);
    trackCut->setDZ(3.0);
    trackCut->setHighPurity();
    trackCut->setCharge();
    // trackCut->setVerbose();

    // Initialize Forest Reader

    ForestConfig config;
    config.inputFile = inFileName.Data();
    config.fileType = ForestConfig::FileType::MiniAOD;
    config.system = ForestConfig::System::OO;
    config.energyGeV = collEnergyGeV;
    config.isMC = isMC;
    config.useTracks = true;
    config.trackTree = "PbPbTracks";
    if (isMC && isEmbedded)
    {
        config.matchedJetsOnly = true;
        config.useGenParticles = true;
        config.xrootdPrefix = ForestConfig::kVanderbiltXrootd;
    }
    if (!isMC) config.triggers = triggers;
    config.useJets = true;
    config.jetCollection = jetBranchNameEmbedded.Data();
    config.jecFiles = JECFiles;
    config.useJetID = true;
    config.jetIDType = 2;

    auto ownedReader = std::make_unique<ForestReader>(config);
    ForestReader* reader = ownedReader.get();  // the manager owns the reader; the analysis and histograms use it
    reader->setEventCut(std::move(eventCut));
    reader->setJetCut(std::move(jetCut));
    reader->setTrackCut(std::move(trackCut));

    manager->setEventReader(std::move(ownedReader));

    // Dijet Analysis
    auto ownedAnalysis = std::make_unique<DiJetAnalysis>();
    DiJetAnalysis* analysis = ownedAnalysis.get();  // the manager owns the analysis
    analysis->setIsMC(isMC);

    analysis->setReader(reader);
    // analysis->setMultiplicityRange(10, 500);
    analysis->setMultiplicityType(4);
    analysis->setMinTrkPt(0.40);
    analysis->setDeltaPhi(7 * M_PI / 8);
    analysis->setLeadJetPt(50.);
    analysis->setSubLeadJetPt(20.);
    analysis->setLeadJetEtaRange(-2.1, 2.1);
    analysis->setSubLeadJetEtaRange(-2.1, 2.1);
    analysis->setUEType(UEType);
    analysis->setInclusiveCorrectedJetPtMin(20.);
    analysis->setInclusiveJetEtaRange(-2.1, 2.1);
    analysis->useAveragePt(false);
    analysis->setUnfolding(unfold, ptBins, xjBins);
    analysis->setTrackingTable(trkEffTable);

    if (isMC)
    {
        // analysis->setUseCentralityWeight();
        // analysis->setUsePtHatReweight();
        // analysis->setUseDijetWeight();
        // analysis->setDijetWeightType(DijetWeightType::Gen);
        // analysis->setDijetWeightTable(path2DijetWeight);
    }

    // Initialize Histomanager
    auto hm = std::make_unique<HistoManagerDiJet>();
    hm->setMultiplicityBins(multiplicityBins);
    hm->setHiHFEnergyBins(hiHFBins);
    hm->setPtBins(ptBins);
    hm->setXjBins(xjBins);
    hm->setForestReader(reader);
    hm->setIsMC(isMC);
    hm->setConfig(writeConfig);

    analysis->addHistoManager(hm.get());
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
