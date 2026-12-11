/**
 * @file GenJet.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Class describes jet from the MС level
 * @version 0.1
 * @date 2023-10-23
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef GenJet_h
#define GenJet_h

// JetAnalysis headers
#include "BaseJet.h"

//________________
/// @brief Generated jet (a plain value type, see BaseJet)
class GenJet : public BaseJet
{
   public:
    //
    // Setters
    //

    void setPtWeight(float w) { fPtWeight = w; }
    /// @brief Print parameters of the given jet
    void print() const;

    //
    // Getters
    //
    float ptWeight() const { return fPtWeight; }

   private:
    /// @brief Transverse momentum weight
    float fPtWeight{0};
};

#endif