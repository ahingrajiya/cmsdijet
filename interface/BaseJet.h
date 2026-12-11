/**
 * @file BaseJet.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Base class for jet description
 * @version 0.1
 * @date 2023-10-23
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef BaseJet_h
#define BaseJet_h

// ROOT headers
#include "TVector3.h"

//________________
/// @brief Kinematics shared by reconstructed and generated jets. A plain value type: an Event holds its jets by value
/// (std::vector<RecoJet>), so there is no TObject base and nothing virtual; do not delete a jet through a BaseJet pointer
class BaseJet
{
   public:
    //
    // Setters
    //

    /// @brief Set jet-matched generated jet transverse momentum
    void setPt(float pt) { fPt = pt; }
    /// @brief Set jet-matched generated jet eta
    void setEta(float eta) { fEta = eta; }
    /// @brief Set jet-matched generated jet phi
    void setPhi(float phi) { fPhi = phi; }
    /// @brief Set jet-matched generated jet WTA eta
    void setWTAEta(float eta) { fWTAEta = eta; }
    /// @brief Set jet-matched generated jet WTA phi
    void setWTAPhi(float phi) { fWTAPhi = phi; }

    //
    // Getters
    //

    /// @brief Transverse momentum
    float pt() const { return fPt; }
    /// @brief Pseudorapidity
    float eta() const { return fEta; }
    /// @brief Azimuthal angle
    float phi() const { return fPhi; }
    /// @brief Return reconstructed jet parameters
    TVector3 vec() const
    {
        TVector3 v;
        v.SetPtEtaPhi(fPt, fEta, fPhi);
        return v;
    }
    /// @brief Pseudorapidity of the WTA axis
    float WTAEta() const { return fWTAEta; }
    /// @brief Azimuthal angle of the WTA axis
    float WTAPhi() const { return fWTAPhi; }

   private:
    /// @brief  Transverse momentum
    float fPt{0};
    /// @brief Pseudorapidity
    float fEta{0};
    /// @brief Azimuthal angle
    float fPhi{0};
    /// @brief Pseudorapidity of the WTA axis
    float fWTAEta{0};
    /// @brief Azimuthal angle of the WTA axis
    float fWTAPhi{0};
};

#endif