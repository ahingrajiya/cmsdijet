/**
 * @file Centrality.h
 * @brief Centrality bin (hiBin) of a forest event
 */

#ifndef Centrality_h
#define Centrality_h

// JetAnalysis headers
#include "ForestConfig.h"
#include "ForestTrees.h"

// C++ headers
#include <vector>

//_________________
class Centrality
{
   public:
    explicit Centrality(const ForestConfig& config);

    /// @brief hiBin of the current event, 0 (most central) to 199. OO: from hiHF_pf and the OO HF table; PbPb: the hiBin branch;
    /// other systems (no hiBin in the forest): 180
    int hiBin(const EventTreeData& evt) const;
    /// @brief hiBin plus ForestConfig::hiBinShift (Event::hiBinWithShift)
    int shifted(const int hiBin) const { return hiBin + fShift; }

    /// @brief hiBin from the HF energy: edges are the 201 ascending HF edges of the 200 bins; bin k = [edges[k], edges[k+1])
    /// is hiBin 199 - k. Above the last edge is 0 (most central), below the first 199 (most peripheral)
    static int hiBinFromHF(const double& hiHF, const std::vector<double>& edges);
    /// @brief The OO HF (hiHF_pf) table, from OO data (used for OO MC too)
    static const std::vector<double>& ooHFEdges();

   private:
    ForestConfig::System fSystem;
    int fShift;
};

#endif  // Centrality_h
