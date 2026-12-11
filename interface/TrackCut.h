/**
 * @file TrackCut.h
 * @author Abhishek Hingrajiya (abhi.h123@gmail.com)
 * @brief Track cuts
 * @version 0.1
 * @date 2024-08-28
 *
 * @copyright Copyright (c) 2024
 *
 */

#ifndef TrackCut_h
#define TrackCut_h

// Jet Analysis header
#include "GenTrack.h"
#include "Track.h"

// ROOT Headers
#include "Rtypes.h"

// C++ Headers
#include <limits>

/// @brief Track selection applied by the reader to reconstructed and generated tracks
class TrackCut
{
   public:
    ///@brief Constructor
    TrackCut() = default;
    ///@brief Destructor
    virtual ~TrackCut() = default;

    //
    // Setters
    //

    ///@brief Track pT range (low, hi] (generated tracks: [low, hi])
    void setPt(double low, double hi)
    {
        fTrackPt[0] = low;
        fTrackPt[1] = hi;
    }
    ///@brief Track eta range [low, hi]
    void setEta(double low, double hi)
    {
        fTrackEta[0] = low;
        fTrackEta[1] = hi;
    }
    ///@brief Maximum |dxy / dxy error| to the vertex
    void setDXY(double dxy) { fTrackDXY = dxy; }
    ///@brief Maximum |dz / dz error| to the vertex
    void setDZ(double dz) { fTrackDZ = dz; }
    ///@brief Maximum relative pT error
    void setPtErr(double pterr) { fPtError = pterr; }
    ///@brief Use Charged tracks
    void setCharge() { fCharge = true; }
    ///@brief Use High Purity tracks
    void setHighPurity() { fHighPurity = true; }
    ///@brief Use Calo Matching (needs ForestConfig::readTrackQuality)
    void setCaloMatching() { fCaloMatching = true; }
    ///@brief Use Chi2 cut (needs ForestConfig::readTrackQuality)
    void setChi2() { fChi2 = true; }
    ///@brief Use Nhits cut (needs ForestConfig::readTrackQuality)
    void setNHits() { fNHits = true; }
    ///@brief Use MVA and Algo (needs ForestConfig::readTrackQuality)
    void setMVAAlgo() { fMVAAlgo = true; }
    ///@brief Set Verbose mode
    void setVerbose() { fVerbose = true; }
    ///@brief A cut on chi2, hits, calorimeter matching or MVA is set: the reader must read the track-quality branches
    bool needsTrackQuality() const { return fChi2 || fNHits || fCaloMatching || fMVAAlgo; }
    ///@brief Report all the cuts
    void report();
    ///@brief Check if reco track passes the cut
    virtual bool pass(const Track& track);
    ///@brief Check if gen track passes the cut
    virtual bool pass(const GenTrack& track);

   private:
    ///@brief Track Pt
    double fTrackPt[2]{0., 1e8};
    ///@brief Track Eta
    double fTrackEta[2]{-2.4, 2.4};
    ///@brief Associated vertex xy cut
    double fTrackDXY{3.0};
    ///@brief Associated vertex z cut
    double fTrackDZ{3.};
    ///@brief High Purity Tracks
    bool fHighPurity{false};
    ///@brief Track Pt Error
    double fPtError{0.1};
    ///@brief Only Changed Track
    bool fCharge{false};
    ///@brief Calorimeter cuts
    bool fCaloMatching{false};
    ///@brief Chisqure cut
    bool fChi2{false};
    ///@brief NHits cut
    bool fNHits{false};
    ///@brief Verbose Mode
    bool fVerbose{false};
    ///@brief Use Track MVA and Algo
    bool fMVAAlgo{false};

    ClassDef(TrackCut, 0)
};

#endif