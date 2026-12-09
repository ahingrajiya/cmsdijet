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

ClassImp(ForestReader)

    //_________________
    ForestReader::ForestReader() :
    fEvent{nullptr}, fInFileName{nullptr}, fEvents2Read{0}, fEventsProcessed{0}, fIsMc{kFALSE}, fUseHltBranch{kFALSE}, fUseSkimmingBranch{kFALSE},
    fJetCollection{"ak4PFJetAnalyzer"}, fUseJets{kFALSE}, fUseTrackBranch{kFALSE}, fUseGenTrackBranch{kFALSE}, fHltTree{nullptr}, fSkimTree{nullptr}, fEventTree{nullptr},
    fTrkTree{nullptr}, fGenTrkTree{nullptr}, fJEC{nullptr}, fJECFiles{}, fJEU{nullptr}, fJEUFiles{}, fCollidingSystem{Form("PbPb")}, fCollidingEnergyGeV{5020},
    fYearOfDataTaking{2018}, fDoJetPtSmearing{kFALSE}, fFixJetArrays{kFALSE}, fEventCut{nullptr}, fJetCut{nullptr}, fRecoJet2GenJetId{}, fGenJet2RecoJet{},
    fTrackCut{nullptr}, fUseMatchedJets{kFALSE}, fEventsToProcess{-1}, fUseJetID{kFALSE}, fJetIDType{0}, fHiBinShift{0}, fIs_pp{kFALSE}, fIs_PbPb{kFALSE},
    fIs_pPb{kFALSE}, fJetJESCorrectionsFunction{nullptr}, fApplyJetJESCorrections{kFALSE}, fJEUType{0}, fSmearType{0}, fJetPtSmearingFunction{nullptr},
    fJERSmearingNomial{0}, fJERSmearingUp{0}, fJERSmearingDown{0}, fJERSmearingEtaEdges{0}, fRandom{nullptr}, fDoJEU{kFALSE}, fIsAOD{kFALSE}, fIsMiniAOD{kFALSE},
    fIs_OO{kFALSE}, fIsPbGoingSide{kFALSE}, fIsSkim{false}, fJetTree{nullptr}
{
    // Initialize many variables
    clearVariables();
    fRandom = new TRandom3(0);
}

//_________________
ForestReader::ForestReader(const Char_t* inputStream, const Bool_t& isAOD, const Bool_t& isMiniAOD, const Bool_t& useHltBranch, const Bool_t& useSkimmingBranch,
                           const Char_t* jetCollection, const Bool_t& useJets, const Bool_t& useTrackBranch, const Bool_t& useGenTrackBranch, const Bool_t& isMc,
                           const Bool_t& setStoreLocation, const Bool_t& useMatchedJets, const bool& isSkim) :
    fEvent{nullptr}, fInFileName{inputStream}, fIsAOD{isAOD}, fIsMiniAOD{isMiniAOD}, fEvents2Read{0}, fEventsProcessed{0}, fIsMc{isMc}, fUseHltBranch{useHltBranch},
    fUseSkimmingBranch{useSkimmingBranch}, fJetCollection{"ak4PFJetAnalyzer"}, fUseJets{useJets}, fUseTrackBranch{useTrackBranch}, fUseGenTrackBranch{useGenTrackBranch},
    fJEC{nullptr}, fJECFiles{}, fJEU{nullptr}, fJEUFiles{}, fCollidingSystem{Form("PbPb")}, fCollidingEnergyGeV{5020}, fYearOfDataTaking{2018}, fDoJetPtSmearing{kFALSE},
    fFixJetArrays{kFALSE}, fEventCut{nullptr}, fJetCut{nullptr}, fIsInStore{setStoreLocation}, fTrackCut{nullptr}, fUseMatchedJets{useMatchedJets}, fEventsToProcess{-1},
    fUseJetID{kFALSE}, fJetIDType{0}, fHiBinShift{0}, fIs_pp{kFALSE}, fIs_PbPb{kFALSE}, fIs_pPb{kFALSE}, fJetJESCorrectionsFunction{nullptr},
    fApplyJetJESCorrections{kFALSE}, fJEUType{0}, fSmearType{0}, fJetPtSmearingFunction{nullptr}, fJERSmearingNomial{0}, fJERSmearingUp{0}, fJERSmearingDown{0},
    fJERSmearingEtaEdges{0}, fRandom{nullptr}, fDoJEU{kFALSE}, fIs_OO{kFALSE}, fIsSkim{isSkim}

{
    // Initialize many variables
    clearVariables();
    fRandom = new TRandom3(0);
}

//_________________
ForestReader::~ForestReader()
{
    if (fEvent) delete fEvent;
    if (fHltTree) delete fHltTree;
    if (fSkimTree) delete fSkimTree;
    if (fEventTree) delete fEventTree;
    if (fUseJets) delete fJetTree;
    if (fTrkTree) delete fTrkTree;
    if (fGenTrkTree) delete fGenTrkTree;
    if (fRhoTree) delete fRhoTree;
    if (fJEC) delete fJEC;
    if (fJEU) delete fJEU;
    if (fEventCut) delete fEventCut;
    if (fJetCut) delete fJetCut;
    if (fTrackCut) delete fTrackCut;
}

//_________________
void ForestReader::clearVariables()
{
    fRunId = {0};
    fEventId = {0};
    fLumi = {0};
    fVertexZ = {-999.f};
    fHiBin = {-1};
    fPtHatWeight = {-1.f};
    fPtHat = {-1.f};
    fRho = {-1.f};
    fHiHFMinus = {-1.f};
    fHiHFPlus = {-1.f};
    fHiHFPF = {-1.f};
    fGenNtrkOff = {-1};
    fNtrkOff = {-1};
    fHiHFPlus = {-1.f};
    fGenMultiplicity = {-1};
    fSubEventMultiplicity = {-1};
    fPYTHIAMultiplicity = {-1};
    // bad jets and multiplicity to be added

    fNRecoJets = {0};
    fNGenJets = {0};
    fNTracks = {0};

    fFilters.clear();
    fTriggers.clear();

    // Loop over jets and tracks
    for (Short_t i{0}; i < 9999; i++)
    {
        // Jet variables
        if (i < 1000)
        {
            fRawJetPt[i] = {0.f};
            fRecoJetArea[i] = {0.f};
            fRecoJetPt[i] = {0.f};
            fRecoJetEta[i] = {0.f};
            fRecoJetPhi[i] = {0.f};
            fRecoJetWTAEta[i] = {0.f};
            fRecoJetWTAPhi[i] = {0.f};
            fRecoJetTrackMax[i] = {0.f};
            fRecoPfNHF[i] = {0.f};
            fRecoPfNEF[i] = {0.f};
            fRecoPfCHF[i] = {0.f};
            fRecoPfMUF[i] = {0.f};
            fRecoPfCEF[i] = {0.f};
            fRecoPfCHM[i] = {0};
            fRecoPfCEM[i] = {0};
            fRecoPfNHM[i] = {0};
            fRecoPfNEM[i] = {0};
            fRecoPfMUM[i] = {0};
            if (fIsMc)
            {
                fRefJetPt[i] = {0.f};
                fRefJetEta[i] = {0.f};
                fRefJetPhi[i] = {0.f};
                fRefJetWTAEta[i] = {0.f};
                fRefJetWTAPhi[i] = {0.f};
                fRefJetPartonFlavor[i] = {-999};
                fRefJetPartonFlavorForB[i] = {-99};
                fGenJetPt[i] = {0.f};
                fGenJetEta[i] = {0.f};
                fGenJetPhi[i] = {0.f};
                fGenJetWTAEta[i] = {0.f};
                fGenJetWTAPhi[i] = {0.f};
            }

        }  // if (i<100)
    }
    // Track variables
    if (fIsAOD)
    {
        for (Short_t i{0}; i < 29999; i++)
        {
            fTrackPtArray[i] = {0.f};
            fTrackEtaArray[i] = {0.f};
            fTrackPhiArray[i] = {0.f};
            fTrackPtErrArray[i] = {0.f};
            fTrackDcaXYArray[i] = {0.f};
            fTrackDcaZArray[i] = {0.f};
            fTrackDcaXYErrArray[i] = {0.f};
            fTrackDcaZErrArray[i] = {0.f};
            fTrackChi2Array[i] = {0.f};
            fTrackNDOFArray[i] = {0};
            fTrackPartFlowEcalArray[i] = {0.f};
            fTrackPartFlowHcalArray[i] = {0.f};
            fTrackMVAArray[i] = {0.f};
            fTrackAlgoArray[i] = {0};
            fTrackChargeArray[i] = {0};
            fTrackNHitsArray[i] = {0};
            fTrackNLayersArray[i] = {0};
            fTrackHighPurityArray[i] = {kFALSE};
        }
    }
    if (fIsMiniAOD)
    {
        fTrackPtVec->clear();
        fTrackEtaVec->clear();
        fTrackPhiVec->clear();
        fTrackPtErrVec->clear();
        fTrackDcaXYVec->clear();
        fTrackDcaZVec->clear();
        fTrackDcaXYErrVec->clear();
        fTrackDcaZErrVec->clear();
        fTrackChi2Vec->clear();
        fTrackNDOFVec->clear();
        fTrackPartFlowEcalVec->clear();
        fTrackPartFlowHcalVec->clear();
        fTrackChargeVec->clear();
        fTrackNHitsVec->clear();
        fTrackNLayersVec->clear();
        fTrackHighPurityVec->clear();
    }
    // for (Short_t i{0}; i<9999; i++)
    if (fIsMc)
    {
        fGenTrackPt->clear();
        fGenTrackEta->clear();
        fGenTrackPhi->clear();
        fGenTrackCharge->clear();
        fGenTrackPid->clear();
        fGenTrackSube->clear();
    }

    if (fIsMc)
    {
        fRecoJet2GenJetId.clear();
        fGenJet2RecoJet.clear();
    }
    if (fIs_OO)
    {
        fHiHFPFBins.clear();
    }
}

