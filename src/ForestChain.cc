/**
 * @file ForestChain.cc
 * @brief The forest trees of the input files, chained and read in step
 */

#include "../interface/ForestChain.h"

#include "../interface/Log.h"

// ROOT headers
#include "TFile.h"
#include "TTree.h"

// C++ headers
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

//_________________
ForestChain::ForestChain(std::vector<std::string> trees, std::vector<std::string> optionalTrees) : fTrees{std::move(trees)}, fUndecided{std::move(optionalTrees)}
{
    if (fTrees.empty()) throw std::invalid_argument("ForestChain: no tree to read");
    for (const std::string& path : fUndecided)
    {
        if (std::find(fTrees.begin() + 1, fTrees.end(), path) == fTrees.end())
            throw std::invalid_argument("ForestChain: optional tree " + path + " is not one of the trees read (or is the event tree)");
    }
    for (const std::string& path : fTrees) fChains.push_back(std::make_unique<TChain>(path.c_str()));
}

//_________________
ForestChain::~ForestChain() = default;

//_________________
TChain* ForestChain::tree(const std::string& path) const
{
    const auto it = std::find(fTrees.begin(), fTrees.end(), path);
    return it == fTrees.end() ? nullptr : fChains[it - fTrees.begin()].get();
}

//_________________
void ForestChain::addInput(const std::string& input, const std::string& listPrefix)
{
    std::cout << "ForestChain: trees read in step:";
    for (const std::string& path : fTrees)
    {
        std::cout << " " << path;
        if (std::find(fUndecided.begin(), fUndecided.end(), path) != fUndecided.end()) std::cout << " (optional)";
    }
    std::cout << std::endl;
    std::cout << "ForestChain: input " << input << std::endl;

    std::vector<std::string> files;
    const bool rootFile = input.size() > 5 && input.compare(input.size() - 5, 5, ".root") == 0;
    if (rootFile)
    {
        // TChain::Add expands wildcards (without opening the files); the files are checked one by one below
        TChain names(fTrees.front().c_str());
        names.Add(input.c_str());
        for (const TObject* element : *names.GetListOfFiles()) files.push_back(element->GetTitle());
        if (files.empty()) fSkippedFiles.push_back(input + ": no file matches");
    }
    else
    {
        std::ifstream list(input);
        if (!list) throw std::runtime_error("ForestChain: cannot read the file list " + input);
        std::string line;
        while (std::getline(list, line))
        {
            // "path [anything]", e.g. "path nEvents" from our job scripts: only the first word is used
            std::istringstream words(line);
            std::string path;
            words >> path;
            if (path.empty() || path[0] == '#' || path.find(".root") == std::string::npos) continue;
            files.push_back(listPrefix + path);
        }
    }

    int added = 0;
    for (const std::string& file : files) added += addFile(file);

    // Every chain was given the entry count of each file, so they must all split their entries alike
    for (const auto& chain : fChains)
    {
        bool same = (chain->GetNtrees() == nFiles());
        for (int k = 0; same && k <= nFiles(); ++k) same = (chain->GetTreeOffset()[k] == fOffsets[k]);
        if (!same) throw std::logic_error(std::string("ForestChain: ") + chain->GetName() + " does not split its entries over the files like the event tree");
    }

    std::cout << "ForestChain: " << added << " of " << files.size() << " file(s) chained, " << entries() << " entries in all" << std::endl;
    if (nFiles() == 0)
    {
        std::ostringstream why;
        why << "ForestChain: no usable file in " << input;
        for (const std::string& s : fSkippedFiles) why << "\n  " << s;
        throw std::runtime_error(why.str());
    }
}

