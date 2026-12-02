
#if !(defined(__CINT__) || defined(__CLING__)) || defined(__ACLIC__)
#include <TSystem.h>

#include <iostream>

#include "../../Unfoilding/build/RooUnfoldBayes.h"
#include "../../Unfoilding/build/RooUnfoldResponse.h"
#endif

#include "../interface/Unfolding.h"

// gSystem->Load("../build/libJetAnalysis.so");
#include "../interface/Unfolding.h"

int main()
{
    Unfolding unfoldData;

    std::vector<double> xjBins = {0.0,  0.025, 0.05, 0.075, 0.1,  0.125, 0.15, 0.175, 0.2,  0.225, 0.25, 0.275, 0.3,  0.325,
                                  0.35, 0.375, 0.4,  0.425, 0.45, 0.475, 0.5,  0.525, 0.55, 0.575, 0.6,  0.625, 0.65, 0.675,
                                  0.7,  0.725, 0.75, 0.775, 0.8,  0.825, 0.85, 0.875, 0.9,  0.925, 0.95, 0.975, 1.0};

    // std::vector<double> multiplicityBins = {0.0, 20., 40., 80., 120.};
    std::vector<double> multiplicityBins = {0.0, 100.};
    std::vector<double> ptBins = {0.0, 20.0, 30.0, 40.0, 50.0, 60., 70., 80., 90., 100., 120., 140., 160., 200.};

    std::vector<double> ptBinspPb = {0.0, 20.0, 30.0, 40.0, 50.0, 70., 100., 200.};
    std::vector<double> centBins = {0.0, 20.0, 40.0, 80.0, 120.0, 160.0};
    std::vector<double> centBinsMC = {0.0, 160.0};

    unfoldData.setBins(ptBins, xjBins, multiplicityBins, multiplicityBins);
    unfoldData.initialize("/home/abhishek/analysis/pPb/Summed_Files/PYTHIA5360_L50SL20_Forest.root",
                          "/home/abhishek/analysis/pPb/Summed_Files/ppRef5360_L50SL20_NewJEC.root");
    unfoldData.outputFileName("ppRef_Data_Unfolded_10iter_Forest.root");
    unfoldData.setIterations(10);
    unfoldData.doValidation(false, false);
    unfoldData.performUnfolding();

    Unfolding unfoldOOData;
    // std::vector<double> centBins = {70.0, 150.0};

    unfoldOOData.setBins(ptBins, xjBins, centBins, centBins);
    // unfoldOOData.initialize("/home/abhishek/analysis/pPb/Summed_Files/PYTHIA_HIJING_NewPtBins.root", "/home/abhishek/analysis/pPb/Summed_Files/OOData_NewPtBins.root");
    unfoldOOData.initialize("/home/abhishek/analysis/pPb/Summed_Files/PYTHIA_HIJING_L50SL20_Forest.root", "/home/abhishek/analysis/pPb/Summed_Files/OOData_L50SL20.root");
    unfoldOOData.outputFileName("OO_ATLAS_CentBins_ATLAS_PtBins_Forest.root");
    unfoldOOData.setIterations(3);
    unfoldOOData.doValidation(false, false);
    unfoldOOData.performUnfolding();

    // OO data in the standard centrality classes, all unfolded with one centrality-integrated MC
    // response (PYTHIA+HIJING 0-80%, hiBin centBinsMC); the outputs are named by the data class.
    Unfolding unfoldOODataMCIntegrated;
    unfoldOODataMCIntegrated.setBins(ptBins, xjBins, centBinsMC, centBins);  // MC bins, then data bins
    unfoldOODataMCIntegrated.initialize("/home/abhishek/analysis/pPb/Summed_Files/PYTHIA_HIJING_L50SL20_Forest.root",
                                        "/home/abhishek/analysis/pPb/Summed_Files/OOData_L50SL20.root");
    unfoldOODataMCIntegrated.outputFileName("OO_ATLAS_CentBins_ATLAS_PtBins_Forest_MC0_80.root");
    unfoldOODataMCIntegrated.setIterations(3);
    unfoldOODataMCIntegrated.doValidation(false, false);
    unfoldOODataMCIntegrated.performUnfolding();

    Unfolding unfoldpPbData;

    std::vector<double> multiplicityBinspPb = {0.0, 400.};
    std::vector<double> hiHFBinspPb = {0.0, 1000.};
    // std::vector<double> hiHFBinspPb = {0.0, 20., 60., 1000.};

    unfoldpPbData.setBins(ptBinspPb, xjBins, hiHFBinspPb, hiHFBinspPb);
    unfoldpPbData.initialize("/home/abhishek/analysis/pPb/Summed_Files/PYTHIA_EPOS_Data_Unfolding_HiHF.root",
                             "/home/abhishek/analysis/pPb/Summed_Files/pPbMB_Data_Unfolding_HiHF.root");
    unfoldpPbData.outputFileName("pPb_MBData_Unfolded_InclusiveHiHF_3iter.root");
    unfoldpPbData.setIterations(3);
    unfoldpPbData.doValidation(false, false);
    // unfoldpPbData.performUnfolding();

    return 0;
}