//_________________
Int_t ForestReader::init()
{
    std::cout << "====================================================" << std::endl;
    std::cout << "ForestReader:: Initializing Forest Reader" << std::endl;
    std::cout << "====================================================" << std::endl;
    std::cout << std::endl;
    Int_t status = 0;
    // Setup chains to read
    if (!fIsAOD && !fIsMiniAOD)
    {
        // If not AOD or MiniAOD, setup additional chains
        throw std::runtime_error("ForestReader::init() - Unsupported file type. Please use AOD or MiniAOD files.");
    }

    if (fIs_OO)
    {
        fHiHFPFBins = {0,       0.91197, 1.82394, 2.73591, 3.64788, 4.55985, 5.47182, 6.38379, 7.29576, 8.20773, 9.1197,  10.0317, 10.6667, 10.7669, 11.1084, 11.4511,
                       11.7967, 12.1453, 12.4985, 12.8586, 13.2279, 13.6047, 13.9872, 14.378,  14.7734, 15.1775, 15.5875, 16.0048, 16.4344, 16.8729, 17.3249, 17.7878,
                       18.2572, 18.7342, 19.2173, 19.7139, 20.221,  20.7368, 21.2654, 21.7955, 22.3333, 22.8819, 23.446,  24.0097, 24.5881, 25.179,  25.7856, 26.3914,
                       27.0037, 27.6247, 28.2619, 28.9063, 29.5473, 30.2005, 30.8754, 31.5574, 32.2518, 32.9558, 33.6616, 34.3925, 35.1279, 35.8711, 36.618,  37.3905,
                       38.1709, 38.9568, 39.76,   40.5757, 41.3886, 42.2135, 43.0613, 43.921,  44.8002, 45.6699, 46.5569, 47.4536, 48.3673, 49.2971, 50.2437, 51.1962,
                       52.1656, 53.1554, 54.1508, 55.1587, 56.1668, 57.1942, 58.2508, 59.3168, 60.406,  61.5058, 62.6151, 63.7513, 64.8938, 66.0488, 67.2111, 68.4189,
                       69.6168, 70.8422, 72.0903, 73.3433, 74.6371, 75.9344, 77.2465, 78.5776, 79.9278, 81.3019, 82.7002, 84.105,  85.5389, 86.9959, 88.4836, 89.9969,
                       91.5244, 93.0648, 94.6373, 96.2243, 97.8198, 99.454,  101.105, 102.798, 104.466, 106.186, 107.925, 109.692, 111.487, 113.265, 115.092, 116.936,
                       118.856, 120.819, 122.768, 124.744, 126.732, 128.739, 130.809, 132.907, 135.033, 137.173, 139.34,  141.543, 143.777, 146.028, 148.298, 150.674,
                       153.07,  155.464, 157.912, 160.369, 162.846, 165.358, 167.907, 170.503, 173.094, 175.76,  178.495, 181.231, 183.991, 186.784, 189.674, 192.575,
                       195.507, 198.523, 201.592, 204.653, 207.796, 210.983, 214.245, 217.554, 220.881, 224.256, 227.741, 231.249, 234.786, 238.444, 242.096, 245.842,
                       249.627, 253.523, 257.577, 261.697, 265.88,  270.16,  274.601, 279.162, 283.888, 288.745, 293.767, 298.968, 304.526, 310.308, 316.408, 322.893,
                       329.956, 337.457, 345.746, 354.995, 365.685, 378.512, 395.16,  420.836, 526.238};
    }
    status = setupChains();
    // Setup branches to read
    setupBranches();
    // Setup jet energy correction files and pointer
    setupJEC();
    setupJEU();
    SetUpWeightFunctions();
    setUpJER();
    fEventCut->report();
    fJetCut->report();
    fTrackCut->report();

    std::cout << "=====================================================================" << std::endl;
    std::cout << "ForestReader:: Initialization completed. Exiting ForestReader." << std::endl;
    std::cout << "=====================================================================" << std::endl;
    std::cout << std::endl;
    return status;
}

//________________
void ForestReader::setupJEC()
{
    std::cout << "===========Setting up JEC correction============" << std::endl;

    if (fJECFiles.empty())
    {
        std::cout << "[WARNING] No JEC file is given. Reader will skip JEC for this scan. " << std::endl;
        if (fJEC) delete fJEC;
        std::cout << "=============Setting Up JEC \t[DONE]==================" << std::endl;
        std::cout << std::endl;
        return;
    }

    std::vector<std::string> tmp;
    for (UInt_t i{0}; i < fJECFiles.size(); i++)
    {
        tmp.push_back(Form("../aux_files/%s_%i/JEC/%s", fCollidingSystem.Data(), fCollidingEnergyGeV, fJECFiles.at(i).c_str()));
    }

    fJECFiles.clear();
    fJECFiles = tmp;

    std::cout << "JEC files added: " << std::endl;
    for (UInt_t i{0}; i < fJECFiles.size();)
    {
        if (std::filesystem::exists(fJECFiles[i]))
        {
            std::cout << Form("File %i : ", i + 1) << fJECFiles.at(i) << std::endl;
            ++i;
        }
        else
        {
            std::cerr << "JEC File : " << fJECFiles.at(i) << " does not exist !" << std::endl;
            fJECFiles.erase(fJECFiles.begin() + i);
        }
    }

    if (!fJECFiles.empty())
    {
        fJEC = new JetCorrector(fJECFiles);
    }
    else
    {
        std::cout << "No JEC files exist. Skipping JEC!" << std::endl;
        delete fJEC;
        fJEC = {nullptr};
    }
    std::cout << "=============Setting Up JEC \t[DONE]==================" << std::endl;
    std::cout << std::endl;
}

void ForestReader::setupJEU()
{
    std::cout << "===========Setting up JEU correction============" << std::endl;
    // Next part is needed only if JEU correction is applied
    if (!fDoJEU)
    {
        std::cout << "JEU correction is not applied. Skipping setup." << std::endl;
        std::cout << std::endl;
        return;
    }
    if (fIsMc)
    {
        std::cout << "[WARNING] JEU correction is not applied for MC. Skipping setup." << std::endl;
        std::cout << std::endl;
        return;
    }
    std::cout << "Setting up JEU correction" << std::endl;
    if (fJEUType == 0)
    {
        std::cout << "JEU correction is not applied. Skipping setup." << std::endl;
        std::cout << std::endl;

        return;
    }

    // If no correction file is specified
    if (fJEUFiles.empty())
    {
        std::cout << "[WARNING] Default JEU file with parameters will be used" << std::endl;
        std::runtime_error("No JEU files specified. Please add JEU files using addJEUFile() method.");
    }

    TString tmp = Form("../aux_files/%s_%i/JEC/%s", fCollidingSystem.Data(), fCollidingEnergyGeV, fJEUFiles.at(0).c_str());

    fJEU = new JetUncertainty(tmp.Data());
    std::cout << "JEU file: " << tmp.Data() << std::endl;
    std::cout << "=============Setting Up JEU \t[DONE]==================" << std::endl;
    std::cout << std::endl;
}

void ForestReader::SetUpWeightFunctions()
{
    std::cout << "===============Setting Up Weight Functions for Forest Reader ============" << std::endl;
    if (fIs_pPb && fJetCollection == "akCs4PFJetAnalyzer")
    {
        std::cout << "ForestReader::Setting Up JES Correction Weight Functions for p-Pb collisions with akCs4PFJetAnalyzer" << std::endl;
        fJetJESCorrectionsFunction = new TF1("fJetJESCorrectionsFunction", "sqrt([0] + [1]/x)", 30.0, 800.0, TF1::EAddToList::kNo);
        fJetJESCorrectionsFunction->SetParameters(1.00269e+00, 4.82019e+00);
        std::cout << "Setting Up JES  Weight Function \t[DONE]" << std::endl;
        std::cout << std::endl;
    }
    std::cout << "=======Setting Up Weight Functions for Forest Reader \t[DONE]======" << std::endl;
    std::cout << std::endl;
}

int ForestReader::getHiBin(const double& hiHFplus, std::vector<double> boundaries) const
{
    if (hiHFplus > boundaries.back()) return 200;
    auto it = std::upper_bound(boundaries.begin(), boundaries.end(), hiHFplus);
    int idx = it - boundaries.begin();
    return 200 - idx;
}

//________________
Float_t ForestReader::jetPtWeight(const Bool_t& isMC, const std::string& system, const Int_t& year, const Int_t& energy, float jetpt) const
{
    Float_t jetptweight = 1.0;

    // JetPtWeightFunction is derived from MC vs data jet pT spectra.
    /*
    if(isMC && system == "pp" && energy == 5020 && year == 2017){
        TF1 *JetPtWeightFunction = new TF1("JetPtWeightFunction", "pol3", 0.0, 500.0); //Derived from all jets above 120
    GeV and JECv6 JetPtWeightFunction->SetParameters(0.79572,0.0021861,-6.35407e-06,6.66435e-09); jetptweight =
    JetPtWeightFunction->Eval(jetpt);
    }
    */
    return jetptweight;
}

Float_t ForestReader::JetJESCorrections(const Float_t& jetpt)
{
    if (!fIs_pPb || !fJetJESCorrectionsFunction)
    {
        std::cerr << "Jet JES Corrections function is not set or not applicable for the current system : " << fCollidingSystem << std::endl;
        std::cerr << "Returning 1.0 as default correction factor." << std::endl;
        return 1.0;
    }
    if (jetpt <= 30.0)
    {
        return fJetJESCorrectionsFunction->Eval(31.0);
    }
    else if (jetpt >= 800.0)
    {
        return fJetJESCorrectionsFunction->Eval(800.0);
    }
    else
    {
        return fJetJESCorrectionsFunction->Eval(jetpt);
    }
}
//________________
Float_t ForestReader::leadJetPtWeight(const Bool_t& isMC, const std::string& system, const Int_t& year, const Int_t& energy, const Float_t& leadjetpt) const
{
    Float_t leadjetptweight = 1.0;

    // LeadJetPtWeightFunction is derived from MC vs data leading jet pT spectra.
    /*
    if(isMC && system == "pp" && energy == 5020 && year == 2017){
        TF1 *LeadJetPtWeightFunction = new TF1("LeadJetPtWeightFunction", "pol3", 0.0, 500.0); //Derived from leading
    jets above 120 GeV and JECv6 LeadJetPtWeightFunction->SetParameters(0.876682,0.00131479,-3.90884e-06,4.40358e-09); ;
        leadjetptweight = LeadJetPtWeightFunction->Eval(leadjetpt);
    }
    */
    return leadjetptweight;
}

