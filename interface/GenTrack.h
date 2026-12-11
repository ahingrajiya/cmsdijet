/**
 * @file GenTrack.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Generated track description
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef GenTrack_h
#define GenTrack_h

// JetAnalysis headers
#include "BaseTrack.h"

//_________________
/// @brief Generated particle (a plain value type, see BaseTrack)
class GenTrack : public BaseTrack
{
   public:
    /// Setter

    ///@brief Set Particle Identification
    void setTrackPDGID(int pdg) { fPDGID = pdg; }
    ///@brief Set Subevent
    void setTrackSube(char sube) { fSube = sube; }
    ///@brief Print parameters of tracks
    void print() const;

    // Getter

    ///@brief Get PDGID
    int TrackPDGID() const { return fPDGID; }
    ///@brief Get Sube
    char TrackSube() const { return fSube; }

   private:
    ///@brief Particle ID
    int fPDGID{0};
    ///@brief Subevent Identification
    char fSube{0};
};

#endif  // #define GenTrack_h