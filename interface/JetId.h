/**
 * @file JetId.h
 * @brief Jet identification of a reconstructed forest jet
 */

#ifndef JetId_h
#define JetId_h

// JetAnalysis headers
#include "ForestConfig.h"
#include "ForestTrees.h"

//_________________
class JetId
{
   public:
    /// @param type 1: leading-track pT over raw pT (PbPb); 2: PF composition, with separate cuts for OO.
    /// Throws std::invalid_argument for another type
    JetId(ForestConfig::System system, int type);

    /// @brief Whether jet i of the current event passes
    bool pass(const JetTreeData& jets, int i) const;

    /// @brief Type 1: 0.01 <= trackMax / raw pT <= 0.98
    static bool passTrackMax(const float& trackMax, const float& rawPt);
    /// @brief Type 2: PF energy fractions and constituent multiplicities (pp/pPb/PbPb tight ID by |eta| range; OO its own cuts)
    bool passPF(const float& NHF, const float& NEF, const float& CHF, const float& MUF, const float& CEF, const int& CHM, const int& CEM, const int& NHM, const int& NEM,
                const int& MUM, const float& eta) const;

   private:
    ForestConfig::System fSystem;
    int fType;
};

#endif  // JetId_h