//________________
Float_t ForestReader::subleadJetPtWeight(const Bool_t& isMC, const std::string& system, const Int_t& year, const Int_t& energy, const Float_t& subleadjetpt) const
{
    Float_t subleadjetptweight = 1.0;

    // SubLeadJetPtWeightFunction is derived from MC vs data subleading jet pT spectra.
    /*
    if(isMC && system == "pp" && energy == 5020 && year == 2017){
        TF1 *SubLeadJetPtWeightFunction = new TF1("SubLeadJetPtWeightFunction", "pol3", 0.0, 500.0); //Derived from
    leading jets above 120 GeV and JECv6
        SubLeadJetPtWeightFunction->SetParameters(0.876682,0.00131479,-3.90884e-06,4.40358e-09); ;
        subleadjetptweight = SubLeadJetPtWeightFunction->Eval(subleadjetpt);
    }
    */
    return subleadjetptweight;
}

void ForestReader::setUpJER()
{
    std::cout << "===========Setting up JER Smearing============" << std::endl;
    if (!fDoJetPtSmearing)
    {
        std::cout << "Jet Energy Resolution (JER) smearing is not enabled. Skipping setup." << std::endl;
        std::cout << std::endl;
        return;
    }
    if (!fIsMc)
    {
        std::cerr << "Jet Energy Resolution (JER) smearing is only applicable for MC samples." << std::endl;
        std::cout << std::endl;

        return;
    }

    std::cout << "Setting Up JER with Smear Type : " << fSmearType << " for Colliding System " << fCollidingSystem << std::endl;
    fJERSmearingEtaEdges.clear();
    fJERSmearingNomial.clear();
    fJERSmearingUp.clear();
    fJERSmearingDown.clear();
    if (fIs_pPb)
    {
        fJERSmearingEtaEdges = {-5.191, -3.139, -2.964, -2.853, -2.5, -2.322, -2.043, -1.93, -1.74, -1.305, -1.131, -0.783, -0.522, 0.0,
                                0.522,  0.783,  1.131,  1.305,  1.74, 1.93,   2.043,  2.322, 2.5,   2.853,  2.964,  3.139,  5.191};

        fJERSmearingNomial = {1.1922,  1.1869, 1.7788, 1.3418, 1.2963, 1.1512, 1.1426, 1.1000, 1.1278, 1.1609, 1.1464, 1.1948, 1.15958,
                              1.15958, 1.1948, 1.1464, 1.1609, 1.1278, 1.1000, 1.1426, 1.1512, 1.2963, 1.3418, 1.7788, 1.1869, 1.1922};

        fJERSmearingUp = {1.341, 1.3112, 1.9796, 1.5509, 1.5334, 1.2652, 1.264, 1.2079, 1.2264, 1.2634, 1.2096, 1.26,   1.224,
                          1.224, 1.26,   1.2096, 1.2634, 1.2264, 1.2079, 1.264, 1.2652, 1.5334, 1.5509, 1.9796, 1.3112, 1.341};

        fJERSmearingDown = {1.0434, 1.0626, 1.578,  1.1327, 1.0592, 1.0372, 1.0212, 0.9921, 1.0292, 1.0584, 1.0832, 1.1296, 1.095,
                            1.095,  1.1296, 1.0832, 1.0584, 1.0292, 0.9921, 1.0212, 1.0372, 1.0592, 1.1327, 1.578,  1.0626, 1.0434};

        fJetPtSmearingFunction = new TF1("fJetPtSmearingFunction", "sqrt( [0] * [0] + [1] * [1] / x )", 30., 800.);
        fJetPtSmearingFunction->SetParameter(0, 0.0415552);
        fJetPtSmearingFunction->SetParameter(1, 0.960013);
    }

    std::cout << "Setting Up JER Smearing \t[DONE]" << std::endl;
    std::cout << std::endl;
}

Double_t ForestReader::retriveResolutionFactor(const Float_t& jeteta) const
{
    Double_t resolutionFactor{1.0};
    Double_t value{1.0};
    if (fJERSmearingEtaEdges.empty() || fJERSmearingNomial.empty() || fJERSmearingUp.empty() || fJERSmearingDown.empty())
    {
        std::cerr << "Jet Energy Resolution (JER) smearing is not set up properly." << std::endl;
        return 1.0;
    }

    auto it = std::upper_bound(fJERSmearingEtaEdges.begin(), fJERSmearingEtaEdges.end(), jeteta);

    if (it == fJERSmearingEtaEdges.begin())
    {
        std::cerr << "Jet eta is below the minimum edge. Returning Factor of 1." << std::endl;
        return 1.;  // or handle differently if needed
    }

    size_t idx = std::distance(fJERSmearingEtaEdges.begin(), it) - 1;

    if (idx >= fJERSmearingNomial.size())
    {
        idx = fJERSmearingNomial.size() - 1;
    }

    if (fSmearType == 0)  // Nominal
    {
        value = fJERSmearingNomial[idx];
    }
    else if (fSmearType == 1)  // Up
    {
        value = fJERSmearingUp[idx];
    }
    else if (fSmearType == -1)  // Down
    {
        value = fJERSmearingDown[idx];
    }
    else
    {
        std::cerr << "Invalid smear type. Returning Factor of 1." << std::endl;
        return 1.0;  // Default resolution factor
    }
    resolutionFactor = TMath::Sqrt(TMath::Max(value * value - 1.0, 0.0));
    // std::cout << "Jet Eta : " << jeteta << " | Index: " << idx << " | Factor: " << resolutionFactor << " | Value : " << value << std::endl;
    return resolutionFactor;
}

//________________
Float_t ForestReader::jetPtSmering(const Float_t& refPt, const Float_t& jeteta, const Bool_t& dosmearing) const
{
    if (!dosmearing || !fJetPtSmearingFunction || !fIsMc)
    {
        return 1.0;
    }
    Double_t res = retriveResolutionFactor(jeteta);
    Double_t smearFactor = 1.0;
    if (refPt <= 30.)
    {
        smearFactor = res * fJetPtSmearingFunction->Eval(31.);
    }
    else if (refPt >= 800)
    {
        smearFactor = res * fJetPtSmearingFunction->Eval(799.);
    }
    else
    {
        smearFactor = res * fJetPtSmearingFunction->Eval(refPt);
    }
    fRandom->SetSeed(1729);
    double extraCorr = fRandom->Gaus(1., smearFactor);
    // std::cout << "Resolution factor: " << res << " sigma: " << smearFactor << " refPt: " << refPt
    //           << " correction factor: " << extraCorr << std::endl;
    // std::cout << "\t[DONE]\n";

    return extraCorr;
}

//________________
Float_t ForestReader::trkEtaMixWeight(const Bool_t& isMC, const std::string& system, const Int_t& year, const Int_t& energy, const Float_t& trketa,
                                      const Bool_t& reco) const
{
    float trketamixweight = 1.0;

    // TrkEtaMixWeightFunction is derived from trk eta from signal over trk eta from mixing
    /*
    if(isMC && system == "pp" && energy == 5020 && year == 2017 && !reco){
        TF1 *TrkEtaMixWeightFunction = new TF1("TrkEtaMixWeightFunction", "pol3", 0.0, 500.0);
        TrkEtaMixWeightFunction->SetParameters(0.174881, -0.00091979, 3.50064e-06, -6.52541e-09, 4.64199e-12);
        trketamixweight = TrkEtaMixWeightFunction->Eval(jetpt);
    }
    */
    return trketamixweight;
}

//________________
Float_t ForestReader::eventWeight(const Bool_t& isMC, const Bool_t& use_centrality, const std::string& system, const Int_t& year, const Int_t& energy, const Float_t& vz,
                                  const Int_t mult, const Float_t& weighttree, const Float_t& leadjetpt) const
{
    Float_t vzweight = 1.0;
    Float_t multweight = 1.0;
    Float_t evtweight = 1.0;
    Float_t multefficiency = 1.0;
    Float_t jetefficiency = 1.0;
    Float_t totalweight = 1.0;

    // VzWeightFunction is derived from MC vs data event Vz --> MC only --> vzweight
    // MultCentWeightFunction is derived from MC vs data event multiplicity or centrality --> MC only --> multweight
    // MultTriggerWeightFunction is derived from the turn on plots as function of multiplicity --> RECO only
    // JetTriggerWeightFunction is derived from the turn on plots as function of leading jet pT --> RECO only
    // weighttree is the pthat weight --> MC only

    if (isMC && !use_centrality && system == "pp" && energy == 5020 && year == 2017)
    {
        TF1* VzWeightFunction = new TF1("VzWeightFunction", "pol6", -15.0, 15.0);
        VzWeightFunction->SetParameters(0.973805, 0.00339418, 0.000757544, -1.37331e-06, -2.82953e-07, -3.06778e-10, 3.48615e-09);
        vzweight = VzWeightFunction->Eval(vz);

        TF1* MultCentWeightFunction = new TF1("MultCentWeightFunction", "pol0", 0.0, 500.0);
        MultCentWeightFunction->SetParameter(0, 1.0);
        multweight = MultCentWeightFunction->Eval(mult);

        TF1* MultTriggerWeightFunction = new TF1("MultTriggerWeightFunction", "pol0", 0.0, 500.0);  // fitted from turn on curves
        MultTriggerWeightFunction->SetParameter(0, 1.0);
        Float_t multtrigweight = 1.0;
        multtrigweight = MultTriggerWeightFunction->Eval(mult);
        multefficiency = 1. / multtrigweight;

        TF1* JetTriggerWeightFunction = new TF1("JetTriggerWeightFunction", "pol0", 0.0, 500.0);  // fitted from turn on curves
        JetTriggerWeightFunction->SetParameter(0, 1.0);
        Float_t jettrigweight = 1.0;
        jettrigweight = JetTriggerWeightFunction->Eval(leadjetpt);
        jetefficiency = 1. / jettrigweight;

        evtweight = weighttree;
    }

    totalweight = evtweight * multweight * vzweight * multefficiency * jetefficiency;
    return totalweight;
}

