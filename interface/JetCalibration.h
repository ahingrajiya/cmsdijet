/**
 * @file JetCalibration.h
 * @brief Corrected pT of a reconstructed jet: JEC, extra pPb JES, JER smearing (MC) and JEC uncertainty (data)
 *
 * Set up from a ForestConfig (jecFiles, applyPPbJES, jerSmearing/jerType/jerSeed, jeuType/jeuFile, auxDir). It takes plain
 * numbers, so it can also be used outside ForestReader, e.g. in a JES/JER closure macro.
 */

#ifndef JetCalibration_h
#define JetCalibration_h

// JetAnalysis headers
#include "ForestConfig.h"
#include "JetCorrector.h"
#include "JetUncertainty.h"

// ROOT headers
#include "TF1.h"

// C++ headers
#include <cstdint>
#include <memory>
#include <vector>

//_________________
class JetCalibration
{
   public:
    /// @brief Reads the JEC and JEU files from <auxDir>/<system>_<energy>/JEC/ (throws std::runtime_error if one is missing),
    /// sets up the extra pPb JES and the JER tables, and picks a random JER seed if ForestConfig::jerSeed is 0. Prints the setup
    explicit JetCalibration(const ForestConfig& config);
    ~JetCalibration();
    JetCalibration(const JetCalibration&) = delete;
    JetCalibration& operator=(const JetCalibration&) = delete;

    /// @brief What the calibration needs of a reconstructed jet
    struct Jet
    {
        float rawPt;
        float eta;
        float phi;
        /// @brief Jet area (jtarea, or ForestConfig::defaultJetArea): used by L1FastJet only
        float area;
        /// @brief MC: pT of the matched gen jet (refpt; <= 0: not matched, not smeared)
        float refPt;
    };

    /// @brief Corrected pT: jecPt, times jerFactor, times jeuFactor (in that order)
    /// @param rho event rho (used by L1FastJet only)
    double correctedPt(const Jet& jet, float rho);

    /// @brief pT after the JEC files and, for akCs4PF pPb jets with applyPPbJES, the extra JES; the raw pT without JEC files
    double jecPt(const Jet& jet, float rho);
    /// @brief JER smearing factor 1 + sigma * z for a matched MC jet (z a unit Gaussian fixed by the seed and the jet's raw pT,
    /// eta and phi; sigma from refPt and eta); 1 without smearing or for an unmatched jet
    double jerFactor(const Jet& jet) const;
    /// @brief JEC uncertainty factor (1 + up or 1 - down) of a jet with corrected pT pt; 1 without JEU or outside the table
    double jeuFactor(double pt, float eta, float phi);

    /// @brief Base seed of the JER smearing (the random one if ForestConfig::jerSeed was 0)
    std::uint64_t jerSeed() const { return fJERSeed; }
    /// @brief Whether the extra pPb JES is applied (requested, and the jets are akCs4PF)
    bool appliesPPbJES() const { return static_cast<bool>(fJESFunction); }

   private:
    void setupJEC(const ForestConfig& config);
    void setupJEU(const ForestConfig& config);
    void setupPPbJES(const ForestConfig& config);
    void setupJER(const ForestConfig& config);

    /// @brief Extra pPb JES factor at corrected pT pt (in float, as the correction has always been computed)
    float jesFactor(float pt) const;
    /// @brief JER resolution factor sqrt(SF^2 - 1) of the eta bin, for the configured jerType
    double resolutionFactor(float eta) const;

    bool fIsMC{false};
    int fJERType{0};
    int fJEUType{0};

    std::unique_ptr<JetCorrector> fJEC;
    std::unique_ptr<JetUncertainty> fJEU;
    /// @brief Extra pPb JES sqrt(p0 + p1 / pT); null if not applied
    std::unique_ptr<TF1> fJESFunction;
    /// @brief JER: relative resolution sqrt(p0^2 + p1^2 / pT) and data/MC scale factors per eta bin; null if no smearing
    std::unique_ptr<TF1> fJERFunction;
    std::vector<float> fJEREtaEdges;
    std::vector<float> fJERNominal;
    std::vector<float> fJERUp;
    std::vector<float> fJERDown;
    std::uint64_t fJERSeed{0};
};

#endif  // JetCalibration_h
