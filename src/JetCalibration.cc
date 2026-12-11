/**
 * @file JetCalibration.cc
 * @brief Corrected pT of a reconstructed jet: JEC, extra pPb JES, JER smearing (MC) and JEC uncertainty (data)
 */

#include "../interface/JetCalibration.h"

#include "../interface/Log.h"

// ROOT headers
#include "TMath.h"
#include "TString.h"

// C++ headers
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

namespace
{
/// splitmix64 mixing step (Steele, Lea, Flood 2014): a well-mixed 64-bit hash of x
std::uint64_t splitmix64(std::uint64_t x)
{
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

/// The bit pattern of a float, as stored in the forest
std::uint64_t floatBits(const float f)
{
    std::uint32_t u;
    std::memcpy(&u, &f, sizeof u);
    return u;
}

/// Unit Gaussian number fixed by the seed and the jet's raw pT, eta and phi (Box-Muller on two hashed uniforms).
/// No run/event/jet index is needed, and the number does not depend on job splitting or on the order of the jets
double jetGaussian(const std::uint64_t seed, const float rawPt, const float eta, const float phi)
{
    const std::uint64_t h1 = splitmix64(splitmix64(seed ^ floatBits(rawPt)) ^ (floatBits(eta) << 32 | floatBits(phi)));
    const std::uint64_t h2 = splitmix64(h1);
    const double u1 = (static_cast<double>(h1 >> 11) + 0.5) * 0x1.0p-53;  // uniform in (0, 1)
    const double u2 = (static_cast<double>(h2 >> 11) + 0.5) * 0x1.0p-53;
    return std::sqrt(-2. * std::log(u1)) * std::cos(2. * M_PI * u2);
}

/// <auxDir>/<system>_<energy>/JEC/<file>
std::string jecPath(const ForestConfig& config, const std::string& file)
{
    return Form("%s/%s_%i/JEC/%s", config.auxDir.c_str(), config.systemName(), config.energyGeV, file.c_str());
}
}  // namespace

//_________________
JetCalibration::JetCalibration(const ForestConfig& config) : fIsMC{config.isMC}, fJERType{config.jerType}, fJEUType{config.jeuType}, fJERSeed{config.jerSeed}
{
    setupJEC(config);
    setupJEU(config);
    setupPPbJES(config);
    setupJER(config);
}

//_________________
JetCalibration::~JetCalibration() = default;

//_________________
void JetCalibration::setupJEC(const ForestConfig& config)
{
    Log::section("JetCalibration: JEC");

    if (config.jecFiles.empty())
    {
        Log::warning("JetCalibration", "no JEC file given: the jets are not corrected");
        Log::done("JetCalibration: JEC");
        return;
    }

    // Every level must be there: a missing one (e.g. L2Residual) would silently change the jet energy scale
    std::vector<std::string> paths;
    for (const std::string& name : config.jecFiles)
    {
        paths.push_back(jecPath(config, name));
        if (!std::filesystem::exists(paths.back()))
        {
            throw std::runtime_error("JetCalibration: JEC file " + paths.back() + " does not exist");
        }
    }

    std::cout << "JEC files added: " << std::endl;
    for (std::size_t i = 0; i < paths.size(); ++i)
    {
        std::cout << "File " << i + 1 << " : " << paths[i] << std::endl;
    }
    fJEC = std::make_unique<JetCorrector>(paths);
    Log::done("JetCalibration: JEC");
}

//_________________
void JetCalibration::setupJEU(const ForestConfig& config)
{
    Log::section("JetCalibration: JEU");
    // jeuType is 0 for MC (ForestConfig::validate)
    if (config.jeuType == 0)
    {
        std::cout << "JEU correction is not applied." << std::endl;
        Log::done("JetCalibration: JEU");
        return;
    }

    const std::string file = jecPath(config, config.jeuFile);
    if (!std::filesystem::exists(file))
    {
        throw std::runtime_error("JetCalibration: JEU file " + file + " does not exist");
    }

    fJEU = std::make_unique<JetUncertainty>(file);
    std::cout << "JEU file: " << file << " (" << (config.jeuType > 0 ? "up" : "down") << ")" << std::endl;
    Log::done("JetCalibration: JEU");
}

//_________________
void JetCalibration::setupPPbJES(const ForestConfig& config)
{
    if (!config.applyPPbJES) return;  // pPb only (ForestConfig::validate)
    Log::section("JetCalibration: extra pPb JES");
    // The function was derived for akCs4PF jets
    if (config.jetCollection != "akCs4PFJetAnalyzer")
    {
        Log::warning("JetCalibration", "the extra pPb JES correction is for akCs4PFJetAnalyzer jets only: not applied to ", config.jetCollection);
        Log::done("JetCalibration: extra pPb JES");
        return;
    }
    fJESFunction = std::make_unique<TF1>("fJetJESCorrectionsFunction", "sqrt([0] + [1]/x)", 30.0, 800.0, TF1::EAddToList::kNo);
    fJESFunction->SetParameters(1.00269e+00, 4.82019e+00);
    std::cout << "Extra JES correction sqrt(1.00269 + 4.82019 / pT) applied to " << config.jetCollection << std::endl;
    Log::done("JetCalibration: extra pPb JES");
}

//_________________
void JetCalibration::setupJER(const ForestConfig& config)
{
    Log::section("JetCalibration: JER smearing");
    if (!config.jerSmearing)
    {
        std::cout << "JER smearing is not enabled." << std::endl;
        Log::done("JetCalibration: JER smearing");
        return;
    }
    // MC, pPb and jerType -1, 0 or 1 (ForestConfig::validate)
    if (fJERSeed == 0)
    {
        std::random_device device;
        fJERSeed = (static_cast<std::uint64_t>(device()) << 32) | device();
        if (fJERSeed == 0) fJERSeed = 1;
        std::cout << "JER smearing base seed chosen at random: " << fJERSeed << " (jerSeed = " << fJERSeed << " repeats this run)" << std::endl;
    }
    else
    {
        std::cout << "JER smearing base seed: " << fJERSeed << std::endl;
    }

    std::cout << "Setting Up JER with Smear Type : " << config.jerType << " for Colliding System " << config.systemName() << std::endl;
    if (config.system == ForestConfig::System::pPb)
    {
        fJEREtaEdges = {-5.191, -3.139, -2.964, -2.853, -2.5, -2.322, -2.043, -1.93, -1.74, -1.305, -1.131, -0.783, -0.522, 0.0,
                        0.522,  0.783,  1.131,  1.305,  1.74, 1.93,   2.043,  2.322, 2.5,   2.853,  2.964,  3.139,  5.191};

        fJERNominal = {1.1922,  1.1869, 1.7788, 1.3418, 1.2963, 1.1512, 1.1426, 1.1000, 1.1278, 1.1609, 1.1464, 1.1948, 1.15958,
                       1.15958, 1.1948, 1.1464, 1.1609, 1.1278, 1.1000, 1.1426, 1.1512, 1.2963, 1.3418, 1.7788, 1.1869, 1.1922};

        fJERUp = {1.341, 1.3112, 1.9796, 1.5509, 1.5334, 1.2652, 1.264, 1.2079, 1.2264, 1.2634, 1.2096, 1.26,   1.224,
                  1.224, 1.26,   1.2096, 1.2634, 1.2264, 1.2079, 1.264, 1.2652, 1.5334, 1.5509, 1.9796, 1.3112, 1.341};

        fJERDown = {1.0434, 1.0626, 1.578,  1.1327, 1.0592, 1.0372, 1.0212, 0.9921, 1.0292, 1.0584, 1.0832, 1.1296, 1.095,
                    1.095,  1.1296, 1.0832, 1.0584, 1.0292, 0.9921, 1.0212, 1.0372, 1.0592, 1.1327, 1.578,  1.0626, 1.0434};

        fJERFunction = std::make_unique<TF1>("fJetPtSmearingFunction", "sqrt( [0] * [0] + [1] * [1] / x )", 30., 800., TF1::EAddToList::kNo);
        fJERFunction->SetParameter(0, 0.0415552);
        fJERFunction->SetParameter(1, 0.960013);
    }

    Log::done("JetCalibration: JER smearing");
}

//_________________
double JetCalibration::correctedPt(const Jet& jet, const float rho)
{
    double pt = jecPt(jet, rho);
    pt = pt * jerFactor(jet);
    pt = pt * jeuFactor(pt, jet.eta, jet.phi);
    return pt;
}

//_________________
double JetCalibration::jecPt(const Jet& jet, const float rho)
{
    if (!fJEC) return jet.rawPt;
    fJEC->SetJetPT(jet.rawPt);
    fJEC->SetJetEta(jet.eta);
    fJEC->SetJetPhi(jet.phi);
    // L1FastJet needs the jet area and rho; levels that do not use them (L2Relative, residuals) ignore them
    fJEC->SetJetArea(jet.area);
    fJEC->SetRho(rho);
    double pt = fJEC->GetCorrectedPT();
    if (fJESFunction) pt = pt * jesFactor(static_cast<float>(pt));
    return pt;
}

//_________________
float JetCalibration::jesFactor(const float pt) const
{
    // The function is defined from 30 to 800 GeV
    if (pt <= 30.0) return fJESFunction->Eval(31.0);
    if (pt >= 800.0) return fJESFunction->Eval(800.0);
    return fJESFunction->Eval(pt);
}

//_________________
double JetCalibration::resolutionFactor(const float eta) const
{
    const auto it = std::upper_bound(fJEREtaEdges.begin(), fJEREtaEdges.end(), eta);
    if (it == fJEREtaEdges.begin())
    {
        Log::warning("JetCalibration::resolutionFactor", "jet eta ", eta, " is below the lowest JER bin edge: factor 1");
        return 1.;
    }
    const std::size_t idx = std::min<std::size_t>(std::distance(fJEREtaEdges.begin(), it) - 1, fJERNominal.size() - 1);

    double value{1.0};
    if (fJERType == 0)  // Nominal
    {
        value = fJERNominal[idx];
    }
    else if (fJERType == 1)  // Up
    {
        value = fJERUp[idx];
    }
    else  // Down (jerType is -1, 0 or 1: ForestConfig::validate)
    {
        value = fJERDown[idx];
    }
    return TMath::Sqrt(TMath::Max(value * value - 1.0, 0.0));
}

//_________________
double JetCalibration::jerFactor(const Jet& jet) const
{
    if (!fJERFunction || jet.refPt <= 0) return 1.0;
    const double res = resolutionFactor(jet.eta);
    double smearFactor = 1.0;
    if (jet.refPt <= 30.)
    {
        smearFactor = res * fJERFunction->Eval(31.);
    }
    else if (jet.refPt >= 800)
    {
        smearFactor = res * fJERFunction->Eval(799.);
    }
    else
    {
        smearFactor = res * fJERFunction->Eval(jet.refPt);
    }
    return 1. + smearFactor * jetGaussian(fJERSeed, jet.rawPt, jet.eta, jet.phi);
}

//_________________
double JetCalibration::jeuFactor(const double pt, const float eta, const float phi)
{
    if (!fJEU) return 1.0;
    fJEU->SetJetPT(pt);
    fJEU->SetJetEta(eta);
    fJEU->SetJetPhi(phi);
    // (up, down) relative uncertainties; (-1, -1) if the jet is outside the table: then no variation
    const std::pair<double, double> uncertainty = fJEU->GetUncertainty();
    if (fJEUType > 0 && uncertainty.first >= 0.) return 1. + uncertainty.first;
    if (fJEUType < 0 && uncertainty.second >= 0.) return 1. - uncertainty.second;
    return 1.0;
}
