/**
 * @file BaseTrack.h
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief Base class for track descriptions
 * @version 0.1
 * @date 2024-06-28
 *
 * @copyright Copyright (c) 2024
 *
 */

#ifndef BaseTrack_h
#define BaseTrack_h

// ROOT Headers
#include "TVector3.h"

/// @brief Kinematics shared by reconstructed and generated tracks. A plain value type: an Event holds its tracks by
/// value (std::vector<Track>), so there is no TObject base and nothing virtual; do not delete through a BaseTrack pointer
class BaseTrack
{
   public:
    ///
    /// Setters
    ///
    ///@brief  Set track transverse momentum
    void setTrackPt(float pt) { fTrkPt = pt; }
    ///@brief Set track pseudorapidity
    void setTrackEta(float eta) { fTrkEta = eta; }
    ///@brief Set track phi
    void setTrackPhi(float phi) { fTrkPhi = phi; }
    ///@brief Set Track Charge
    void setTrackChg(int chg) { fTrkChg = chg; }
    ///
    /// Getter
    ///
    ///@brief Transverse momentum
    float TrkPt() const { return fTrkPt; }
    ///@brief Pseudorapidity
    float TrkEta() const { return fTrkEta; }
    ///@brief Azimuthal Angle
    float TrkPhi() const { return fTrkPhi; }
    ///@brief Track Charge
    int TrkChg() const { return fTrkChg; }
    ///@brief Return three vectors of tracks
    TVector3 vec() const
    {
        TVector3 v;
        v.SetPtEtaPhi(fTrkPt, fTrkEta, fTrkPhi);
        return v;
    }

   private:
    ///@brief  Track  Transverse Momentum
    float fTrkPt{0};
    ///@brief Track Pseudorapidity
    float fTrkEta{0};
    ///@brief Track azimuthal angle
    float fTrkPhi{0};
    ///@brief Track Charge
    int fTrkChg{0};
};
#endif