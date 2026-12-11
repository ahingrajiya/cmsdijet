/**
 * @file Event.cc
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Internal event structure of the framework
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

// Jet analysis headers
#include "../interface/Event.h"

//________________
void Event::print() const
{
    std::cout << Form("-------------------------------------\n") << Form("runId: %u  eventId: %llu  lumi: %u  vz: %5.2f\n", fRunId, fEventId, fLumi, fVz)
              << Form("hiBin: %d  ptHat: %3.2f  ptHatWeight: %4.2f \n", hiBin(), fPtHat, fPtHatWeight) << Form("-------------------------------------\n");
}