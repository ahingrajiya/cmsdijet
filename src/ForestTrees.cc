/**
 * @file ForestTrees.cc
 * @brief Branches of the forest trees read by ForestReader
 */

#include "../interface/ForestTrees.h"

#include "../interface/Log.h"

// ROOT headers
#include "TFile.h"
#include "TTree.h"

// C++ headers
#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace
{
/// Element i of an optional vector branch, or 0 when the branch is not read (empty vector)
template <class T>
T valueOr0(const std::vector<T>& v, const int i)
{
    return static_cast<std::size_t>(i) < v.size() ? v[i] : T{};
}
}  // namespace

//_________________
void BranchSet::attach(TChain* chain, const std::vector<std::string>& skip)
{
    fTreeName = chain->GetName();
    chain->SetBranchStatus("*", 0);
    std::string requiredMissing;  // all of them, so that one job names every branch it stops on
    for (Branch& b : fBranches)
    {
        const bool skipped = std::find(skip.begin(), skip.end(), b.name) != skip.end();
        const bool present = chain->GetBranch(b.name.c_str()) != nullptr;
        if (b.required && (skipped || !present))
        {
            requiredMissing += (requiredMissing.empty() ? "" : ", ") + b.name + (skipped ? " (in ForestConfig::skipBranches)" : "");
            continue;
        }
        if (skipped)
        {
            b.state = Branch::State::Skipped;
            continue;
        }
        if (!present)
        {
            b.state = Branch::State::Missing;
            Log::warning("ForestReader", fTreeName, " has no branch ", b.name, ": ", b.ifMissing);
            continue;
        }
        chain->SetBranchStatus(b.name.c_str(), 1);
        b.bind(chain, b.name.c_str());
        b.state = Branch::State::Read;
    }
    if (!requiredMissing.empty())
    {
        const TFile* file = chain->GetTree() ? chain->GetTree()->GetCurrentFile() : nullptr;
        fRequiredMissing = fTreeName + " lacks " + requiredMissing + (file ? std::string(" (") + file->GetName() + ")" : std::string());
    }
}

//_________________
bool BranchSet::isRead(const std::string& name) const
{
    for (const Branch& b : fBranches)
        if (b.name == name) return b.state == Branch::State::Read;
    return false;
}

//_________________
bool BranchSet::declares(const std::string& name) const
{
    for (const Branch& b : fBranches)
        if (b.name == name) return true;
    return false;
}

//_________________
void BranchSet::print(std::ostream& out) const
{
    out << fTreeName << "\n  read    :";
    for (const Branch& b : fBranches)
        if (b.state == Branch::State::Read) out << " " << b.name;
    for (const Branch& b : fBranches)
        if (b.state == Branch::State::Missing) out << "\n  missing : " << b.name << " -> " << b.ifMissing;
    for (const Branch& b : fBranches)
        if (b.state == Branch::State::Skipped) out << "\n  skipped : " << b.name << " -> " << b.ifMissing;
    out << "\n";
}

//_________________
void EventTreeData::attach(TChain* chain, const ForestConfig& config)
{
    using System = ForestConfig::System;
    branches.addOptional("run", &run, "run number 0");
    branches.addOptional("evt", &event, "event number 0");
    branches.addOptional("lumi", &lumi, "lumi section 0 (passes the default lumi cut)");
    branches.add("vz", &vz);

    // hiHFminus must be the Pb side. Data: Pb goes to positive eta in the Pb-going runs, so hiHFplus is the Pb side there.
    // The pPb MC has the opposite beam direction: there the p-going configuration needs the swap.
    const bool swapHF = config.system == System::pPb && (config.isMC ? !config.isPbGoing : config.isPbGoing);
    // pPb uses the HF sums for event activity; skims of the other systems may drop them
    if (config.system == System::pPb)
    {
        branches.add("hiHFplus", swapHF ? &hiHFMinus : &hiHFPlus);
        branches.add("hiHFminus", swapHF ? &hiHFPlus : &hiHFMinus);
    }
    else
    {
        branches.addOptional("hiHFplus", &hiHFPlus, "HF energy -1");
        branches.addOptional("hiHFminus", &hiHFMinus, "HF energy -1");
    }

    if (config.system == System::PbPb) branches.add("hiBin", &hiBin);
    if (config.system == System::OO) branches.add("hiHF_pf", &hiHFPF);
    if (config.system == System::OO && config.isSkim)
    {
        branches.add("nTrkOff", &nTrkOff);
        branches.add("gennTrkOff", &genNTrkOff);
        branches.add("genSubEMult", &subEventMultiplicity);
        branches.add("genPythiaMult", &pythiaMultiplicity);
        branches.add("genMult", &genMultiplicity);
    }
    if (config.isMC)
    {
        branches.add("weight", &ptHatWeight);
        branches.add("pthat", &ptHat);
        if (config.system == System::OO) branches.addOptional("b", &impactParameter, "impact parameter -1");
    }
    branches.attach(chain, config.skipBranches);
}