//_________________
bool ForestChain::addFile(const std::string& file)
{
    std::string reason;
    long long nEntries = 0;
    std::vector<std::string> missingOptional;
    {
        std::unique_ptr<TFile> f{TFile::Open(file.c_str())};
        if (!f || f->IsZombie())
            reason = "cannot be opened";
        else if (f->TestBit(TFile::kRecovered))
            reason = "was not closed properly (recovered)";
        else if (f->GetNkeys() == 0)
            reason = "has no keys";
        else
            reason = checkTrees(f.get(), nEntries, missingOptional);
    }
    if (!reason.empty())
    {
        Log::warning("ForestChain", "skipping ", file, ": ", reason);
        fSkippedFiles.push_back(file + ": " + reason);
        return false;
    }
    if (nEntries == 0)
    {
        // TChain leaves out a file added with 0 entries anyway
        std::cout << "Leaving out " << file << ": no events" << std::endl;
        return false;
    }
    // The first file chained decides the optional trees: read if it has them (then every later file must have them too)
    for (const std::string& path : missingOptional) dropTree(path, file);
    fUndecided.clear();
    std::cout << "Adding file to chain: " << file << std::endl;
    // With the entry count given, the chains do not open the file until they read it
    for (const auto& chain : fChains) chain->AddFile(file.c_str(), nEntries);
    fOffsets.push_back(fOffsets.back() + nEntries);
    fUnreadable.push_back(false);
    return true;
}

//_________________
std::string ForestChain::checkTrees(TFile* f, long long& nEntries, std::vector<std::string>& missingOptional) const
{
    const auto* evt = dynamic_cast<TTree*>(f->Get(fTrees.front().c_str()));
    if (!evt) return "no " + fTrees.front();
    nEntries = evt->GetEntries();
    for (std::size_t k = 1; k < fTrees.size(); ++k)
    {
        const auto* t = dynamic_cast<TTree*>(f->Get(fTrees[k].c_str()));
        if (!t && std::find(fUndecided.begin(), fUndecided.end(), fTrees[k]) != fUndecided.end())
        {
            missingOptional.push_back(fTrees[k]);
            continue;
        }
        if (!t) return fTrees[k] + " missing";
        if (t->GetEntries() != nEntries) return fTrees[k] + " has " + std::to_string(t->GetEntries()) + " entries, " + fTrees.front() + " " + std::to_string(nEntries);
    }
    return "";
}

//_________________
void ForestChain::dropTree(const std::string& path, const std::string& file)
{
    const auto it = std::find(fTrees.begin(), fTrees.end(), path);
    fChains.erase(fChains.begin() + (it - fTrees.begin()));
    fTrees.erase(it);
    fDropped.push_back(path);
    Log::warning("ForestChain", "the first file chained has no ", path, ": that optional tree is not read (", file, ")");
}

//_________________
bool ForestChain::getEntry(const long long i)
{
    if (i < 0 || i >= entries()) throw std::out_of_range("ForestChain::getEntry: entry " + std::to_string(i) + " of " + std::to_string(entries()));
    const int file = static_cast<int>(std::upper_bound(fOffsets.begin(), fOffsets.end(), i) - fOffsets.begin()) - 1;
    if (fUnreadable[file])
    {
        ++fEntriesNotRead;
        return false;
    }
    const long long local = i - fOffsets[file];
    // Each chain reads through its own file offsets: a chain that finds another entry count in a file when it opens it
    // shifts every later file, so one common entry number could give another event's jets.
    // GetEntry returns 0 if the entry or its file cannot be loaded and -1 on an I/O error.
    for (const auto& chain : fChains)
    {
        if (chain->GetEntry(chain->GetTreeOffset()[file] + local) > 0 && chain->GetTreeNumber() == file) continue;
        fUnreadable[file] = true;
        ++fFilesFailed;
        ++fEntriesNotRead;
        Log::warning("ForestChain", "SKIPPED FILE ", fChains.front()->GetListOfFiles()->At(file)->GetTitle(), ": ", chain->GetName(), " cannot read entry ", local,
                     "; entries ", local, "-", fOffsets[file + 1] - fOffsets[file] - 1, " of the file are not read");
        return false;
    }
    return true;
}

//_________________
void ForestChain::printSummary(std::ostream& out) const
{
    for (const std::string& path : fDropped) out << "ForestChain: optional tree " << path << " not read: the input does not have it\n";
    if (!fSkippedFiles.empty())
    {
        out << "ForestChain: " << fSkippedFiles.size() << " input file(s) skipped when added:\n";
        for (const std::string& s : fSkippedFiles) out << "  " << s << "\n";
    }
    if (fFilesFailed)
        out << "ForestChain: " << fFilesFailed << " file(s) could not be read to the end, " << fEntriesNotRead
            << " entries asked for were not read (see SKIPPED FILE above)\n";
    out << std::flush;
}