Bool_t ForestReader::JetIDType1(const Float_t& trackMaxPt, const Float_t& jetRawPt)
{
    Bool_t jetID = kTRUE;
    if (trackMaxPt / jetRawPt < 0.01 || trackMaxPt / jetRawPt > 0.98)
    {
        jetID = kFALSE;
    }
    return jetID;
}

Bool_t ForestReader::JetIDType2(const Float_t& jtNHF, const Float_t& jtNEF, const Float_t& jtCHF, const Float_t& jtMUF, const Float_t& jtCEF, const Int_t& jtCHM,
                                const Int_t& jtCEM, const Int_t& jtNHM, const Int_t& jtNEM, const Int_t& jtMUM, const float_t& jetEta)
{
    Bool_t jetID = kTRUE;
    Int_t ChargedMult = jtCHM + jtCEM + jtMUM;
    Int_t NeutralMult = jtNHM + jtNEM;
    Int_t NConst = ChargedMult + NeutralMult;
    Float_t chemFracCut = 0.9;  // Magic Number provided by the JetMET group
    Float_t nhFracCut = 0.9;    // Magic Number provided by the JetMET group
    if (!fIs_OO)
    {
        if (fabs(jetEta) <= 2.7)
        {
            if (jtNHF >= nhFracCut || jtNEF >= nhFracCut || NConst <= 1 || jtMUF >= 0.8)
            {
                jetID = kFALSE;
            }
            if (fabs(jetEta) <= 2.4)
            {
                if (jtCHF <= 0. || ChargedMult <= 0 || jtCEF >= chemFracCut)
                {
                    jetID = kFALSE;
                }
            }
        }
        else if (fabs(jetEta) > 2.7 && fabs(jetEta) <= 3.0)
        {
            if (jtNEF <= 0.01 || jtNEF >= 0.98 || NeutralMult <= 2)
            {
                jetID = kFALSE;
            }
        }
        else if (fabs(jetEta) > 3.0)
        {
            if (jtNEF >= 0.9 || NeutralMult <= 10)
            {
                jetID = kFALSE;
            }
        }
    }
    else if (fIs_OO)
    {
        if (jtCHF <= 0.01 || jtCHF >= 0.99) jetID = false;
        if (jtNHF >= 0.99) jetID = false;
        if (jtNEF >= 0.99) jetID = false;
        if (jtCHM <= 0) jetID = false;
    }
    return jetID;
}

//_________________
void ForestReader::finish()
{
    if (fFilesSkipped)
        std::cerr << "ForestReader: " << fFilesSkipped << " file(s) could not be read to the end, " << fEntriesSkipped << " of " << fEvents2Read
                  << " entries skipped (see SKIPPED FILE above)" << std::endl;
}

//_________________
Int_t ForestReader::setupChains()
{
    // Setup chains (0-good, 1-bad)
    Int_t returnStatus = 1;

    // Setup chains to read
    std::cout << "==================ForestReader:: Setting up chains to read=====================" << std::endl;
    std::cout << std::endl;

    std::cout << ">>>>>>>>>>>>>>Setting Up Trees <<<<<<<<<<<<<" << std::endl;
    // Use event branch
    fEventTree = new TChain("hiEvtAnalyzer/HiTree");
    std::cout << "Setting Tree for events : " << fEventTree->GetName() << "\t [Done]" << std::endl;

    // Use HLT branch
    if (fUseHltBranch)
    {
        fHltTree = new TChain("hltanalysis/HltTree");
        std::cout << "Setting Tree for High Level Trigger : " << fHltTree->GetName() << "\t [Done]" << std::endl;
    }
    // Use skimming branch
    if (fUseSkimmingBranch)
    {
        fSkimTree = new TChain("skimanalysis/HltTree");
        std::cout << "Setting Tree for Skimming Analysis : " << fSkimTree->GetName() << "\t [Done]" << std::endl;
    }
    // Use jet branch
    if (fUseJets)
    {
        fJetTree = new TChain(Form("%s/t", fJetCollection.Data()));
        std::cout << "Setting Tree for Jets : " << fJetTree->GetName() << "\t [Done]" << std::endl;
    }

    // Use reconstructed track branch
    if (fUseTrackBranch)
    {
        std::string treePath = fTrackTreeName + "/trackTree";

        fTrkTree = new TChain(treePath.c_str());

        std::cout << "Setting Tree for Reconstructed Tracks : " << fTrkTree->GetName() << "\t [Done]" << std::endl;
    }
    // Use generated track branch
    if (fIsMc && fUseGenTrackBranch)
    {
        fGenTrkTree = new TChain("HiGenParticleAna/hi");
        std::cout << "Setting Tree for Generated Tracks : " << fGenTrkTree->GetName() << "\t [Done]" << std::endl;
    }
    // Use rho tree (rho is an input of L1FastJet)
    if (fUseRhoTree)
    {
        fRhoTree = new TChain("ggHiNtuplizer/EventTree");
        std::cout << "Setting Tree for rho : " << fRhoTree->GetName() << "\t [Done]" << std::endl;
    }
    std::cout << ">>>>>>>>>>>>>>>>>Tree Setting \t[DONE]<<<<<<<<<<<<<<<<<<<\n";
    std::cout << std::endl;

    // Initialize input file name (should switch to const char* processing later)
    std::cout << ">>>>>>>>>>>>>>>>>>>>Adding Input Files to the Chain<<<<<<<<<<<<<<<<<<" << std::endl;
    std::cout << "Input File List : " << fInFileName << std::endl;
    TString input(fInFileName);

    // Check input exists
    if (input.Length() <= 0)
    {
        std::cerr << "No normal inputfile. Terminating." << std::endl;
        returnStatus = 1;
        exit(0);
    }
    // Normail input
    else
    {
        // If input is a single ROOT file
        if (input.Index(".root") > 0)
        {
            std::cout << Form("Adding %s file to chains\n", input.Data());
            fEventTree->Add(input.Data());
            if (fUseSkimmingBranch) fSkimTree->Add(input.Data());
            if (fUseJets) fJetTree->Add(input.Data());
            if (fUseTrackBranch) fTrkTree->Add(input.Data());
            if (fIsMc && fUseGenTrackBranch) fGenTrkTree->Add(input.Data());
            if (fUseHltBranch) fHltTree->Add(input.Data());
            if (fUseRhoTree) fRhoTree->Add(input.Data());

            if (fEventsToProcess == -1)
            {
                fEvents2Read = fEventTree->GetEntries();
            }
            else
            {
                fEvents2Read = fEventsToProcess;
            }

            std::cout << Form("Total number of events to read: %lld\n", fEvents2Read);
        }
        // Assuming that list of files is provided instead of a single file
        else
        {
            std::ifstream inputStream(input.Data());

            if (!inputStream) std::cout << Form("ERROR: Cannot open file list: %s\n", input.Data());
            Int_t nFiles = 0;
            std::string file;
            size_t pos;
            while (getline(inputStream, file))
            {
                // NOTE: our external formatters may pass "file NumEvents"
                //       Take only the first part
                // cout << "DEBUG found " <<  file << endl;
                pos = file.find_first_of(" ");
                if (pos != std::string::npos) file.erase(pos, file.length() - pos);
                // std::cout << "DEBUG found [" << file << "]" << std::endl;

                // Check that file is of a correct name
                if (file.find(".root") != std::string::npos)
                {
                    // Open file
                    if (fIsInStore)
                    {
                        file = "root://xrootd-vanderbilt.sites.opensciencegrid.org/" + file;
                        // file = "root://cmsxrootd.fnal.gov/" + file;
                    }

                    // Open file
                    TFile* ftmp = TFile::Open(file.c_str());

                    // Check file is not zombie and contains information
                    // std::cout << ftmp << std::endl;
                    // std::cout << ftmp->IsZombie() << std::endl;
                    // std::cout << ftmp->GetNkeys() << std::endl;
                    if (ftmp && !ftmp->IsZombie() && !ftmp->TestBit(TFile::kRecovered) && ftmp->GetNkeys() && treesInStep(ftmp))
                    {
                        std::cout << Form("Adding file to chain: %s\n", file.c_str());
                        // Adding file to chains
                        fEventTree->Add(file.c_str());
                        if (fUseHltBranch) fHltTree->Add(file.c_str());
                        if (fUseSkimmingBranch) fSkimTree->Add(file.c_str());
                        if (fUseJets) fJetTree->Add(file.c_str());
                        if (fUseTrackBranch) fTrkTree->Add(file.c_str());
                        if (fIsMc && fUseGenTrackBranch) fGenTrkTree->Add(file.c_str());
                        if (fUseRhoTree) fRhoTree->Add(file.c_str());
                        ++nFiles;
                    }  // if(ftmp && !ftmp->IsZombie() && ftmp->GetNkeys())

                    if (ftmp)
                    {
                        ftmp->Close();
                    }  // if (ftmp)
                }  // if ( file.find(".root") != std::string::npos && file.find("Forest") != std::string::npos &&
                   // file.find("AOD") != std::string::npos )
            }  // while ( getline( inputStream, file ) )
            if (fEventsToProcess == -1)
            {
                fEvents2Read = fEventTree->GetEntries();
            }
            else
            {
                fEvents2Read = fEventsToProcess;
            }
            std::cout << Form("Total number of files in chain: %d\n", nFiles);
            std::cout << Form("Total number of events to read: %lld\n", fEvents2Read);
            std::cout << ">>>>>>>>>>>>>>>Files have been added to Chains<<<<<<<<<<<<<<<<<<<" << std::endl;
            std::cout << "===============Setting Up Chains \t[DONE]====================" << std::endl;
            std::cout << std::endl;
        }  // else {   if file list
        returnStatus = 0;
    }  // else {   if normal input
    setupFileOffsets();
    return returnStatus;
}

