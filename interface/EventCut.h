/**
 * @file EventCut.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Example of the event cut
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef EventCut_h
#define EventCut_h

// Jet analysis headers
#include "Event.h"

// ROOT headers
#include "Rtypes.h"
#include "TString.h"

// C++ headers
#include <iostream>
#include <limits>

//________________
/// @brief Event selection applied by the reader: an event is kept when it passes every cut (all open by default)
class EventCut
{
   public:
    /// @brief Base constructor
    EventCut() = default;
    /// @brief Destructor
    virtual ~EventCut() = default;

    //
    // Setters
    //

    /// @brief Vertex z range [lo, hi] (cm)
    void setVz(double lo = -1e9, double hi = 1e9)
    {
        fVz[0] = lo;
        fVz[1] = hi;
    }
    /// @brief hiBin range [lo, hi], required of the hiBin and of the shifted hiBin
    void setHiBin(short lo = -10000, short hi = 10000)
    {
        fHiBin[0] = lo;
        fHiBin[1] = hi;
    }
    /// @brief Centrality range [lo, hi] in % (Event::centrality(), from the hiBin)
    void setCentrality(double lo = -1000, double hi = 1000)
    {
        fCentVal[0] = lo;
        fCentVal[1] = hi;
    }
    /// @brief Luminosity-section range [lo, hi]
    void setLumi(unsigned int lo = 0, unsigned int hi = std::numeric_limits<unsigned int>::max())
    {
        fLumi[0] = lo;
        fLumi[1] = hi;
    }
    /// @brief pT-hat range (lo, hi]; events without pT hat (pT hat < 0, data) pass
    void setPtHat(double lo = -1e9, double hi = 1e9)
    {
        fPtHat[0] = lo;
        fPtHat[1] = hi;
    }
    /// @brief pT-hat weight range [lo, hi]; events without pT hat (pT hat < 0, data) pass
    void setPtHatWeight(double lo = -1e9, double hi = 1e9)
    {
        fPtHatWeight[0] = lo;
        fPtHatWeight[1] = hi;
    }
    /// @brief Multiplicity range [lo, hi]
    void setMultiplicity(int lo = 0, int hi = 5000)
    {
        fMultiplicity[0] = lo;
        fMultiplicity[1] = hi;
    }
    /// @brief Range [lo, hi] of the number of reconstructed non-fake primary vertices. Needs ForestConfig::countVertices;
    /// events whose vertices were not counted fail this cut once it is set
    void setNVertices(int lo = 1, int hi = 1)
    {
        fNVertices[0] = lo;
        fNVertices[1] = hi;
        fUseNVerticesCut = true;
    }
    /// @brief Print each cut decision for every event
    void setVerbose() { fVerbose = true; }

    /// @brief Print the cut values
    void report();
    /// @brief Check if the event passes every cut; counts passed and failed events
    virtual bool pass(const Event& event);
    /// @brief Events that passed pass() so far
    long long eventsPassed() const { return fEventsPassed; }
    /// @brief Events that failed pass() so far
    long long eventsFailed() const { return fEventsFailed; }

   private:
    /// @brief Vertex z interval
    double fVz[2]{-1e9, 1e9};
    /// @brief Cut on HiBin
    short fHiBin[2]{-1000, 1000};
    /// @brief Cut on centrality values (assuming 0.5% centrality step from 0-100%)
    double fCentVal[2]{-1000, 1000};
    /// @brief Cut on luminosity value
    unsigned int fLumi[2]{0, std::numeric_limits<unsigned int>::max()};
    /// @brief PtHat cut
    double fPtHat[2]{-1e9, 1e9};
    /// @brief Event weight cut
    double fPtHatWeight[2]{-1e9, 1e9};
    /// @brief  Print information each time
    bool fVerbose{false};
    /// @brief Multiplicity cut
    int fMultiplicity[2]{-5000, 5000};
    /// @brief Cut on the number of reconstructed non-fake primary vertices
    int fNVertices[2]{0, 1000000};
    /// @brief Apply the cut on the number of vertices (set by setNVertices)
    bool fUseNVerticesCut{false};

    /// @brief Number of events passed cut
    long long fEventsPassed{0};
    /// @brief Number of events failed cut
    long long fEventsFailed{0};

    ClassDef(EventCut, 0)
};

#endif