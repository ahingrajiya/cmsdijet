/**
 * @file Collections.h
 * @author Grigory Nigmatkulov (you@domain.com)
 * @brief Header that contains definition of collection wrappers
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef Collections_h
#define Collections_h

// Jeta analysis headers
#include "BaseAnalysis.h"
#include "GenJet.h"
#include "GenTrack.h"
#include "RecoJet.h"
#include "Track.h"

// C++ headers
#include <memory>
#include <vector>

// Analysis collection (Manager owns the analyses)
typedef std::vector<std::unique_ptr<BaseAnalysis>> AnalysisCollection;
typedef AnalysisCollection::iterator AnalysisIterator;

// The collections of an Event, which holds its jets and tracks by value. The iterators are read-only: the analyses
// only read the event (BaseAnalysis::processEvent takes a const Event*)

// Particle flow jet collection
typedef std::vector<RecoJet> RecoJetCollection;
typedef RecoJetCollection::const_iterator RecoJetIterator;

// Generated jet collection
typedef std::vector<GenJet> GenJetCollection;
typedef GenJetCollection::const_iterator GenJetIterator;

// Reconstructed track collection
typedef std::vector<Track> TrackCollection;
typedef TrackCollection::const_iterator TrackIterator;

// Generated track collection
typedef std::vector<GenTrack> GenTrackCollection;
typedef GenTrackCollection::const_iterator GenTrackIterator;

#endif  // #define Collections_h