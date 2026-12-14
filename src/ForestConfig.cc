/**
 * @file ForestConfig.cc
 * @brief Checks of the ForestReader configuration
 */

#include "../interface/ForestConfig.h"

// C++ headers
#include <stdexcept>

//_________________
const char* ForestConfig::systemName() const
{
    switch (system)
    {
        case System::pp:
            return "pp";
        case System::pPb:
            return "pPb";
        case System::PbPb:
            return "PbPb";
        case System::OO:
            return "OO";
        default:
            return "Unknown";
    }
}

//_________________
void ForestConfig::validate() const
{
    std::vector<std::string> errors;
    auto require = [&errors](const bool ok, const std::string& message)
    {
        if (!ok) errors.push_back(message);
    };

    // Input and sample
    require(!inputFile.empty(), "inputFile is empty");
    require(maxEvents == -1 || maxEvents > 0, "maxEvents must be -1 (all) or positive");
    require(fileType != FileType::kUndefined, "fileType is not set (AOD or MiniAOD)");
    require(system != System::kUndefined, "system is not set");
    require(energyGeV > 0, "energyGeV is not set");

    // Trees
    require(!useJets || !jetCollection.empty(), "useJets needs a jetCollection");
    require(!useTracks || !trackTree.empty(), "useTracks needs a trackTree");
    require(!countVertices || (useTracks && isMiniAOD()), "countVertices needs the MiniAOD track tree (useTracks with a MiniAOD forest)");
    require(!readTrackQuality || useTracks, "readTrackQuality needs useTracks");
    require(!optionalTrackTree || useTracks, "optionalTrackTree needs useTracks");
    require(!matchedJetsOnly || isMC, "matchedJetsOnly is for MC only");
    require(!useGenParticles || isMC, "useGenParticles is for MC only");

    // Jet corrections and jet ID
    require((jecFiles.empty() && jeuType == 0) || !auxDir.empty(), "auxDir is empty (needed for the JEC/JEU files)");
    require(!useJetID || jetIDType == 1 || jetIDType == 2, "jetIDType must be 1 or 2, got " + std::to_string(jetIDType));
    require(!applyPPbJES || system == System::pPb, "applyPPbJES is for pPb only");
    if (jerSmearing)
    {
        require(isMC, "jerSmearing is for MC only");
        require(system == System::pPb, "jerSmearing: JER scale factors exist for pPb only");
        require(jerType >= -1 && jerType <= 1, "jerType must be 0 (nominal), 1 (up) or -1 (down), got " + std::to_string(jerType));
    }
    require(jeuType >= -1 && jeuType <= 1, "jeuType must be 0 (none), 1 (up) or -1 (down), got " + std::to_string(jeuType));
    if (jeuType != 0)
    {
        require(!isMC, "jeuType is for data only");
        require(!jeuFile.empty(), "jeuType needs a jeuFile");
    }

    if (errors.empty()) return;
    std::string message = "ForestConfig is not valid:";
    for (const std::string& e : errors) message += "\n  - " + e;
    throw std::invalid_argument(message);
}
