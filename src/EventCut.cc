/**
 * @file EventCut.cc
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Example of the event cut
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

// Jet analysis headers
#include "../interface/EventCut.h"

ClassImp(EventCut);

//________________
void EventCut::report()
{
    TString report = "\n==============EventCut::Reporting Event Selections in Reader================\n";
    report += TString::Format("VertexZ         :\t %f <= VertexZ <= %f\n", fVz[0], fVz[1]);
    report += TString::Format("HiBin           :\t %d <= HiBin <= %d\n", fHiBin[0], fHiBin[1]);
    report += TString::Format("Multiplicity    :\t %d <= Multiplicity <= %d\n", fMultiplicity[0], fMultiplicity[1]);
    report += TString::Format("pThat           :\t %f < pThat <= %f (events without pThat pass)\n", fPtHat[0], fPtHat[1]);
    report += TString::Format("pThat weight    :\t %f <= weight <= %f (events without pThat pass)\n", fPtHatWeight[0], fPtHatWeight[1]);
    report += TString::Format("Centrality      :\t %f <= centrality <= %f\n", fCentVal[0], fCentVal[1]);
    report += TString::Format("Lumi            :\t %u <= lumi <= %u\n", fLumi[0], fLumi[1]);
    if (fUseNVerticesCut) report += TString::Format("NVertices       :\t %d <= non-fake primary vertices <= %d\n", fNVertices[0], fNVertices[1]);

    std::cout << report.Data() << std::endl;
}

//________________
bool EventCut::pass(const Event& event)
{
    if (fVerbose)
    {
        std::cout << "\n----- Event cut -----\n";
    }

    const bool goodVz = (fVz[0] <= event.vz()) && (event.vz() <= fVz[1]);
    if (fVerbose)
    {
        std::cout << Form("vz        : %5.2f <= %5.2f < %5.2f \t %s \n", fVz[0], event.vz(), fVz[1], (goodVz) ? "true" : "false");
    }

    const bool goodHiBin = (fHiBin[0] <= event.hiBin()) && (event.hiBin() <= fHiBin[1]);
    if (fVerbose)
    {
        std::cout << Form("hiBin        : %d <= %d <= %d \t %s \n", fHiBin[0], event.hiBin(), fHiBin[1], (goodHiBin) ? "true" : "false");
    }

    const bool goodHiBinShifted = (fHiBin[0] <= event.hiBinWithShift()) && (event.hiBinWithShift() <= fHiBin[1]);
    if (fVerbose)
    {
        std::cout << Form("hiBin With Shift        : %d <= %d <= %d \t %s \n", fHiBin[0], event.hiBinWithShift(), fHiBin[1], (goodHiBinShifted) ? "true" : "false");
    }

    const bool goodPtHat = ((fPtHat[0] < event.ptHat()) && (event.ptHat() <= fPtHat[1])) || (event.ptHat() < 0);

    if (fVerbose)
    {
        std::cout << Form("ptHat        : %9.2f <= %9.2f < %9.2f or ptHat < 0 \t %s \n", fPtHat[0], event.ptHat(), fPtHat[1], (goodPtHat) ? "true" : "false");
    }

    // pT-hat weight, like pT hat: only for events with a pT hat (MC)
    const bool goodPtHatWeight = ((fPtHatWeight[0] <= event.ptHatWeight()) && (event.ptHatWeight() <= fPtHatWeight[1])) || (event.ptHat() < 0);
    if (fVerbose)
    {
        std::cout << Form("ptHat weight : %g <= %g <= %g or ptHat < 0 \t %s \n", fPtHatWeight[0], event.ptHatWeight(), fPtHatWeight[1],
                          (goodPtHatWeight) ? "true" : "false");
    }

    const double centrality = event.centrality();
    const bool goodCentrality = (fCentVal[0] <= centrality) && (centrality <= fCentVal[1]);
    if (fVerbose)
    {
        std::cout << Form("centrality   : %5.2f <= %5.2f <= %5.2f \t %s \n", fCentVal[0], centrality, fCentVal[1], (goodCentrality) ? "true" : "false");
    }

    const bool goodLumi = (fLumi[0] <= event.lumi()) && (event.lumi() <= fLumi[1]);
    if (fVerbose)
    {
        std::cout << Form("lumi         : %u <= %u <= %u \t %s \n", fLumi[0], event.lumi(), fLumi[1], (goodLumi) ? "true" : "false");
    }

    const bool goodMultiplicity = (fMultiplicity[0] <= event.multiplicity()) && (event.multiplicity() <= fMultiplicity[1]);

    if (fVerbose)
    {
        std::cout << Form("multiplicty   : %i <= %i <= %i  \t %s \n", fMultiplicity[0], event.multiplicity(), fMultiplicity[1], (goodMultiplicity) ? "true" : "false");
    }

    // nVertices() is -1 when the vertices were not read; it then fails an active cut
    const bool goodNVertices = !fUseNVerticesCut || ((fNVertices[0] <= event.nVertices()) && (event.nVertices() <= fNVertices[1]));

    if (fVerbose && fUseNVerticesCut)
    {
        std::cout << Form("nVertices     : %i <= %i <= %i  \t %s \n", fNVertices[0], event.nVertices(), fNVertices[1], (goodNVertices) ? "true" : "false");
    }

    bool goodFilter = true;

    for (size_t i = 0; i < event.skimFilterNamesAndValues().size(); i++)
    {
        if (event.skimFilterNamesAndValues()[i].second == 0)
        {
            goodFilter = false;
            if (fVerbose)
            {
                std::cout << Form("Event filter failed: %s\n", event.skimFilterNamesAndValues()[i].first.c_str());
            }
            break;
        }
    }
    bool goodTrigger = true;
    for (size_t i = 0; i < event.triggerNamesAndValues().size(); i++)
    {
        if (event.triggerNamesAndValues()[i].second == 0)
        {
            goodTrigger = false;
            if (fVerbose)
            {
                std::cout << Form("Event trigger failed: %s\n", event.triggerNamesAndValues()[i].first.c_str());
            }
            break;
        }
    }

    bool passEvent = goodVz && goodHiBin && goodPtHat && goodPtHatWeight && goodCentrality && goodLumi && goodMultiplicity && goodNVertices && goodFilter &&
                     goodHiBinShifted && goodTrigger;
    (passEvent) ? fEventsPassed++ : fEventsFailed++;

    return passEvent;
}