//_________________
void FlagTreeData::attach(TChain* chain, const std::vector<std::string>& flagNames, const ForestConfig& config)
{
    names = flagNames;
    values.assign(names.size(), 0);  // not resized afterwards: the branches hold the addresses of its elements
    for (std::size_t i = 0; i < names.size(); ++i) branches.addOptional(names[i], &values[i], "not applied (every event passes it)");
    branches.attach(chain, config.skipBranches);
    // Every flag must be 1 for the event to pass (EventCut), so a flag the file does not have reads 1
    for (std::size_t i = 0; i < names.size(); ++i)
        if (!branches.isRead(names[i])) values[i] = 1;
}

//_________________
void JetTreeData::attach(TChain* chain, const ForestConfig& config)
{
    branches.add("nref", &nRef);
    branches.add("rawpt", &rawPt);
    branches.add("jteta", &eta);
    branches.add("jtphi", &phi);
    const std::string wtaUnused = "WTA axis 0 (the analysis does not use it)";
    branches.addOptional("WTAeta", &wtaEta, wtaUnused);
    branches.addOptional("WTAphi", &wtaPhi, wtaUnused);
    if (!config.jecFiles.empty())
    {
        std::ostringstream ifMissing;
        ifMissing << "JEC jet area " << config.defaultJetArea;
        branches.addOptional("jtarea", &area, ifMissing.str());
    }
    // Without any one of its branches the jet ID cannot be applied: ForestReader then switches it off (every jet passes)
    const std::string noJetId = "jet ID not applied (every jet passes it)";
    std::vector<std::string> jetIdBranches;
    if (config.useJetID && config.jetIDType == 1)
    {
        branches.addOptional("trackMax", &trackMax, noJetId);
        jetIdBranches = {"trackMax"};
    }
    if (config.useJetID && config.jetIDType == 2)
    {
        branches.addOptional("jtPfNHF", &pfNHF, noJetId);
        branches.addOptional("jtPfNEF", &pfNEF, noJetId);
        branches.addOptional("jtPfCHF", &pfCHF, noJetId);
        branches.addOptional("jtPfMUF", &pfMUF, noJetId);
        branches.addOptional("jtPfCEF", &pfCEF, noJetId);
        branches.addOptional("jtPfCHM", &pfCHM, noJetId);
        branches.addOptional("jtPfCEM", &pfCEM, noJetId);
        branches.addOptional("jtPfNHM", &pfNHM, noJetId);
        branches.addOptional("jtPfNEM", &pfNEM, noJetId);
        branches.addOptional("jtPfMUM", &pfMUM, noJetId);
        jetIdBranches = {"jtPfNHF", "jtPfNEF", "jtPfCHF", "jtPfMUF", "jtPfCEF", "jtPfCHM", "jtPfCEM", "jtPfNHM", "jtPfNEM", "jtPfMUM"};
    }
    if (config.isMC)
    {
        branches.add("refpt", &refPt);
        branches.addOptional("refparton_flavor", &refPartonFlavor, "parton flavour 0 (undefined) for every jet");
        // Not in the 2018 ppRef (5.02 TeV) PYTHIA forest: every jet then has flavour 0 (undefined), as with the old reader
        branches.addOptional("refparton_flavorForB", &refPartonFlavorForB, "jet flavour for B 0 (undefined) for every jet");
        branches.add("ngen", &nGen);
        branches.add("genpt", &genPt);
        branches.add("geneta", &genEta);
        branches.add("genphi", &genPhi);
        branches.addOptional("WTAgeneta", &genWTAEta, wtaUnused);
        branches.addOptional("WTAgenphi", &genWTAPhi, wtaUnused);
    }
    branches.attach(chain, config.skipBranches);
    fHasArea = branches.isRead("jtarea");
    fHasJetId = std::all_of(jetIdBranches.begin(), jetIdBranches.end(), [this](const std::string& name) { return branches.isRead(name); });
}

