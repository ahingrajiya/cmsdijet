/**
 * @file Manager.cc
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Program manager - main entry point to the framework
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

// Jet analysis headers
#include "../interface/Manager.h"

#include "../interface/Event.h"
#include "../interface/Log.h"

ClassImp(Manager)

    //________________
    Manager::Manager() : fEventsInChain{0}
{
    /* empty */
}

//________________
// Deletes the analyses, then the reader (members in reverse order of declaration)
Manager::~Manager() = default;

//________________
void Manager::init()
{
    if (fEventReader)
    {
        fEventReader->report();
        fEventReader->init();
    }

    fEventsInChain = fEventReader->nEventsTotal();

    for (const auto& analysis : fAnalysisCollection)
    {
        analysis->init();
    }
}

//________________
void Manager::finish()
{
    if (fEventReader)
    {
        fEventReader->finish();
    }

    for (const auto& analysis : fAnalysisCollection)
    {
        analysis->finish();
    }
}

//________________
void Manager::performAnalysis()
{
    // Loop over all events available
    for (long long iEvent = 0; iEvent < fEventsInChain; iEvent++)
    {
        // std::cout << "=================================" << std::endl;
        // Deleted at the end of the iteration
        const std::unique_ptr<Event> currentEvent = fEventReader->returnEvent();

        if (!currentEvent)
        {
            if (fEventReader->status() != 0)
            {
                Log::error("Manager::performAnalysis", "the reader returned status ", fEventReader->status(), ": stopping the event loop");
                break;
            }
        }  // if ( !currentEvent)
        else
        {
            // Perform data processing by all analyses
            for (const auto& analysis : fAnalysisCollection)
            {
                analysis->processEvent(currentEvent.get());
            }
        }
    }  // for (long long iEvent=0; iEvent<fEventsInChain; iEvent++)
}

//________________
void Manager::report()
{
    std::cout << "Reporting from analysis manager" << std::endl;
}
