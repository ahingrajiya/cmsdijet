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
#include "TNamed.h"

using namespace std;

void usage()
{
    std::cerr << "./programName inputFileList oFileName isMC isEmbedded isPbGoing ptHatLow ptHatHi [jerSeed]\n";
    std::cerr << "jerSeed: base seed of the JER smearing of embedded MC, default 1729; 0 = random (printed and stored as JERSeed in the output)\n";
}
int main(int argc, char* argv[])
{
    bool isMC{true};
    bool isPbGoing{};
    TString inFileName;
    int collEnergyGeV{8160};
    TString collSystem{"pPb"};
    double etaBoost{0.4654094531};
    TString jetBranchNameEmbedded{"ak4PFJetAnalyzer"};
    TString jetBranchNameUnembedded{"ak4PFJetAnalyzer"};
    TString oFileName{};
    std::vector<std::string> JECFiles;

    TString JEUFileName{};
    double ptHatCut[2]{15., 30.};
    bool isEmbedded{true};
    std::vector<double> multiplicityBins = {0.0, 10.0, 60., 120., 185., 250., 400.};
    std::vector<double> hiHFBins = {0., 20., 60., 1000.};
    // std::vector<double> ptBins = {0.0, 20.0, 30.0, 40.0, 50.0, 60., 70., 80., 90., 100., 120., 140., 160., 200.};
    std::vector<double> ptBins = {0.0, 20.0, 30.0, 40.0, 50.0, 70., 100., 200.};
    std::vector<double> xjBins = {0.0,  0.025, 0.05, 0.075, 0.1,  0.125, 0.15, 0.175, 0.2,  0.225, 0.25, 0.275, 0.3,  0.325,
                                  0.35, 0.375, 0.4,  0.425, 0.45, 0.475, 0.5,  0.525, 0.55, 0.575, 0.6,  0.625, 0.65, 0.675,
                                  0.7,  0.725, 0.75, 0.775, 0.8,  0.825, 0.85, 0.875, 0.9,  0.925, 0.95, 0.975, 1.0};
    std::string path2DijetWeight = "../aux_files/pPb_8160/Dijet_Weight/DJWEPOS.root";
    std::vector<std::string> filters{"pBeamScrapingFilter", "pPAprimaryVertexFilter", "HBHENoiseFilterResultRun2Loose", "phfCoincFilter", "pVertexFilterCutdz1p0"};
    std::vector<std::string> triggers{"HLT_PAAK4PFJet80_Eta5p1_v3"};
    std::string UEType{"EPOS"};
    int smearType{-1};            // 0 - Nominal Smearing, 1 - JER Smearing Up, -1 - JER Smearing Down
    bool useJERSmearing{true};    // Use JER Smearing for MC
    std::uint64_t jerSeed{1729};  // JER smearing base seed (0 = random), optional 8th argument
    bool useJEU{false};           // 0 - No JEC Uncertainty, 1 - JEC Uncertainty Up, -1 - JEC Uncertainty Down
    int JEUType{-1};              // 0 - No JEU, 1 - JEU Up, -1 - JEU Down
    HistoConfig writeConfig = {false, true, true, true, false, true, false, true};
    std::vector<std::string> trkEffTable = {"../aux_files/pPb_8160/trk_eff_table/pPb_EPOS_2D_efftables.root"};

    // Command line arguments
    /*
    inputFileList               - input file list with forest file paths
    outputFileName.root         - Output file name
    isMC                        - if it is Monte Carlo or Data
    isPbGoing                   - If it is PbGoing side or pGoing Side
    ptHatLow                    - Low PtHat cut (For MC Only)
    ptHatHigh                   - High PtHat cut (For MC Only)
    */

    if (argc < 8)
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
        isPbGoing = atoi(argv[5]);
        ptHatCut[0] = atoi(argv[6]);
        ptHatCut[1] = atoi(argv[7]);
        if (argc > 8) jerSeed = std::stoull(argv[8]);
    }

    if (isMC)
    {
        if (isPbGoing)
        {
            if (isEmbedded)
            {
                JECFiles.push_back("Autumn16_HI_pPb_Pbgoing_Embedded_MC_L2Relative_AK4PF.txt");
            }
            else
            {
                JECFiles.push_back("Autumn16_HI_pPb_Pbgoing_Unembedded_MC_L2Relative_AK4PF.txt");
            }
        }
        else
        {
            if (isEmbedded)
            {
                JECFiles.push_back("Autumn16_HI_pPb_pgoing_Embedded_MC_L2Relative_AK4PF.txt");
            }
            else
            {
                JECFiles.push_back("Autumn16_HI_pPb_pgoing_Unembedded_MC_L2Relative_AK4PF.txt");
            }
        }
    }
    else
    {
        if (isPbGoing)
        {
            JECFiles.push_back("Autumn16_HI_pPb_pgoing_Embedded_MC_L2Relative_AK4PF.txt");
        }
        else
        {
            JECFiles.push_back("Autumn16_HI_pPb_Pbgoing_Embedded_MC_L2Relative_AK4PF.txt");
        }
        JECFiles.push_back("Summer16_23Sep2016HV4_DATA_L2L3Residual_AK4PF.txt");
        JEUFileName = "Summer16_23Sep2016HV4_DATA_Uncertainty_AK4PF.txt";
    }

    // Initialize package manager
    auto manager = std::make_unique<Manager>();

    // Initialize event cuts
    auto eventCut = std::make_unique<EventCut>();
    eventCut->setVz(-15., 15.);
    if (isMC)
    {
        eventCut->setPtHat(ptHatCut[0], ptHatCut[1]);
    }
    if (!isMC)
    {
        eventCut->setMultiplicity(10, 600);
    }
    // eventCut->setVerbose();

    // Initialize jet cuts
    auto jetCut = std::make_unique<JetCut>();
    jetCut->setEta(-5.0, 5.0);
    jetCut->setPt(0., 8160.);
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
    config.fileType = ForestConfig::FileType::AOD;
    config.system = ForestConfig::System::pPb;
    config.isPbGoing = isPbGoing;
    config.energyGeV = collEnergyGeV;
    config.isMC = isMC;
    config.filters = filters;
    config.useTracks = true;
    config.trackTree = "ppTrack";
    config.useJets = true;
    config.jecFiles = JECFiles;
    config.useJetID = true;
    config.jetIDType = 2;
    if (isMC)
    {
        config.useGenParticles = true;
        if (isEmbedded)
        {
            config.jetCollection = jetBranchNameEmbedded.Data();
            config.matchedJetsOnly = true;
            config.applyPPbJES = true;
            config.jerSmearing = useJERSmearing;
            config.jerType = smearType;
            config.jerSeed = jerSeed;
        }
        else
        {
            config.jetCollection = jetBranchNameUnembedded.Data();
        }
    }
    else
    {
        config.jetCollection = jetBranchNameEmbedded.Data();
        config.applyPPbJES = true;
        config.jeuType = useJEU ? JEUType : 0;
        config.jeuFile = JEUFileName.Data();
    }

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
    if (isPbGoing)
    {
        analysis->setIsPbGoing();
    }
    else if (!isPbGoing)
    {
        analysis->setIspGoing();
    }
    if (isMC)
    {
        analysis->setUnfolding(true, ptBins, xjBins);
        if (!isEmbedded)
        {
            analysis->setMultiplicityRange(0, 400);
        }
        if (isEmbedded)
        {
            analysis->setMultiplicityRange(10, 400);
            analysis->setUseMultiplicityWeigth();
        }
    }
    analysis->setMultiplicityType(5);
    analysis->setMinTrkPt(0.40);
    analysis->setDeltaPhi(7. * M_PI / 8);
    analysis->setUseCMFrame();
    analysis->setEtaBoost(etaBoost);
    analysis->setLeadJetPt(50.);
    analysis->setSubLeadJetPt(30.);
    analysis->setLeadJetEtaRange(-2.1, 2.1);
    analysis->setSubLeadJetEtaRange(-2.1, 2.1);
    analysis->setInclusiveJetEtaRange(-2.1, 2.1);
    analysis->setInclusiveCorrectedJetPtMin(50.0);
    analysis->setUEType(UEType);
    analysis->setTrackingTable(trkEffTable);
    analysis->setReader(reader);
    analysis->setUnfolding(true, ptBins, xjBins);

    // Initialize Histomanager
    auto hm = std::make_unique<HistoManagerDiJet>();
    // hm->setMultiplicityBins(multiplicityBins);
    hm->setMultiplicityBins(hiHFBins);
    hm->setHiHFEnergyBins(hiHFBins);
    hm->setIsMC(isMC);
    hm->setPtBins(ptBins);
    hm->setXjBins(xjBins);
    hm->setForestReader(reader);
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
    if (isMC && isEmbedded && useJERSmearing)
    {
        // The JER base seed used (the one chosen if 0 was given), so this output can be reproduced
        TNamed seed("JERSeed", std::to_string(reader->jerSeed()).c_str());
        oFile->WriteObject(&seed, "JERSeed");
    }
    oFile->Close();

    return 0;
}
