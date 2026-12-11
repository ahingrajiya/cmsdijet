/**
 * @file JetCut.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Example of jet cut
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef JetCut_h
#define JetCut_h

// Jet analysis headers
#include "GenJet.h"
#include "RecoJet.h"

// ROOT headers
#include "Rtypes.h"

// C++ headers
#include <limits>

//________________
/// @brief Jet selection applied by the reader to reconstructed and generated jets
class JetCut
{
   public:
    /// @brief Construtor
    JetCut() = default;
    /// @brief Destructor
    virtual ~JetCut() = default;

    //
    // Setters
    //

    /// @brief Jet pT range [lo, hi]: raw pT for reconstructed jets
    void setPt(double lo, double hi)
    {
        fPt[0] = lo;
        fPt[1] = hi;
    }

    /// @brief Jet pseudorapidity range [lo, hi]
    void setEta(double lo, double hi)
    {
        fEta[0] = lo;
        fEta[1] = hi;
    }
    /// @brief Print the cut values
    void report();
    /// @brief Check if a reconstructed jet passes the cut
    virtual bool pass(const RecoJet& jet);
    /// @brief Check if a generated jet passes the cut
    virtual bool pass(const GenJet& jet);
    /// @brief Set verbose mode
    void setVerbose() { fVerbose = true; }

   private:
    /// @brief Jet pT
    double fPt[2]{0., 1e6};
    /// @brief Pseudorapidity of the jet
    double fEta[2]{-1e6, 1e6};
    /// @brief Print status for each jet
    bool fVerbose{false};

    ClassDef(JetCut, 0)
};

#endif