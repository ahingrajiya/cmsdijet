/**
 * @file GenJet.cc
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Class describes jet from the MC level
 * @version 0.1
 * @date 2023-10-23
 *
 * @copyright Copyright (c) 2023
 *
 */

// JetAnalysis headers
#include "../interface/GenJet.h"

// ROOT headers
#include "TString.h"

// C++ headers
#include <iostream>

//________________
void GenJet::print() const
{
    // A generated jet has no flavor: the format asked for two values it was never given
    std::cout << "--  Generated jet info  --\n"
              << Form("pT: %5.2f  eta: %3.2f  phi: %3.2f  WTAeta: %3.2f  WTAphi: %3.2f\n", this->pt(), this->eta(), this->phi(), this->WTAEta(), this->WTAPhi());
}