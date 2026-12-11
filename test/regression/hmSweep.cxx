// Books, projects and writes HistoManagerDiJet for 144 combinations (4 systems
// x data/MC x 18 HistoConfig settings: all groups on, all off, each alone, each
// off) and lists every object written: folder/name;cycle, class, title,
// binning, Sumw2. Lines are sorted within a combination, so the listings of two
// builds can be compared with diff. See README.md.
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "ForestConfig.h"
#include "ForestReader.h"
#include "HistoManagerDiJet.h"
#include "TFile.h"
#include "TKey.h"
#include "TMemFile.h"
#include "TROOT.h"

namespace
{
std::string axisInfo(const TAxis* a)
{
    double sum = 0;
    for (int i = 1; i <= a->GetNbins() + 1; i++) sum += a->GetBinLowEdge(i);
    std::ostringstream s;
    s.precision(12);
    s << "[" << a->GetNbins() << " " << a->GetXmin() << " " << a->GetXmax() << " " << sum << (a->IsVariableBinSize() ? " var" : "") << "]";
    return s.str();
}

void listDir(TDirectory* dir, const std::string& path, std::ostream& out)
{
    for (auto* k : *dir->GetListOfKeys())
    {
        auto* key = static_cast<TKey*>(k);
        const std::string name = path + "/" + key->GetName() + ";" + std::to_string(key->GetCycle());
        if (std::string(key->GetClassName()).rfind("TDirectory", 0) == 0)
        {
            out << name << " DIR\n";
            listDir(dir->GetDirectory(key->GetName()), path + "/" + key->GetName(), out);
            continue;
        }
        TObject* obj = key->ReadObj();
        out << name << " " << obj->ClassName() << " \"" << obj->GetTitle() << "\"";
        if (auto* h = dynamic_cast<TH1*>(obj))
        {
            out << " sumw2=" << h->GetSumw2N() << " entries=" << h->GetEntries() << " x" << axisInfo(h->GetXaxis());
            if (h->GetDimension() > 1) out << " y" << axisInfo(h->GetYaxis());
            if (h->GetDimension() > 2) out << " z" << axisInfo(h->GetZaxis());
        }
        else if (auto* s = dynamic_cast<THnSparse*>(obj))
        {
            out << " errors=" << s->GetCalculateErrors() << " filled=" << s->GetNbins();
            for (int i = 0; i < s->GetNdimensions(); i++) out << " a" << i << axisInfo(s->GetAxis(i));
        }
        out << "\n";
        delete obj;
    }
}
}  // namespace

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "usage: hmSweep <listing.txt>\n";
        return 1;
    }
    std::ofstream out(argv[1]);

    const std::vector<std::pair<ForestConfig::System, const char*>> systems = {
        {ForestConfig::System::pp, "pp"}, {ForestConfig::System::pPb, "pPb"}, {ForestConfig::System::PbPb, "PbPb"}, {ForestConfig::System::OO, "OO"}};
    // 8 flags: all on, all off, each alone, each off
    std::vector<std::vector<bool>> flagSets;
    flagSets.push_back(std::vector<bool>(8, true));
    flagSets.push_back(std::vector<bool>(8, false));
    for (int i = 0; i < 8; i++)
    {
        std::vector<bool> alone(8, false), off(8, true);
        alone[i] = true;
        off[i] = false;
        flagSets.push_back(alone);
        flagSets.push_back(off);
    }

    for (const auto& [system, systemName] : systems)
        for (const bool isMC : {false, true})
            for (const auto& f : flagSets)
            {
                ForestConfig config;
                config.inputFile = "dummy.root";
                config.fileType = ForestConfig::FileType::AOD;
                config.system = system;
                config.energyGeV = 5020;
                config.isMC = isMC;
                config.useJets = false;
                config.useTracks = false;
                ForestReader reader(config);

                HistoConfig hc;
                hc.saveInclusive = f[0];
                hc.saveRecoDijet = f[1];
                hc.saveGenDijet = f[2];
                hc.saveUnfolding = f[3];
                hc.saveQA = f[4];
                hc.saveEvent = f[5];
                hc.saveTracking = f[6];
                hc.saveQuenching = f[7];

                std::ostringstream label;
                label << "#### " << systemName << (isMC ? " MC" : " data") << " flags=";
                for (bool b : f) label << b;
                out << label.str() << "\n";

                gROOT->cd();
                HistoManagerDiJet hm;
                hm.setMultiplicityBins({0., 10., 20., 30., 40., 60.});
                hm.setHiHFEnergyBins({0., 5., 10., 20., 40.});
                hm.setPtBins({50., 60., 80., 120., 200.});
                hm.setXjBins({0., 0.2, 0.4, 0.6, 0.8, 1.0});
                hm.setIsMC(isMC);
                hm.setForestReader(&reader);
                hm.setConfig(hc);
                hm.init();  // booked in gROOT; projected and written with the output
                            // file open, as in the drivers
                {
                    TMemFile file("sweep.root", "RECREATE", "", 0);
                    file.cd();
                    hm.projectHistograms();
                    hm.writeOutput();
                    std::ostringstream listing;
                    listDir(&file, "", listing);
                    file.Close();
                    std::vector<std::string> lines;
                    std::istringstream in(listing.str());
                    for (std::string line; std::getline(in, line);) lines.push_back(line);
                    std::sort(lines.begin(), lines.end());
                    for (const std::string& line : lines) out << line << "\n";
                }
                gROOT->cd();
                gROOT->GetList()->Delete();
            }
    return 0;
}
