/**
 * @file TrackingEfficiency.h
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief Tracking efficiency corrections for pPb and OO (PbPb uses TrkEff2018PbPb)
 * @version 0.2
 * @date 2026-08-03
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef TrackingEfficiency_H
#define TrackingEfficiency_H

// ROOT headers
#include "TH2.h"
#include "TH3.h"

// C++ headers
#include <memory>
#include <string>

/// @brief pPb tracking correction from one file with efficiency (and, for EPOS, fake rate) vs (eta, pT).
/// The histograms are copied into memory when constructed and the file is closed again.
class TrkEfficiencypPb
{
   public:
    /// @param filePath file with rTotalEff3D_0 (and rTotalFake3D_0 for EPOS)
    /// @param generator underlying-event generator of the table: "EPOS" (efficiency and fake rate) or "HIJING" (efficiency
    /// only). Throws std::runtime_error for another name, a file that cannot be opened or a missing histogram
    TrkEfficiencypPb(const std::string& filePath, const std::string& generator);

    /// @brief Correction factor 1 / (efficiency / (1 - fake rate)); 1 where that ratio is not inside (0.0001, 0.9999);
    /// 0 outside |eta| <= 2.4, 0 < pT <= 500
    double getCorrection(float pt, float eta) const;

   private:
    std::unique_ptr<TH2D> fEfficiency;
    /// @brief EPOS only (HIJING: no fake-rate correction)
    std::unique_ptr<TH2D> fFakeRate;
};

/// @brief OO tracking correction: efficiency (QCD sample) and fake rate (minimum-bias sample) vs (eta, pT, hiBin).
/// The histograms are copied into memory when constructed and the files are closed again.
class TrkEfficiencyOO
{
   public:
    /// @param mbFile minimum-bias file with the fake rate hFak_3D
    /// @param qcdFile QCD file with the efficiency hEff_3D
    /// Throws std::runtime_error for a file that cannot be opened or a missing histogram
    TrkEfficiencyOO(const std::string& mbFile, const std::string& qcdFile);

    /// @brief Correction factor 1 / (efficiency / (1 - fake rate)); 1 where that ratio is not inside (0.0001, 0.9999);
    /// 0 outside 0.4 < pT < 300, |eta| < 2.4, 0 <= hiBin <= 200
    double getCorrection(float pt, float eta, int hiBin) const;

   private:
    std::unique_ptr<TH3F> fEfficiency;
    std::unique_ptr<TH3F> fFakeRate;
};

#endif