//_________________
void TrackTreeData::attach(TChain* chain, const ForestConfig& config)
{
    fMiniAOD = config.isMiniAOD();
    fQuality = config.readTrackQuality;
    const std::string allHighPurity = "every track taken as high purity (skims keep only those)";
    const std::string noQuality = "track-quality value 0";
    if (!fMiniAOD)
    {
        branches.add("nTrk", &nTrk);
        branches.add("trkPt", &ptA);
        branches.add("trkEta", &etaA);
        branches.add("trkPhi", &phiA);
        branches.add("trkPtError", &ptErrA);
        branches.add("trkDxy1", &dxyA);
        branches.add("trkDxyError1", &dxyErrA);
        branches.add("trkDz1", &dzA);
        branches.add("trkDzError1", &dzErrA);
        branches.add("trkCharge", &chargeA);
        branches.addOptional("highPurity", &highPurityA, allHighPurity);
        if (fQuality)
        {
            branches.addOptional("trkChi2", &chi2A, noQuality);
            branches.addOptional("trkNdof", &ndofA, noQuality);
            branches.addOptional("trkNHit", &nHitsA, noQuality);
            branches.addOptional("trkNlayer", &nLayersA, noQuality);
            branches.addOptional("pfEcal", &pfEcalA, noQuality);
            branches.addOptional("pfHcal", &pfHcalA, noQuality);
            branches.addOptional("trkMVA", &mvaA, noQuality);
            branches.addOptional("trkAlgo", &algoA, noQuality);
        }
    }
    else
    {
        branches.add("trkPt", &ptV);
        branches.add("trkEta", &etaV);
        branches.add("trkPhi", &phiV);
        branches.add("trkPtError", &ptErrV);
        branches.add("trkDxyFirstVtx", &dxyV);
        branches.add("trkDxyErrFirstVtx", &dxyErrV);
        branches.add("trkDzFirstVtx", &dzV);
        branches.add("trkDzErrFirstVtx", &dzErrV);
        branches.add("trkCharge", &chargeV);
        branches.addOptional("highPurity", &highPurityV, allHighPurity);
        if (fQuality)
        {
            branches.addOptional("trkNormChi2", &normChi2V, noQuality);
            branches.addOptional("trkNHits", &nHitsV, noQuality);
            branches.addOptional("trkNLayers", &nLayersV, noQuality);
            branches.addOptional("pfEcal", &pfEcalV, noQuality);
            branches.addOptional("pfHcal", &pfHcalV, noQuality);
        }
    }
    if (config.countVertices) branches.add("isFakeVtx", &isFakeVertexV);
    branches.attach(chain, config.skipBranches);
    fHasHighPurity = branches.isRead("highPurity");
}

//_________________
Track TrackTreeData::makeTrack(const int i) const
{
    Track track;
    if (!fMiniAOD)
    {
        track.setTrackPt(ptA[i]);
        track.setTrackPtErr(ptErrA[i]);
        track.setTrackEta(etaA[i]);
        track.setTrackPhi(phiA[i]);
        track.setTrackChg(chargeA[i]);
        track.setTrackDxy(dxyA[i]);
        track.setTrackDxyErr(dxyErrA[i]);
        track.setTrackDz(dzA[i]);
        track.setTrackDzErr(dzErrA[i]);
        track.setTrackHighPurity(fHasHighPurity ? highPurityA[i] : true);
        if (fQuality)
        {
            track.setTrackChi2(chi2A[i]);
            track.setTrackNHits(nHitsA[i]);
            track.setTrackpfEcal(pfEcalA[i]);
            track.setTrackpfHcal(pfHcalA[i]);
            track.setTrackNLayers(nLayersA[i]);
            track.setTrackAlgo(algoA[i]);
            track.setTrackMVA(mvaA[i]);
            track.setTrackNDOF(ndofA[i]);
        }
    }
    else
    {
        track.setTrackPt(ptV.at(i));
        track.setTrackEta(etaV.at(i));
        track.setTrackPhi(phiV.at(i));
        track.setTrackChg(chargeV.at(i));
        track.setTrackHighPurity(fHasHighPurity ? highPurityV.at(i) : true);
        track.setTrackDxy(dxyV.at(i));
        track.setTrackDxyErr(dxyErrV.at(i));
        track.setTrackDz(dzV.at(i));
        track.setTrackDzErr(dzErrV.at(i));
        track.setTrackPtErr(ptErrV.at(i));
        if (fQuality)
        {
            track.setTrackChi2(valueOr0(normChi2V, i));
            track.setTrackpfEcal(valueOr0(pfEcalV, i));
            track.setTrackpfHcal(valueOr0(pfHcalV, i));
            track.setTrackNHits(valueOr0(nHitsV, i));
            track.setTrackNLayers(valueOr0(nLayersV, i));
        }
    }
    return track;
}

//_________________
int TrackTreeData::nGoodVertices() const
{
    int n = 0;
    for (const bool isFake : isFakeVertexV)
        if (!isFake) ++n;
    return n;
}

//_________________
void GenParticleTreeData::attach(TChain* chain, const ForestConfig& config)
{
    branches.add("pt", &pt);
    branches.add("eta", &eta);
    branches.add("phi", &phi);
    branches.add("chg", &charge);
    branches.add("pdg", &pdg);
    branches.add("sube", &sube);
    branches.attach(chain, config.skipBranches);
}