//_________________
void ForestReader::setupBranches()
{
    // Disable all branches - this is important while reading big files
    fEventTree->SetBranchStatus("*", 0);
    if (fUseHltBranch) fHltTree->SetBranchStatus("*", 0);
    if (fUseSkimmingBranch) fSkimTree->SetBranchStatus("*", 0);
    if (fUseJets) fJetTree->SetBranchStatus("*", 0);
    if (fUseTrackBranch) fTrkTree->SetBranchStatus("*", 0);
    if (fUseGenTrackBranch && fIsMc) fGenTrkTree->SetBranchStatus("*", 0);
    if (fUseRhoTree) fRhoTree->SetBranchStatus("*", 0);

    // Rho for the JEC (L1FastJet)
    if (fUseRhoTree)
    {
        fRhoTree->SetBranchStatus("rho", 1);
        fRhoTree->SetBranchAddress("rho", &fRho);
    }

    // enable branches of interest -> see definition of each variables above

    // Event quantities
    fEventTree->SetBranchStatus("run", 1);
    fEventTree->SetBranchStatus("evt", 1);
    fEventTree->SetBranchStatus("lumi", 1);
    fEventTree->SetBranchStatus("vz", 1);
    if (fIs_PbPb || fIs_OO)
    {
        fEventTree->SetBranchStatus("hiBin", 1);  // centrality only for PbPb and XeXe
        fEventTree->SetBranchAddress("hiBin", &fHiBin);
    }
    if (fIs_OO)
    {
        fEventTree->SetBranchStatus("hiHF_pf", 1);
        fEventTree->SetBranchAddress("hiHF_pf", &fHiHFPF);
    }
    if (fIs_OO && fIsSkim)
    {
        fEventTree->SetBranchStatus("nTrkOff", 1);
        fEventTree->SetBranchAddress("nTrkOff", &fNtrkOff);
        fEventTree->SetBranchStatus("gennTrkOff", 1);
        fEventTree->SetBranchAddress("gennTrkOff", &fGenNtrkOff);
        fEventTree->SetBranchStatus("genSubEMult", 1);
        fEventTree->SetBranchAddress("genSubEMult", &fSubEventMultiplicity);
        fEventTree->SetBranchStatus("genPythiaMult", 1);
        fEventTree->SetBranchAddress("genPythiaMult", &fPYTHIAMultiplicity);
        fEventTree->SetBranchStatus("genMult", 1);
        fEventTree->SetBranchAddress("genMult", &fGenMultiplicity);
    }
    fEventTree->SetBranchAddress("run", &fRunId);
    fEventTree->SetBranchAddress("evt", &fEventId);
    fEventTree->SetBranchAddress("lumi", &fLumi);
    fEventTree->SetBranchAddress("vz", &fVertexZ);
    fEventTree->SetBranchStatus("hiHFplus", 1);
    fEventTree->SetBranchStatus("hiHFminus", 1);
    if (fIsMc)
    {
        fEventTree->SetBranchStatus("b", 1);
        fEventTree->SetBranchAddress("b", &fImpactParameter);
    }

    if (fIs_pPb)
    {
        if (!fIsMc)
        {
            if (fIsPbGoingSide)
            {
                fEventTree->SetBranchAddress("hiHFplus", &fHiHFMinus);
                fEventTree->SetBranchAddress("hiHFminus", &fHiHFPlus);
            }
            else
            {
                fEventTree->SetBranchAddress("hiHFplus", &fHiHFPlus);
                fEventTree->SetBranchAddress("hiHFminus", &fHiHFMinus);
            }
        }
        else
        {
            if (!fIsPbGoingSide)
            {
                fEventTree->SetBranchAddress("hiHFplus", &fHiHFMinus);
                fEventTree->SetBranchAddress("hiHFminus", &fHiHFPlus);
            }
            else
            {
                fEventTree->SetBranchAddress("hiHFplus", &fHiHFPlus);
                fEventTree->SetBranchAddress("hiHFminus", &fHiHFMinus);
            }
        }
    }
    else
    {
        fEventTree->SetBranchAddress("hiHFplus", &fHiHFPlus);
        fEventTree->SetBranchAddress("hiHFminus", &fHiHFMinus);
    }

    if (fIsMc)
    {
        fEventTree->SetBranchStatus("weight", 1);
        fEventTree->SetBranchStatus("pthat", 1);
        fEventTree->SetBranchAddress("weight", &fPtHatWeight);
        fEventTree->SetBranchAddress("pthat", &fPtHat);
    }

    if (fUseHltBranch)
    {
        if (fTriggers.empty())
        {
            throw std::runtime_error("No HLT filters provided");
        }

        fTriggerPointers = new Int_t[fTriggers.size()];
        for (size_t i = 0; i < fTriggers.size(); i++)
        {
            if (fHltTree->GetLeaf(fTriggers[i].c_str()))
            {
                fHltTree->SetBranchStatus(fTriggers[i].c_str(), 1);
                fHltTree->SetBranchAddress(fTriggers[i].c_str(), &fTriggerPointers[i]);
            }
            else
            {
                throw std::runtime_error("Terminating ! Following HLT trigger was not found in the tree : " + fTriggers[i]);
            }
        }

    }  // if ( fUseHltBranch )

    // Skimming quantities
    if (fUseSkimmingBranch)
    {
        if (fFilters.empty())
        {
            throw std::runtime_error("No skimming filters provided");
        }
        fFilterPointers = new Int_t[fFilters.size()];
        std::memset(fFilterPointers, 0, fFilters.size() * sizeof(Int_t));

        for (size_t i = 0; i < fFilters.size(); i++)
        {
            if (fSkimTree->GetLeaf(fFilters[i].c_str()))
            {
                fSkimTree->SetBranchStatus(fFilters[i].c_str(), 1);
                fSkimTree->SetBranchAddress(fFilters[i].c_str(), &fFilterPointers[i]);
            }
            else
            {
                throw std::runtime_error("Terminating ! Following Skim filter was not found in the tree : " + fFilters[i]);
            }
        }
    }  // if ( fUseSkimmingBranch )

    // Jet quantities
    if (fUseJets)
    {
        fJetTree->SetBranchStatus("nref", 1);
        fJetTree->SetBranchStatus("rawpt", 1);
        fJetTree->SetBranchStatus("trackMax", 1);
        fJetTree->SetBranchStatus("jteta", 1);
        fJetTree->SetBranchStatus("jtphi", 1);
        fJetTree->SetBranchStatus("WTAeta", 1);
        fJetTree->SetBranchStatus("WTAphi", 1);

        if (fIs_pp || fIs_PbPb)
        {
            fJetTree->SetBranchStatus("jtpt", 1);
            fJetTree->SetBranchAddress("jtpt", &fRecoJetPt);
        }
        fJetTree->SetBranchAddress("nref", &fNRecoJets);
        fJetTree->SetBranchAddress("rawpt", &fRawJetPt);
        fJetTree->SetBranchAddress("trackMax", &fRecoJetTrackMax);
        fJetTree->SetBranchAddress("jteta", &fRecoJetEta);
        fJetTree->SetBranchAddress("jtphi", &fRecoJetPhi);
        fJetTree->SetBranchAddress("WTAeta", &fRecoJetWTAEta);
        fJetTree->SetBranchAddress("WTAphi", &fRecoJetWTAPhi);

        // Jet area for the JEC (L1FastJet). Forests have jtarea; skims do not, and then a constant is used.
        fHasJetArea = (fJetTree->GetBranch("jtarea") != nullptr);
        if (fHasJetArea)
        {
            fJetTree->SetBranchStatus("jtarea", 1);
            fJetTree->SetBranchAddress("jtarea", &fRecoJetArea);
            std::cout << "JEC jet area read from " << fJetTree->GetName() << " jtarea" << std::endl;
        }
        else
        {
            std::cout << "[WARNING] " << fJetTree->GetName() << " has no jtarea branch: the JEC uses a jet area of " << fDefaultJetArea << std::endl;
        }

        if (fUseJetID && fJetIDType == 2)
        {
            fJetTree->SetBranchStatus("jtPfNHF", 1);
            fJetTree->SetBranchStatus("jtPfNEF", 1);
            fJetTree->SetBranchStatus("jtPfCHF", 1);
            fJetTree->SetBranchStatus("jtPfMUF", 1);
            fJetTree->SetBranchStatus("jtPfCEF", 1);
            fJetTree->SetBranchStatus("jtPfCHM", 1);
            fJetTree->SetBranchStatus("jtPfCEM", 1);
            fJetTree->SetBranchStatus("jtPfNHM", 1);
            fJetTree->SetBranchStatus("jtPfNEM", 1);
            fJetTree->SetBranchStatus("jtPfMUM", 1);
            fJetTree->SetBranchAddress("jtPfNHF", &fRecoPfNHF);
            fJetTree->SetBranchAddress("jtPfNEF", &fRecoPfNEF);
            fJetTree->SetBranchAddress("jtPfCHF", &fRecoPfCHF);
            fJetTree->SetBranchAddress("jtPfMUF", &fRecoPfMUF);
            fJetTree->SetBranchAddress("jtPfCEF", &fRecoPfCEF);
            fJetTree->SetBranchAddress("jtPfCHM", &fRecoPfCHM);
            fJetTree->SetBranchAddress("jtPfCEM", &fRecoPfCEM);
            fJetTree->SetBranchAddress("jtPfNHM", &fRecoPfNHM);
            fJetTree->SetBranchAddress("jtPfNEM", &fRecoPfNEM);
            fJetTree->SetBranchAddress("jtPfMUM", &fRecoPfMUM);
        }

        // Gen jet quantities
        if (fIsMc)
        {
            fJetTree->SetBranchStatus("ngen", 1);
            fJetTree->SetBranchStatus("genpt", 1);
            fJetTree->SetBranchStatus("geneta", 1);
            fJetTree->SetBranchStatus("genphi", 1);
            fJetTree->SetBranchStatus("WTAgeneta", 1);
            fJetTree->SetBranchStatus("WTAgenphi", 1);
            fJetTree->SetBranchAddress("ngen", &fNGenJets);
            fJetTree->SetBranchAddress("genpt", &fGenJetPt);
            fJetTree->SetBranchAddress("geneta", &fGenJetEta);
            fJetTree->SetBranchAddress("genphi", &fGenJetPhi);
            fJetTree->SetBranchAddress("WTAgeneta", &fGenJetWTAEta);
            fJetTree->SetBranchAddress("WTAgenphi", &fGenJetWTAPhi);

            // Matching Jets
            fJetTree->SetBranchStatus("refpt", 1);
            fJetTree->SetBranchStatus("refparton_flavor", 1);
            fJetTree->SetBranchStatus("refparton_flavorForB", 1);
            fJetTree->SetBranchAddress("refpt", &fRefJetPt);
            fJetTree->SetBranchAddress("refparton_flavor", &fRefJetPartonFlavor);
            fJetTree->SetBranchAddress("refparton_flavorForB", &fRefJetPartonFlavorForB);

            if (!fIsSkim)
            {
                fJetTree->SetBranchStatus("refeta", 1);
                fJetTree->SetBranchStatus("refphi", 1);
                fJetTree->SetBranchAddress("refeta", &fRefJetEta);
                fJetTree->SetBranchAddress("refphi", &fRefJetPhi);
            }
        }

    }  // if ( fUsePartFlowJetBranch )

    // Track quantities
    if (fUseTrackBranch)
    {
        if (fIsAOD)
        {
            fTrkTree->SetBranchStatus("nTrk", 1);
            fTrkTree->SetBranchStatus("trkPt", 1);
            fTrkTree->SetBranchStatus("trkEta", 1);
            fTrkTree->SetBranchStatus("trkPhi", 1);
            fTrkTree->SetBranchStatus("trkPtError", 1);
            fTrkTree->SetBranchStatus("trkDxy1", 1);
            fTrkTree->SetBranchStatus("trkDxyError1", 1);
            fTrkTree->SetBranchStatus("trkDz1", 1);
            fTrkTree->SetBranchStatus("trkDzError1", 1);
            fTrkTree->SetBranchStatus("trkCharge", 1);
            fTrkTree->SetBranchStatus("highPurity", 1);

            fTrkTree->SetBranchAddress("nTrk", &fNTracks);
            fTrkTree->SetBranchAddress("trkPt", &fTrackPtArray);
            fTrkTree->SetBranchAddress("trkEta", &fTrackEtaArray);
            fTrkTree->SetBranchAddress("trkPhi", &fTrackPhiArray);
            fTrkTree->SetBranchAddress("trkPtError", &fTrackPtErrArray);
            fTrkTree->SetBranchAddress("trkDxy1", &fTrackDcaXYArray);
            fTrkTree->SetBranchAddress("trkDxyError1", &fTrackDcaXYErrArray);
            fTrkTree->SetBranchAddress("trkDz1", &fTrackDcaZArray);
            fTrkTree->SetBranchAddress("trkDzError1", &fTrackDcaZErrArray);
            fTrkTree->SetBranchAddress("highPurity", &fTrackHighPurityArray);
            fTrkTree->SetBranchAddress("trkCharge", &fTrackChargeArray);
            if (fIs_PbPb)
            {
                fTrkTree->SetBranchStatus("trkChi2", 1);
                fTrkTree->SetBranchStatus("trkNdof", 1);
                fTrkTree->SetBranchStatus("trkNHit", 1);
                fTrkTree->SetBranchStatus("trkNlayer", 1);
                fTrkTree->SetBranchStatus("pfEcal", 1);
                fTrkTree->SetBranchStatus("pfHcal", 1);
                fTrkTree->SetBranchStatus("trkMVA", 1);
                fTrkTree->SetBranchStatus("trkAlgo", 1);
                fTrkTree->SetBranchAddress("trkChi2", &fTrackChi2Array);
                fTrkTree->SetBranchAddress("trkNdof", &fTrackNDOFArray);
                fTrkTree->SetBranchAddress("trkNHit", &fTrackNHitsArray);
                fTrkTree->SetBranchAddress("trkNlayer", &fTrackNLayersArray);
                fTrkTree->SetBranchAddress("pfEcal", &fTrackPartFlowEcalArray);
                fTrkTree->SetBranchAddress("pfHcal", &fTrackPartFlowHcalArray);
                fTrkTree->SetBranchAddress("trkMVA", &fTrackMVAArray);
                fTrkTree->SetBranchAddress("trkAlgo", &fTrackAlgoArray);
            }
        }
        if (fIsMiniAOD)
        {
            fTrkTree->SetBranchStatus("nTrk", 1);
            fTrkTree->SetBranchStatus("trkPt", 1);
            fTrkTree->SetBranchStatus("trkEta", 1);
            fTrkTree->SetBranchStatus("trkPhi", 1);
            fTrkTree->SetBranchStatus("trkPtError", 1);
            fTrkTree->SetBranchStatus("trkDxyFirstVtx", 1);
            fTrkTree->SetBranchStatus("trkDxyErrFirstVtx", 1);
            fTrkTree->SetBranchStatus("trkDzFirstVtx", 1);
            fTrkTree->SetBranchStatus("trkDzErrFirstVtx", 1);
            fTrkTree->SetBranchStatus("highPurity", 1);
            fTrkTree->SetBranchStatus("trkCharge", 1);

            fTrkTree->SetBranchAddress("nTrk", &fNTracks);
            fTrkTree->SetBranchAddress("trkPt", &fTrackPtVec);
            fTrkTree->SetBranchAddress("trkEta", &fTrackEtaVec);
            fTrkTree->SetBranchAddress("trkPhi", &fTrackPhiVec);
            fTrkTree->SetBranchAddress("trkPtError", &fTrackPtErrVec);
            fTrkTree->SetBranchAddress("trkDxyFirstVtx", &fTrackDcaXYVec);
            fTrkTree->SetBranchAddress("trkDxyErrFirstVtx", &fTrackDcaXYErrVec);
            fTrkTree->SetBranchAddress("trkDzFirstVtx", &fTrackDcaZVec);
            fTrkTree->SetBranchAddress("trkDzErrFirstVtx", &fTrackDcaZErrVec);
            fTrkTree->SetBranchAddress("highPurity", &fTrackHighPurityVec);
            fTrkTree->SetBranchAddress("trkCharge", &fTrackChargeVec);

            if (fIs_PbPb)
            {
                fTrkTree->SetBranchStatus("trkNormChi2", 1);
                fTrkTree->SetBranchStatus("trkNHits", 1);
                fTrkTree->SetBranchStatus("trkNLayers", 1);
                fTrkTree->SetBranchStatus("pfEcal", 1);
                fTrkTree->SetBranchStatus("pfHcal", 1);
                fTrkTree->SetBranchStatus("trkAlgo", 1);
                fTrkTree->SetBranchAddress("trkNormChi2", &fTrackChi2Vec);
                fTrkTree->SetBranchAddress("trkNHits", &fTrackNHitsVec);
                fTrkTree->SetBranchAddress("trkNLayers", &fTrackNLayersVec);
                fTrkTree->SetBranchAddress("pfEcal", &fTrackPartFlowEcalVec);
                fTrkTree->SetBranchAddress("pfHcal", &fTrackPartFlowHcalVec);
            }
        }

    }  // if ( fUseTrackBranch )

    // Primary vertices, from the MiniAOD track tree
    if (fUseVertexCount)
    {
        if (!fUseTrackBranch || !fIsMiniAOD)
        {
            std::cerr << "ForestReader: useVertexCount() needs the MiniAOD track tree (useTrackBranch). Terminating." << std::endl;
            exit(1);
        }
        fTrkTree->SetBranchStatus("isFakeVtx", 1);
        fTrkTree->SetBranchAddress("isFakeVtx", &fVertexIsFakeVec);
    }

    // Gen particle quantities
    if (fIsMc && fUseGenTrackBranch)
    {
        fGenTrkTree->SetBranchStatus("pt", 1);
        fGenTrkTree->SetBranchStatus("eta", 1);
        fGenTrkTree->SetBranchStatus("phi", 1);
        fGenTrkTree->SetBranchStatus("chg", 1);
        fGenTrkTree->SetBranchStatus("pdg", 1);
        fGenTrkTree->SetBranchStatus("sube", 1);

        fGenTrkTree->SetBranchAddress("pt", &fGenTrackPt);
        fGenTrkTree->SetBranchAddress("eta", &fGenTrackEta);
        fGenTrkTree->SetBranchAddress("phi", &fGenTrackPhi);
        fGenTrkTree->SetBranchAddress("chg", &fGenTrackCharge);
        fGenTrkTree->SetBranchAddress("pdg", &fGenTrackPid);
        fGenTrkTree->SetBranchAddress("sube", &fGenTrackSube);
    }
}

