/**
 * @file RecoJet.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Class describes reconstructed jet parameters
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef RecoJet_h
#define RecoJet_h

// ROOT headers
#include "TVector3.h"

// JetAnalysis headers
#include "BaseJet.h"

//________________
/// @brief Reconstructed jet (a plain value type, see BaseJet)
class RecoJet : public BaseJet
{
   public:
    //
    // Setters
    //

    /// @brief Set reconstructed jet JEC-corrected pt
    void setPtJECCorr(float pt) { fPtJECCorr = pt; }
    ///@brief Set Ref Jet Pt
    void setRefJetPt(float pt) { fRefJetPt = pt; }
    ///@brief Set Ref Jet Eta
    void setRefJetEta(float eta) { fRefJetEta = eta; }
    ///@brief Set Ref Jet Phi
    void setRefJetPhi(float phi) { fRefJetPhi = phi; }
    ///@brief Set Ref Parton Flavor
    void setJetPartonFlavor(int flavor) { fJetPartonFlavor = flavor; }
    ///@brief Set Ref Parton FlavorForB
    void setJetPartonFlavorForB(int flavor) { fJetPartonFlavorForB = flavor; }
    ///@brief Set Jet ID
    void setJetID(bool id) { fJetID = id; }
    /// @brief Print parameters of the given jet
    void print() const;

    //
    // Getters
    //

    /// @brief Transverse momentum after JEC
    float ptJECCorr() const { return fPtJECCorr; }
    /// @brief Return reconstructed jet parameters
    TVector3 vecJECCorr() const
    {
        TVector3 v;
        v.SetPtEtaPhi(fPtJECCorr, this->eta(), this->phi());
        return v;
    }
    ///@brief Ref Jet Pt
    float RefJetPt() const { return fRefJetPt; }
    ///@brief Ref Jet Eta
    float RefJetEta() const { return fRefJetEta; }
    ///@brief Ref Jet Phi
    float RefJetPhi() const { return fRefJetPhi; }
    ///@brief Ref Parton Flavor
    int JetPartonFlavor() const { return fJetPartonFlavor; }
    ///@brief Ref Parton FlavorForB
    int JetPartonFlavorForB() const { return fJetPartonFlavorForB; }
    ///@brief Return if Jet ID Passed
    bool JetID() const { return fJetID; }

   private:
    /// @brief Transverse momentum after JEC
    float fPtJECCorr{0};
    ///@brief Ref Jet Pt
    float fRefJetPt{-999.};
    ///@brief fRefJetEta
    float fRefJetEta{-999.};
    ///@brief fRefJetPhi
    float fRefJetPhi{-999.};
    ///@brief Ref Parton Flavor
    int fJetPartonFlavor{0};
    /// @brief Flavor for B (-5 - antib, -4 - antic, -3 - antis, -2 - antiu,
    /// -1 - antid, 0 - unknown, 1 - d, 2 - u, 3 - s, 4 - c, 5 - b,
    /// 21 - gluon, -99 for non-matched to RecoJet)
    int fJetPartonFlavorForB{0};
    /// @brief Jet ID
    bool fJetID{true};
};

#endif  // #define RecoJet_h
