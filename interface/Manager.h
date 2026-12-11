/**
 * @file Manager.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Program manager - main entry point to the framework
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef Manager_h
#define Manager_h

// Jet analysis headers
#include "BaseAnalysis.h"
#include "BaseReader.h"
#include "Collections.h"

// ROOT headers
#include "Rtypes.h"
#include "TObject.h"

// C++ headers
#include <memory>
#include <utility>

//________________
class Manager
{
   public:
    /// @brief Constructor
    Manager();
    /// @brief Destructor
    virtual ~Manager();

    /// @brief Initialize all objects used
    void init();
    /// @brief Run analysis over events
    void performAnalysis();
    /// @brief Finish
    void finish();

    /// @brief Report details
    void report();

    /// @brief Add analysis to the collection; the manager owns it
    void addAnalysis(std::unique_ptr<BaseAnalysis> ana) { fAnalysisCollection.push_back(std::move(ana)); }
    /// @brief Set event reader; the manager owns it
    void setEventReader(std::unique_ptr<BaseReader> reader) { fEventReader = std::move(reader); }

   private:
    /// @brief Event reader. Declared before the analyses, so that they are deleted first (they may use the reader)
    std::unique_ptr<BaseReader> fEventReader;  //!
    /// @brief Analysis collection
    AnalysisCollection fAnalysisCollection;  //!
    /// Number of events in input
    long long fEventsInChain;

    ClassDef(Manager, 0)
};

#endif  // #define ANALYSISMANAGER_H