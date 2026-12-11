#include "../interface/TrackingEfficiency.h"

// ROOT headers
#include "TDirectory.h"
#include "TFile.h"

// C++ headers
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace
{
/// @brief Open a tracking-efficiency file for reading; throws if it cannot be opened
std::unique_ptr<TFile> openTable(const std::string& path)
{
    std::unique_ptr<TFile> file(TFile::Open(path.c_str(), "READ"));
    if (!file || file->IsZombie()) throw std::runtime_error("Tracking efficiency: cannot open " + path);
    return file;
}

/// @brief Take histogram `name` out of `file`: owned by the caller, attached to no directory, so it outlives the file
template <class H>
std::unique_ptr<H> takeHistogram(TFile& file, const char* name)
{
    auto* h = dynamic_cast<H*>(file.Get(name));
    if (!h) throw std::runtime_error(std::string("Tracking efficiency: no ") + H::Class_Name() + " " + name + " in " + file.GetName());
    h->SetDirectory(nullptr);
    return std::unique_ptr<H>(h);
}
}  // namespace

TrkEfficiencypPb::TrkEfficiencypPb(const std::string& filePath, const std::string& generator)
{
    if (generator != "HIJING" && generator != "EPOS")
    {
        throw std::runtime_error("TrkEfficiencypPb: unknown generator \"" + generator + "\" for the tracking efficiency table (HIJING or EPOS)");
    }
    std::cout << generator << " generator is used for tracking efficiency correction." << std::endl;

    const TDirectory::TContext keepCurrentDirectory;  // opening a file would make it gDirectory
    const auto file = openTable(filePath);
    fEfficiency = takeHistogram<TH2D>(*file, "rTotalEff3D_0");
    if (generator == "EPOS") fFakeRate = takeHistogram<TH2D>(*file, "rTotalFake3D_0");
}

double TrkEfficiencypPb::getCorrection(float pt, float eta) const
{
    if (!(std::abs(eta) <= 2.4 && pt > 0 && pt <= 500)) return 0;

    const double efficiency = fEfficiency->GetBinContent(fEfficiency->GetXaxis()->FindBin(eta), fEfficiency->GetYaxis()->FindBin(pt));
    const double fakeRate = fFakeRate ? fFakeRate->GetBinContent(fFakeRate->GetXaxis()->FindBin(eta), fFakeRate->GetYaxis()->FindBin(pt)) : 0.;
    double correctionFactor = efficiency / (1 - fakeRate);
    if (correctionFactor >= 0.9999 || correctionFactor <= 0.0001) correctionFactor = 1;
    return 1. / correctionFactor;
}

TrkEfficiencyOO::TrkEfficiencyOO(const std::string& mbFile, const std::string& qcdFile)
{
    const TDirectory::TContext keepCurrentDirectory;  // opening a file would make it gDirectory
    fFakeRate = takeHistogram<TH3F>(*openTable(mbFile), "hFak_3D");
    fEfficiency = takeHistogram<TH3F>(*openTable(qcdFile), "hEff_3D");
}

double TrkEfficiencyOO::getCorrection(float pt, float eta, int hiBin) const
{
    if (!(pt > 0.4 && pt < 300 && std::abs(eta) < 2.4 && hiBin >= 0 && hiBin <= 200)) return 0;

    const double fakeRate = fFakeRate->GetBinContent(fFakeRate->GetXaxis()->FindBin(eta), fFakeRate->GetYaxis()->FindBin(pt), fFakeRate->GetZaxis()->FindBin(hiBin));
    const double efficiency =
        fEfficiency->GetBinContent(fEfficiency->GetXaxis()->FindBin(eta), fEfficiency->GetYaxis()->FindBin(pt), fEfficiency->GetZaxis()->FindBin(hiBin));

    const double correction = efficiency / (1 - fakeRate);
    if (correction < 0.9999 && correction > 0.0001) return 1. / correction;
    return 1.0;
}
