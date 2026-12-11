// Compare two jetAnalysis output files object by object, bin by bin (exact equality).
// TH1/TH2/TH3/TProfile: every cell content and error, entries and the stats array.
// THnSparse: every filled bin, matched by its coordinates, content and error.
// Usage: root -l -b -q 'compareOutputs.C+("ref.root", "new.root")'
// Prints one line per differing object and a final "RESULT:" line.
#include <TDirectory.h>
#include <TFile.h>
#include <TH1.h>
#include <THnSparse.h>
#include <TKey.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace
{
struct Diff
{
    long long nBins{0};  // bins that differ
    double maxAbs{0.};   // largest |ref - new| over contents
    double maxRel{0.};   // largest |ref - new| / |ref| over contents
    std::string note;    // structural mismatch, if any
    void add(double a, double b)
    {
        if (a == b) return;
        ++nBins;
        const double d = std::fabs(a - b);
        maxAbs = std::max(maxAbs, d);
        if (a != 0.) maxRel = std::max(maxRel, d / std::fabs(a));
    }
    bool same() const { return nBins == 0 && note.empty(); }
};

Diff compareTH1(const TH1* a, const TH1* b)
{
    Diff d;
    if (a->GetNcells() != b->GetNcells())
    {
        d.note = "different number of cells";
        return d;
    }
    if (a->GetEntries() != b->GetEntries()) d.note = Form("entries %.17g vs %.17g", a->GetEntries(), b->GetEntries());
    for (int i = 0; i < a->GetNcells(); ++i)
    {
        d.add(a->GetBinContent(i), b->GetBinContent(i));
        d.add(a->GetBinError(i), b->GetBinError(i));
    }
    std::vector<double> sa(TH1::kNstat, 0.), sb(TH1::kNstat, 0.);
    a->GetStats(sa.data());
    b->GetStats(sb.data());
    for (int i = 0; i < TH1::kNstat; ++i) d.add(sa[i], sb[i]);
    return d;
}

Diff compareTHn(THnSparse* a, THnSparse* b)  // non-const: THnSparse::GetBin(coord, allocate) is non-const
{
    Diff d;
    const int nDim = a->GetNdimensions();
    if (nDim != b->GetNdimensions())
    {
        d.note = "different dimensions";
        return d;
    }
    if (a->GetEntries() != b->GetEntries()) d.note = Form("entries %.17g vs %.17g", a->GetEntries(), b->GetEntries());
    if (a->GetNbins() != b->GetNbins())
    {
        if (!d.note.empty()) d.note += ", ";
        d.note += Form("filled bins %lld vs %lld", a->GetNbins(), b->GetNbins());
    }
    std::vector<int> coord(nDim);
    for (long long i = 0; i < a->GetNbins(); ++i)
    {
        const double ca = a->GetBinContent(i, coord.data());
        const double ea = a->GetBinError(i);
        const long long j = b->GetBin(coord.data(), false);
        if (j < 0)
        {
            d.add(ca, 0.);
            d.add(ea, 0.);
            continue;
        }
        d.add(ca, b->GetBinContent(j));
        d.add(ea, b->GetBinError(j));
    }
    return d;
}

void collect(TDirectory* dir, const std::string& path, std::map<std::string, std::string>& out)
{
    for (auto* k : *dir->GetListOfKeys())
    {
        auto* key = static_cast<TKey*>(k);
        const std::string name = path.empty() ? key->GetName() : path + "/" + key->GetName();
        if (out.count(name)) continue;  // older cycle
        const std::string cls = key->GetClassName();
        if (cls.rfind("TDirectory", 0) == 0)
            collect(static_cast<TDirectory*>(key->ReadObj()), name, out);
        else
            out[name] = cls;
    }
}
}  // namespace

int compareOutputs(const char* refName, const char* newName, int maxLines = 30)
{
    TFile fa(refName, "READ"), fb(newName, "READ");
    if (fa.IsZombie() || fb.IsZombie())
    {
        std::printf("RESULT: cannot open input\n");
        return -1;
    }
    std::map<std::string, std::string> objA, objB;
    collect(&fa, "", objA);
    collect(&fb, "", objB);

    int nDiff = 0, nSame = 0, nSkipped = 0, printed = 0;
    auto report = [&](const std::string& line)
    {
        if (printed++ < maxLines) std::printf("  %s\n", line.c_str());
    };
    for (const auto& [name, cls] : objA)
    {
        if (!objB.count(name))
        {
            ++nDiff;
            report("missing in new: " + name);
            continue;
        }
        if (objB[name] != cls)
        {
            ++nDiff;
            report("class changed: " + name);
            continue;
        }
        TObject* a = fa.Get(name.c_str());
        TObject* b = fb.Get(name.c_str());
        Diff d;
        if (auto* ha = dynamic_cast<TH1*>(a))
            d = compareTH1(ha, static_cast<TH1*>(b));
        else if (auto* sa = dynamic_cast<THnSparse*>(a))
            d = compareTHn(sa, static_cast<THnSparse*>(b));
        else
        {
            ++nSkipped;
            continue;
        }
        if (d.same())
        {
            ++nSame;
            continue;
        }
        ++nDiff;
        report(Form("%-60s %lld values differ, max |d| %.3g, max rel %.3g %s", name.c_str(), d.nBins, d.maxAbs, d.maxRel, d.note.c_str()));
    }
    for (const auto& [name, cls] : objB)
        if (!objA.count(name))
        {
            ++nDiff;
            report("new object: " + name);
        }

    if (nDiff == 0)
        std::printf("RESULT: IDENTICAL (%d objects, %d non-histogram objects not compared)\n", nSame, nSkipped);
    else
        std::printf("RESULT: %d of %d objects DIFFER\n", nDiff, nDiff + nSame);
    return nDiff;
}