//_________________
void ForestReader::report()
{
    std::ostringstream report;
    report << std::boolalpha;

    report << "\n===========ForestReader::Reporting Reader Setup===============\n";
    report << "Colliding System             :\t " << fCollidingSystem << "\n";
    report << "Is Monte Carlo               :\t " << fIsMc << "\n";
    report << "Is AOD                       :\t " << fIsAOD << "\n";
    report << "Is MiniAOD                   :\t " << fIsMiniAOD << "\n";
    report << "Use HLT Triggers             :\t " << fUseHltBranch << "\n";

    if (fUseHltBranch)
    {
        for (size_t i = 0; i < fTriggers.size(); ++i) report << "\tTrigger " << i + 1 << "           :\t " << fTriggers[i] << "\n";
    }

    report << "Use Skimming Branch          :\t " << fUseSkimmingBranch << "\n";
    if (fUseSkimmingBranch)
    {
        for (size_t i = 0; i < fFilters.size(); ++i) report << "\tFilter " << i + 1 << "             :\t " << fFilters[i] << "\n";
    }

    report << "Use Jet Branch               :\t " << fUseJets << "\n";
    report << "Jet Collection Name          :\t " << fJetCollection << "\n";
    report << "Use Track Branch             :\t " << fUseTrackBranch << "\n";
    report << "Count Primary Vertices       :\t " << fUseVertexCount << "\n";
    report << "Use Gen Tracks               :\t " << fUseGenTrackBranch << "\n";

    if (!fJECFiles.empty())
    {
        for (int j = 0; j < fJECFiles.size() - 1; ++j)
        {
            report << "JEC File Name                :\t " << fJECFiles[j] << "\n";
        }
        report << "JEC Jet Area                 :\t " << Form("jtarea branch (constant %g if the branch is missing)", fDefaultJetArea) << "\n";
        report << "JEC Rho                      :\t "
               << (fUseRhoTree ? TString("ggHiNtuplizer/EventTree rho") : TString(Form("constant %g GeV", fDefaultRho))) << "\n";
    }

    if (!fIsMc)
    {
        if (fJECFiles.size() > 1) report << "JEC Residuals               :\t " << fJECFiles[fJECFiles.size() - 1] << "\n";

        report << "Apply JEU                    :\t " << fDoJEU << "\n";
        if (fDoJEU)
        {
            report << "JEU Uncertainty Type         :\t " << fJEUType << "\n";
            if (!fJEUFiles.empty()) report << "JEU File                     :\t " << fJEUFiles[0] << "\n";
        }
    }

    report << "Apply Jet Pt Smearing        :\t " << fDoJetPtSmearing << "\n";
    if (fDoJetPtSmearing) report << "Jet Pt Smearing Type         :\t " << fSmearType << "\n";

    report << "Apply Jet ID                 :\t " << fUseJetID << "\n";
    if (fUseJetID) report << "Jet ID Type                  :\t " << fJetIDType << "\n";

    std::cout << report.str() << std::endl;
}

