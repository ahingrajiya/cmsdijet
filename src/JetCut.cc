/**
 * @file JetCut.cc
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Example of jet cut
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

// Jet analysis headers
#include "../interface/JetCut.h"

#include "../interface/GenJet.h"

// ROOT headers
#include "TMath.h"
#include "TString.h"

// C++ headers
#include <iostream>

ClassImp(JetCut);

//________________
void JetCut::report()
{
    TString report = "\n====================JetCut::Reporting Jet Selections in Reader=================\n";
    report += TString::Format("Jet Transverse Momentum (pT)              :\t %f <= Jet pT <= %f\n", fPt[0], fPt[1]);
    report += TString::Format("Jet Pseudorapidity (#eta)                 :\t %f <= Jet #eta <= %f\n", fEta[0], fEta[1]);
    std::cout << report.Data() << std::endl;
}

//________________
bool JetCut::pass(const RecoJet& jet)
{
    if (fVerbose)
    {
        std::cout << "\n----- Reco jet cut -----\n";
    }

    bool goodPt = (fPt[0] <= jet.pt() && jet.pt() <= fPt[1]);
    if (fVerbose)
    {
        std::cout << Form("pT raw : %5.2f <= %5.2f <= %5.2f \t %s \n", fPt[0], jet.pt(), fPt[1], (goodPt) ? "true" : "false");
    }

    bool goodEta = (fEta[0] <= jet.eta() && jet.eta() <= fEta[1]);
    if (fVerbose)
    {
        std::cout << Form("eta : %5.2f <= %5.2f <= %5.2f \t %s \n", fEta[0], jet.eta(), fEta[1], (goodEta) ? "true" : "false");
    }

    bool isGood = goodPt && goodEta;

    if (fVerbose)
    {
        std::cout << Form("good jet     : \t %s \n", (isGood) ? "true" : "false");
    }

    return isGood;
}

//________________
bool JetCut::pass(const GenJet& jet)
{
    if (fVerbose)
    {
        std::cout << "\n----- Gen jet cut -----\n";
    }

    bool goodPt = (fPt[0] <= jet.pt() && jet.pt() <= fPt[1]);
    if (fVerbose)
    {
        std::cout << Form("pT raw : %5.2f <= %5.2f <= %5.2f \t %s \n", fPt[0], jet.pt(), fPt[1], (goodPt) ? "true" : "false");
    }

    bool goodEta = (fEta[0] <= jet.eta() && jet.eta() <= fEta[1]);
    if (fVerbose)
    {
        std::cout << Form("eta : %5.2f <= %5.2f <= %5.2f \t %s \n", fEta[0], jet.eta(), fEta[1], (goodEta) ? "true" : "false");
    }

    bool isGood = goodPt && goodEta;

    if (fVerbose)
    {
        std::cout << Form("good jet     : \t %s \n", (isGood) ? "true" : "false");
    }

    return isGood;
}