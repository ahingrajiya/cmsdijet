/**
 * @file ForestTrees.cc
 * @brief Branches of the forest trees read by ForestReader
 */

#include "../interface/ForestTrees.h"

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
    for (Branch& b : fBranches)
    {
        const bool skipped = std::find(skip.begin(), skip.end(), b.name) != skip.end();
        const bool present = chain->GetBranch(b.name.c_str()) != nullptr;
        if (b.required && (skipped || !present))
        {
            const TFile* file = chain->GetTree() ? chain->GetTree()->GetCurrentFile() : nullptr;
            throw std::runtime_error("ForestReader: branch " + b.name + " of " + fTreeName + (skipped ? " is in ForestConfig::skipBranches" : " is not in the file") +
                                     (file && !skipped ? std::string(" ") + file->GetName() : std::string()) + ", and the reader cannot do without it");
        }
        if (skipped)
        {
            b.state = Branch::State::Skipped;
            continue;
        }
        if (!present)
        {
            b.state = Branch::State::Missing;
            continue;
        }
        chain->SetBranchStatus(b.name.c_str(), 1);
        b.bind(chain, b.name.c_str());
        b.state = Branch::State::Read;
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
    branches.add("run", &run);
    branches.add("evt", &event);
    branches.add("lumi", &lumi);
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
    for (std::size_t i = 0; i < names.size(); ++i) branches.add(names[i], &values[i]);
    branches.attach(chain, config.skipBranches);
}

//_________________
void JetTreeData::attach(TChain* chain, const ForestConfig& config)
{
    branches.add("nref", &nRef);
    branches.add("rawpt", &rawPt);
    branches.add("jteta", &eta);
    branches.add("jtphi", &phi);
    branches.add("WTAeta", &wtaEta);
    branches.add("WTAphi", &wtaPhi);
    if (!config.jecFiles.empty())
    {
        std::ostringstream ifMissing;
        ifMissing << "JEC jet area " << config.defaultJetArea;
        branches.addOptional("jtarea", &area, ifMissing.str());
    }
    if (config.useJetID && config.jetIDType == 1)
    {
        branches.add("trackMax", &trackMax);
    }
    if (config.useJetID && config.jetIDType == 2)
    {
        branches.add("jtPfNHF", &pfNHF);
        branches.add("jtPfNEF", &pfNEF);
        branches.add("jtPfCHF", &pfCHF);
        branches.add("jtPfMUF", &pfMUF);
        branches.add("jtPfCEF", &pfCEF);
        branches.add("jtPfCHM", &pfCHM);
        branches.add("jtPfCEM", &pfCEM);
        branches.add("jtPfNHM", &pfNHM);
        branches.add("jtPfNEM", &pfNEM);
        branches.add("jtPfMUM", &pfMUM);
    }
    if (config.isMC)
    {
        branches.add("refpt", &refPt);
        branches.add("refparton_flavor", &refPartonFlavor);
        // Not in the 2018 ppRef (5.02 TeV) PYTHIA forest: every jet then has flavour 0 (undefined), as with the old reader
        branches.addOptional("refparton_flavorForB", &refPartonFlavorForB, "jet flavour for B 0 (undefined) for every jet");
        branches.add("ngen", &nGen);
        branches.add("genpt", &genPt);
        branches.add("geneta", &genEta);
        branches.add("genphi", &genPhi);
        branches.add("WTAgeneta", &genWTAEta);
        branches.add("WTAgenphi", &genWTAPhi);
    }
    branches.attach(chain, config.skipBranches);
    fHasArea = branches.isRead("jtarea");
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