//_________________
bool ForestReader::readEvent()
{
    if (fIsMc)
    {
        fRecoJet2GenJetId.clear();
        fGenJet2RecoJet.clear();
    }

    // Or one can call the clearVariables() function (will take more time)

    if (fEventsProcessed >= fEvents2Read)
    {
        std::cerr << "ForestReader::readEvent() out of entry numbers\n";
        fReaderStatus = 2;  // End of input stream
    }

    const Long64_t i = fEventsProcessed++;
    if (fReaderStatus == 2) return kFALSE;
    // The rest of a file that could not be read: skipped without reading.
    if (i < fSkipUntil) return kFALSE;
    while (i >= fFileOffsets[fCurrentFile + 1]) ++fCurrentFile;
    const Long64_t local = i - fFileOffsets[fCurrentFile];
    if (readAllTrees(fCurrentFile, local)) return kTRUE;
    fSkipUntil = fFileOffsets[fCurrentFile + 1];
    fEntriesSkipped += fSkipUntil - i;
    ++fFilesSkipped;
    std::cerr << "ForestReader SKIPPED FILE " << fEventTree->GetListOfFiles()->At(fCurrentFile)->GetTitle() << ": entries " << local << "-"
              << fSkipUntil - fFileOffsets[fCurrentFile] - 1 << " of the file not read" << std::endl;
    return kFALSE;
    // if (fEventsProcessed - 1 == 25794)
    // std::cout << "Events processed: " << fEventsProcessed - 1 << std::endl;
}

Bool_t ForestReader::readAllTrees(Int_t file, Long64_t local)
{
    // Each chain reads through its own file offsets: a chain that cannot open a file counts it as
    // empty and shifts every later file, so one common entry number could give another event's jets.
    // GetEntry returns 0 if the entry or its file cannot be loaded and -1 on an I/O error.
    for (TChain* chain : fChains)
        if (chain->GetEntry(chain->GetTreeOffset()[file] + local) <= 0 || chain->GetTreeNumber() != file) return kFALSE;
    return kTRUE;
}

void ForestReader::setupFileOffsets()
{
    // readEvent() needs every chain's file offsets, which GetEntries() does not fill; loading the
    // last entry does.
    fChains.clear();
    for (TChain* chain : {fEventTree, fHltTree, fSkimTree, fJetTree, fTrkTree, fGenTrkTree, fRhoTree})
        if (chain) fChains.push_back(chain);
    for (TChain* chain : fChains)
        if (chain->GetEntries() > 0) chain->LoadTree(chain->GetEntries() - 1);
    const Int_t nFiles = fEventTree->GetNtrees();
    fFileOffsets.assign(fEventTree->GetTreeOffset(), fEventTree->GetTreeOffset() + nFiles + 1);
    for (TChain* chain : fChains)
    {
        Bool_t same = (chain->GetNtrees() == nFiles);
        for (Int_t k = 0; same && k <= nFiles; ++k) same = (chain->GetTreeOffset()[k] == fFileOffsets[k]);
        if (!same)
        {
            std::cerr << "ForestReader::setupFileOffsets(): " << chain->GetName() << " splits its entries over the files differently from " << fEventTree->GetName()
                      << ". Terminating." << std::endl;
            exit(1);
        }
    }
}

Bool_t ForestReader::treesInStep(TFile* f) const
{
    // Every chained tree must be in the file with as many entries as HiTree.
    TTree* evt = (TTree*)f->Get("hiEvtAnalyzer/HiTree");
    if (!evt)
    {
        std::cerr << "Skipping " << f->GetName() << ": no hiEvtAnalyzer/HiTree" << std::endl;
        return kFALSE;
    }
    std::vector<TString> trees;
    if (fUseHltBranch) trees.push_back("hltanalysis/HltTree");
    if (fUseSkimmingBranch) trees.push_back("skimanalysis/HltTree");
    if (fUseJets) trees.push_back(Form("%s/t", fJetCollection.Data()));
    if (fUseTrackBranch) trees.push_back(TString(fTrackTreeName) + "/trackTree");
    if (fIsMc && fUseGenTrackBranch) trees.push_back("HiGenParticleAna/hi");
    if (fUseRhoTree) trees.push_back("ggHiNtuplizer/EventTree");
    for (const TString& path : trees)
    {
        TTree* t = (TTree*)f->Get(path);
        if (!t || t->GetEntries() != evt->GetEntries())
        {
            std::cerr << "Skipping " << f->GetName() << ": " << path
                      << (t ? TString(Form(" has %lld entries, HiTree %lld", t->GetEntries(), evt->GetEntries())) : TString(" missing")) << std::endl;
            return kFALSE;
        }
    }
    return kTRUE;
}

