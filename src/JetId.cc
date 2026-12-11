/**
 * @file JetId.cc
 * @brief Jet identification of a reconstructed forest jet
 */

#include "../interface/JetId.h"

// C++ headers
#include <cmath>
#include <stdexcept>
#include <string>

//_________________
JetId::JetId(const ForestConfig::System system, const int type) : fSystem{system}, fType{type}
{
    if (type != 1 && type != 2) throw std::invalid_argument("JetId: type must be 1 or 2, got " + std::to_string(type));
}

//_________________
bool JetId::pass(const JetTreeData& jets, const int i) const
{
    if (fType == 1) return passTrackMax(jets.trackMax[i], jets.rawPt[i]);
    return passPF(jets.pfNHF[i], jets.pfNEF[i], jets.pfCHF[i], jets.pfMUF[i], jets.pfCEF[i], jets.pfCHM[i], jets.pfCEM[i], jets.pfNHM[i], jets.pfNEM[i], jets.pfMUM[i],
                  jets.eta[i]);
}

//_________________
bool JetId::passTrackMax(const float& trackMax, const float& rawPt)
{
    bool jetID = true;
    if (trackMax / rawPt < 0.01 || trackMax / rawPt > 0.98)
    {
        jetID = false;
    }
    return jetID;
}

//_________________
bool JetId::passPF(const float& NHF, const float& NEF, const float& CHF, const float& MUF, const float& CEF, const int& CHM, const int& CEM, const int& NHM,
                   const int& NEM, const int& MUM, const float& eta) const
{
    bool jetID = true;
    const int chargedMult = CHM + CEM + MUM;
    const int neutralMult = NHM + NEM;
    const int nConst = chargedMult + neutralMult;
    const float chemFracCut = 0.9;  // Magic Number provided by the JetMET group
    const float nhFracCut = 0.9;    // Magic Number provided by the JetMET group
    if (fSystem != ForestConfig::System::OO)
    {
        if (fabs(eta) <= 2.7)
        {
            if (NHF >= nhFracCut || NEF >= nhFracCut || nConst <= 1 || MUF >= 0.8)
            {
                jetID = false;
            }
            if (fabs(eta) <= 2.4)
            {
                if (CHF <= 0. || chargedMult <= 0 || CEF >= chemFracCut)
                {
                    jetID = false;
                }
            }
        }
        else if (fabs(eta) > 2.7 && fabs(eta) <= 3.0)
        {
            if (NEF <= 0.01 || NEF >= 0.98 || neutralMult <= 2)
            {
                jetID = false;
            }
        }
        else if (fabs(eta) > 3.0)
        {
            if (NEF >= 0.9 || neutralMult <= 10)
            {
                jetID = false;
            }
        }
    }
    else
    {
        if (CHF <= 0.01 || CHF >= 0.99) jetID = false;
        if (NHF >= 0.99) jetID = false;
        if (NEF >= 0.99) jetID = false;
        if (CHM <= 0) jetID = false;
    }
    return jetID;
}
