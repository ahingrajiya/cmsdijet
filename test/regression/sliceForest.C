// Copy the first n entries of every TTree in a forest (same directory layout) into a small file.
// The forest trees are entry-aligned, so slicing each one the same way keeps the events consistent.
// Usage: root -l -b -q 'sliceForest.C+("in.root", "out.root", 20000)'
#include <TDirectory.h>
#include <TFile.h>
#include <TKey.h>
#include <TTree.h>

#include <iostream>
#include <set>
#include <string>

void sliceForest(const char* inName, const char* outName, long long n)
{
    TFile in(inName, "READ");
    if (in.IsZombie())
    {
        std::cerr << "cannot open " << inName << "\n";
        return;
    }
    TFile out(outName, "RECREATE");
    for (auto* k1 : *in.GetListOfKeys())
    {
        auto* dirKey = static_cast<TKey*>(k1);
        if (std::string(dirKey->GetClassName()) != "TDirectoryFile") continue;
        auto* inDir = static_cast<TDirectory*>(dirKey->ReadObj());
        auto* outDir = out.mkdir(dirKey->GetName());
        std::set<std::string> done;  // keys are ordered newest cycle first
        for (auto* k2 : *inDir->GetListOfKeys())
        {
            auto* key = static_cast<TKey*>(k2);
            if (!done.insert(key->GetName()).second) continue;
            auto* tree = dynamic_cast<TTree*>(key->ReadObj());
            if (!tree) continue;
            outDir->cd();
            auto* copy = tree->CloneTree(std::min(n, tree->GetEntries()));
            copy->Write();
            std::cout << dirKey->GetName() << "/" << key->GetName() << " " << copy->GetEntries() << "\n";
            delete copy;
            delete tree;
        }
    }
    out.Close();
}