//_________________
Event* ForestReader::returnEvent()
{
    // std::cout << "ForestReader::returnEvent" << std::endl;

    if (!readEvent()) return nullptr;

    Int_t nBadJets{0};

    // if (fFixJetArrays)
    // {
    //     fixIndices();
    // }
    fEvent = new Event();
    fEvent->setEventNumber(fEventsProcessed + 1);

    fEvent->setRunId(fRunId);
    fEvent->setEventId(fEventId);
    fEvent->setLumi(fLumi);
    fEvent->setVz(fVertexZ);
    fEvent->setHiHFPlus(fHiHFPlus);
    fEvent->setHiHFMinus(fHiHFMinus);
    if (fIsMc)
    {
        fEvent->setPtHat(fPtHat);
        fEvent->setPtHatWeight(fPtHatWeight);
    }
    if (fHiBin < 0)
    {
        fHiBin = 180;
    }
    if (fIs_OO)
    {
        int iHiBin = getHiBin(fHiHFPF, fHiHFPFBins);
        fHiBin = iHiBin;
        if (fIsMc)
        {
            fEvent->setImpactPara(fImpactParameter);
        }
    }
    fEvent->setHiHFPF(fHiHFPF);
    fEvent->setHiBin(fHiBin);
    fEvent->setHiBinShifted(fHiBin + fHiBinShift);
    // Fill HLT branch
    if (fUseHltBranch)
    {
        std::vector<std::pair<std::string, Int_t>> iTriggerPairs;
        iTriggerPairs.clear();
        for (size_t i = 0; i < fTriggers.size(); i++)
        {
            iTriggerPairs.push_back(std::make_pair(fTriggers[i], fTriggerPointers[i]));
        }
        fEvent->setTriggerNameAndValue(iTriggerPairs);
    }

    // Fill skimming branch
    if (fUseSkimmingBranch)
    {
        std::vector<std::pair<std::string, Int_t>> iFilterPairs;
        iFilterPairs.clear();
        for (size_t i = 0; i < fFilters.size(); i++)
        {
            iFilterPairs.push_back(std::make_pair(fFilters[i], fFilterPointers[i]));
        }
        fEvent->setSkimFilterNameAndValue(iFilterPairs);
    }
    // if (fEventCut && !fEventCut->pass(fEvent))
    // {
    //     delete fEvent;
    //     fEvent = nullptr;
    //     return fEvent;
    // }
    // Create particle flow jet instances
    if (fUseJets)
    {
        // Loop over generated jets
        if (fIsMc && !fEvent->isGenJetCollectionFilled())
        {
            // std::cout << "Gen Jets for New Event " << std::endl;
            for (Int_t iGenJet{0}; iGenJet < fNGenJets; iGenJet++)
            {
                GenJet* jet = new GenJet{};

                jet->setPt(fGenJetPt[iGenJet]);
                jet->setEta(fGenJetEta[iGenJet]);
                jet->setPhi(fGenJetPhi[iGenJet]);
                jet->setWTAEta(fGenJetWTAEta[iGenJet]);
                jet->setWTAPhi(fGenJetWTAPhi[iGenJet]);
                jet->setPtWeight(jetPtWeight(fIsMc, fCollidingSystem.Data(), fYearOfDataTaking, fCollidingEnergyGeV, fGenJetPt[iGenJet]));

                if (fJetCut && !fJetCut->pass(jet))
                {
                    delete jet;
                    continue;
                }
                // std::cout << "Gen Pt : " << fGenJetPt[iGenJet] << " Gen Eta : " << fGenJetEta[iGenJet] << " Gen Phi : " << fGenJetPhi[iGenJet] << std::endl;
                fEvent->genJetCollection()->push_back(jet);

            }  // for (Int_t iGenJet{0}; iGenJet<fNPFGenJets; iGenJet++)

            // Projection from filling the collection several times
            fEvent->setGenJetCollectionIsFilled();
        }  // if ( fIsMc )

        // Loop over reconstructed jets

        for (Int_t iJet{0}; iJet < fNRecoJets; iJet++)
        {
            // Create a new jet instance
            RecoJet* jet = new RecoJet{};

            if (fIsMc && fUseMatchedJets)
            {
                // Count number  of reconstructed jets
                // with pT > pThat of the event (wrong )
                if (fRefJetPt[iJet] < 0)
                {
                    delete jet;
                    continue;
                }
                // Add index of the matched GenJet
                // jet->setGenJetId(fRecoJet2GenJetId.at(iJet));
            }  // if ( fIsMc )

            // Reco
            if (fUseJetID)
            {
                Bool_t iJetID;
                if (fJetIDType == 1)
                {
                    iJetID = JetIDType1(fRecoJetTrackMax[iJet], fRawJetPt[iJet]);
                }
                else if (fJetIDType == 2)
                {
                    iJetID = JetIDType2(fRecoPfNHF[iJet], fRecoPfNEF[iJet], fRecoPfCHF[iJet], fRecoPfMUF[iJet], fRecoPfCEF[iJet], fRecoPfCHM[iJet], fRecoPfCEM[iJet],
                                        fRecoPfNHM[iJet], fRecoPfNEM[iJet], fRecoPfMUM[iJet], fRecoJetEta[iJet]);
                }
                else
                {
                    std::cerr << "JetID Type is either 1 or 2. Given Jet ID Type number is neither of them" << std::endl;
                }
                jet->setJetID(iJetID);
            }
            // std::cout << "New Reco Jet" << std::endl;
            // std::cout << " Raw Pt : " << fRawJetPt[iJet] << std::endl;
            jet->setPt(fRawJetPt[iJet]);
            jet->setEta(fRecoJetEta[iJet]);
            jet->setPhi(fRecoJetPhi[iJet]);
            jet->setWTAEta(fRecoJetWTAEta[iJet]);
            jet->setWTAPhi(fRecoJetWTAPhi[iJet]);
            double pTcorr = 0.0;
            if (fJEC)
            {
                fJEC->SetJetPT(fRawJetPt[iJet]);
                fJEC->SetJetEta(fRecoJetEta[iJet]);
                fJEC->SetJetPhi(fRecoJetPhi[iJet]);
                // L1FastJet needs the jet area and rho; levels that do not use them (L2Relative, residuals) ignore them
                fJEC->SetJetArea(fHasJetArea ? fRecoJetArea[iJet] : fDefaultJetArea);
                fJEC->SetRho(fUseRhoTree ? fRho : fDefaultRho);
                pTcorr = fJEC->GetCorrectedPT();
                if (fApplyJetJESCorrections)
                {
                    pTcorr = pTcorr * JetJESCorrections(pTcorr);
                }
            }
            else
            {  // If no JEC available
                pTcorr = fRawJetPt[iJet];
            }
            if (fIsMc && fDoJetPtSmearing)
            {
                if (fRefJetPt[iJet] > 0)
                {
                    pTcorr = pTcorr * jetPtSmering(fRefJetPt[iJet], fRecoJetEta[iJet], fDoJetPtSmearing);
                }
            }
            if (fJEUType > 0 && !fIsMc && fJEU)
            {
                fJEU->SetJetPT(pTcorr);
                fJEU->SetJetEta(fRecoJetEta[iJet]);
                fJEU->SetJetPhi(fRecoJetPhi[iJet]);
                if (fJEUType > 0)
                {
                    pTcorr *= (1. + fJEU->GetUncertainty().first);
                    // std::cout << "JEU Up correction: " << fJEU->GetUncertainty().first << std::endl;
                }
                else
                {
                    pTcorr *= (1. - fJEU->GetUncertainty().second);
                    // std::cout << "JEU Down correction: " << fJEU->GetUncertainty().second << std::endl;
                }
            }
            jet->setPtJECCorr(pTcorr);

            if (fIsMc)
            {
                jet->setRefJetPt(fRefJetPt[iJet]);
                // std::cout << " New Ref Jet" << std::endl;
                // std::cout << "Ref Pt : " << fRefJetPt[iJet] << " Corrected Pt : " << pTcorr << std::endl;
                for (Int_t iGenJet{0}; iGenJet < fNGenJets; iGenJet++)
                {
                    if (fabs(fRefJetPt[iJet] - fGenJetPt[iGenJet]) < 1e-6)
                    {
                        // std::cout << "Gen Pt : " << fGenJetPt[iGenJet] << std::endl;
                        // std::cout << "Gen Eta : " << fGenJetEta[iGenJet] << " Gen Phi : " << fGenJetPhi[iGenJet] << std::endl;
                        jet->setRefJetEta(fGenJetEta[iGenJet]);
                        jet->setRefJetPhi(fGenJetPhi[iGenJet]);
                    }
                }

                jet->setJetPartonFlavor(fRefJetPartonFlavor[iJet]);
                jet->setJetPartonFlavorForB(fRefJetPartonFlavorForB[iJet]);
            }
            else
            {
                jet->setRefJetPt(-1);
                jet->setRefJetEta(-99);
                jet->setRefJetPhi(-99);
                jet->setJetPartonFlavor(-99);
                jet->setJetPartonFlavorForB(-99);
            }

            // Check front-loaded cut
            if (fJetCut && !fJetCut->pass(jet))
            {
                delete jet;
                continue;
            }

            fEvent->recoJetCollection()->push_back(jet);
        }
    }

    if (fUseGenTrackBranch && fIsMc)
    {
        Int_t iGenMult = 0;
        for (Int_t iGenTrack{0}; iGenTrack < fGenTrackPt->size(); iGenTrack++)
        {
            GenTrack* track = new GenTrack{};
            track->setTrackPt(fGenTrackPt->at(iGenTrack));
            track->setTrackEta(fGenTrackEta->at(iGenTrack));
            track->setTrackPhi(fGenTrackPhi->at(iGenTrack));
            track->setTrackChg(fGenTrackCharge->at(iGenTrack));
            track->setTrackPDGID(fGenTrackPid->at(iGenTrack));
            track->setTrackSube(fGenTrackSube->at(iGenTrack));

            if (fTrackCut && !fTrackCut->GenPass(track))
            {
                delete track;
                continue;
            }
            iGenMult++;
            fEvent->genTrackCollection()->push_back(track);
        }
        fEvent->setGenMultiplicity(iGenMult);
    }

    if (fUseTrackBranch)
    {
        Int_t iRecoMult = 0;
        if (fIsAOD)
        {
            for (Int_t iTrack{0}; iTrack < fNTracks; iTrack++)
            {
                Track* track = new Track{};
                track->setTrackPt(fTrackPtArray[iTrack]);
                track->setTrackPtErr(fTrackPtErrArray[iTrack]);
                track->setTrackEta(fTrackEtaArray[iTrack]);
                track->setTrackPhi(fTrackPhiArray[iTrack]);
                track->setTrackChg(fTrackChargeArray[iTrack]);
                track->setTrackDxy(fTrackDcaXYArray[iTrack]);
                track->setTrackDxyErr(fTrackDcaXYErrArray[iTrack]);
                track->setTrackDz(fTrackDcaZArray[iTrack]);
                track->setTrackDzErr(fTrackDcaZErrArray[iTrack]);
                track->setTrackHighPurity(fTrackHighPurityArray[iTrack]);
                if (fIs_PbPb)
                {
                    track->setTrackChi2(fTrackChi2Array[iTrack]);
                    track->setTrackNHits(fTrackNHitsArray[iTrack]);
                    track->setTrackpfEcal(fTrackPartFlowEcalArray[iTrack]);
                    track->setTrackpfHcal(fTrackPartFlowHcalArray[iTrack]);
                    track->setTrackNLayers(fTrackNLayersArray[iTrack]);
                    track->setTrackAlgo(fTrackAlgoArray[iTrack]);
                    track->setTrackMVA(fTrackMVAArray[iTrack]);
                    track->setTrackNDOF(fTrackNDOFArray[iTrack]);
                }
                if (fTrackCut && !fTrackCut->RecoPass(track))
                {
                    delete track;
                    continue;
                }
                iRecoMult++;
                fEvent->trackCollection()->push_back(track);
            }
        }
        if (fIsMiniAOD)
        {
            for (Int_t iTrack{0}; iTrack < fTrackPtVec->size(); iTrack++)
            {
                Track* track = new Track{};
                track->setTrackPt(fTrackPtVec->at(iTrack));
                track->setTrackEta(fTrackEtaVec->at(iTrack));
                track->setTrackPhi(fTrackPhiVec->at(iTrack));
                track->setTrackChg(fTrackChargeVec->at(iTrack));
                if (fCollSysType == ForestReader::CollidingSystemType::pPb) track->setTrackHighPurity(fTrackHighPurityVec->at(iTrack));
                track->setTrackDxy(fTrackDcaXYVec->at(iTrack));
                track->setTrackDxyErr(fTrackDcaXYErrVec->at(iTrack));
                track->setTrackDz(fTrackDcaZVec->at(iTrack));
                track->setTrackDzErr(fTrackDcaZErrVec->at(iTrack));
                track->setTrackPtErr(fTrackPtErrVec->at(iTrack));
                if (fIs_PbPb)
                {
                    track->setTrackChi2(fTrackChi2Vec->at(iTrack));
                    track->setTrackpfEcal(fTrackPartFlowEcalVec->at(iTrack));
                    track->setTrackpfHcal(fTrackPartFlowHcalVec->at(iTrack));
                    track->setTrackNHits(fTrackNHitsVec->at(iTrack));
                    track->setTrackNLayers(fTrackNLayersVec->at(iTrack));
                }
                if (fTrackCut && !fTrackCut->RecoPass(track))
                {
                    delete track;
                    continue;
                }
                iRecoMult++;

                fEvent->trackCollection()->push_back(track);
            }
        }
        fEvent->setMultiplicity(iRecoMult);
    }

    // Number of reconstructed primary vertices without the fake (beam-spot) one; the size of isFakeVtx is nVtx
    if (fUseVertexCount)
    {
        Int_t nGoodVertices = 0;
        for (const bool isFake : *fVertexIsFakeVec)
            if (!isFake) ++nGoodVertices;
        fEvent->setNVertices(nGoodVertices);
    }

    if (fIs_OO && fIsSkim)
    {
        fEvent->setMultiplicity(fNtrkOff);
        fEvent->setCorrectedNtrkoff(fGenNtrkOff);
        fEvent->setSubEventMultiplicity(fSubEventMultiplicity);
        fEvent->setPYTHIAMultiplicity(fPYTHIAMultiplicity);
        fEvent->setGenMultiplicity(fGenMultiplicity);
    }
    if (fEvent && !fEventCut->pass(fEvent))
    {
        delete fEvent;
        fEvent = nullptr;
    }
    return fEvent;
}
