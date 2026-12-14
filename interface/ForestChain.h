/**
 * @file ForestChain.h
 * @brief The forest trees of the input files, chained and read in step
 *
 * Every tree is chained over the same files, and entry i of each is the same event. Files are checked when they are
 * added (they must open cleanly and hold every tree with as many entries as the event tree), so each file is opened
 * once at setup; the chains get the entry counts and do not open the files again until they read them. An optional
 * tree is read if the first file chained has it (every later file must then have it too) and dropped if not.
 */

#ifndef ForestChain_h
#define ForestChain_h

// ROOT headers
#include "TChain.h"

// C++ headers
#include <memory>
#include <ostream>
#include <string>
#include <vector>

//_________________
class ForestChain
{
   public:
    /// @param trees paths of the trees to read; the first is the event tree (hiEvtAnalyzer/HiTree), which the others must match
    /// @param optionalTrees those of trees (not the event tree) to read only if the first file chained has them
    explicit ForestChain(std::vector<std::string> trees, std::vector<std::string> optionalTrees = {});
    ~ForestChain();
    /// @brief Not copyable: the chains hold the addresses of the readers' buffers
    ForestChain(const ForestChain&) = delete;
    ForestChain& operator=(const ForestChain&) = delete;

    /// @brief Add input: one ROOT file (name ending in .root; wildcards allowed), or a text file listing one file per line.
    /// A list line is "path [anything]": the first word is the path, lines whose path does not contain .root (comments, blank
    /// lines) are ignored, and listPrefix (an xrootd redirector) goes in front of each path. A single file gets no prefix.
    /// A file is skipped, with the reason printed, if it cannot be opened, is a zombie or was recovered, has no keys, lacks a
    /// tree, or has a tree with another number of entries than the event tree; a file without events is left out.
    /// Throws std::runtime_error if the list cannot be read or if no file at all is usable.
    void addInput(const std::string& input, const std::string& listPrefix);

    /// @brief Chain of the tree at path, or nullptr if that tree is not read (also an optional tree the input does not have)
    TChain* tree(const std::string& path) const;
    /// @brief Entries in the chained files
    long long entries() const { return fOffsets.back(); }
    /// @brief Files chained
    int nFiles() const { return static_cast<int>(fOffsets.size()) - 1; }

    /// @brief Load entry i (0 <= i < entries(), in any order) of every tree. Returns false if a tree cannot read it; the rest
    /// of that file is then given up: its entries return false without being read
    bool getEntry(long long i);

    /// @brief Files skipped when added, files that could not be read to the end, and entries not read (prints nothing if none)
    void printSummary(std::ostream& out) const;

   private:
    /// @brief Add one file if it passes the checks; false (reason printed and kept) if it does not
    bool addFile(const std::string& file);
    /// @brief Empty if every tree is in f with as many entries as the event tree, otherwise why the file is skipped. Optional
    /// trees not decided yet may be missing: they are listed in missingOptional
    std::string checkTrees(TFile* f, long long& nEntries, std::vector<std::string>& missingOptional) const;
    /// @brief Stop reading an optional tree that the first file chained (file) does not have
    void dropTree(const std::string& path, const std::string& file);

    /// @brief Tree paths (the event tree first) and their chains, in the same order
    std::vector<std::string> fTrees;
    std::vector<std::unique_ptr<TChain>> fChains;
    /// @brief Optional trees until the first file is chained (which decides them), and those it did not have
    std::vector<std::string> fUndecided;
    std::vector<std::string> fDropped;
    /// @brief First entry of each chained file, then the total
    std::vector<long long> fOffsets{0};
    /// @brief Chained files that could not be read to the end
    std::vector<bool> fUnreadable;
    /// @brief Files skipped when added: "path: reason"
    std::vector<std::string> fSkippedFiles;
    /// @brief Files given up while reading, and the entries asked for in them that were not read
    int fFilesFailed{0};
    long long fEntriesNotRead{0};
};

#endif  // #define ForestChain_h
