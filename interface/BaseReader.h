/**
 * @file BaseReader.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Base class for event readers
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef BaseReader_h
#define BaseReader_h

// ROOT headers
#include "Rtypes.h"
#include "TObject.h"
#include "TString.h"

// JetAnalysis headers
#include "Event.h"

// C++ headers
#include <iostream>
#include <memory>

//_________________
class BaseReader
{
   public:
    /// @brief Default constructor
    BaseReader();
    /// @brief Destructor
    virtual ~BaseReader() { /* empty */ }

    /// @brief Read the next event
    /// @return The event, owned by the caller; nullptr if it was rejected or could not be read (see status())
    virtual std::unique_ptr<Event> returnEvent() = 0;

    /// @brief Initialize event reader
    /// @return Base return function
    virtual int init()
    {
        std::cout << "BaseReader::init() - Do nothing\n";
        return 0;
    }

    /// @brief Finish reading
    virtual void finish() { /* empty*/ }

    /// @brief Return reader status
    /// @return 0 - good, else - bad
    int status() const { return fReaderStatus; }

    /// @brief Report reader status including cuts
    virtual void report();

    virtual long long nEventsTotal() const { return 0; }

   protected:
    /// @brief Reader status. 0 - good, 1 - error, 2 - EOF
    int fReaderStatus;

    ClassDef(BaseReader, 0)
};

#endif  // #define BaseReader_h