/**
 * @file Track.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Track class description
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef Track_h
#define Track_h

// JetAnalysis headers
#include "BaseTrack.h"

//________________
/// @brief Reconstructed track (a plain value type, see BaseTrack)
class Track : public BaseTrack
{
   public:
    /// Setter

    /// @brief Set High Purity
    void setTrackHighPurity(bool highpurity) { fHighPurity = highpurity; }
    ///@brief Set AssociatedVertex XY
    void setTrackDxy(float vertexDxy) { fVertexDxy = vertexDxy; }
    ///@brief Set Associated Vertex XY Errors
    void setTrackDxyErr(float vertexDxyErr) { fVertexDxyErr = vertexDxyErr; }
    ///@brief Set Associated Vertex Z
    void setTrackDz(float vertexDz) { fVertexDz = vertexDz; }
    ///@brief Set Associated Vertex Z Errors
    void setTrackDzErr(float vertexDzErr) { fVertexDzErr = vertexDzErr; }
    ///@brief Set Hadronic Calorimeter energy
    void setTrackpfHcal(float trkpfHcal) { fTrkpfHcal = trkpfHcal; }
    ///@brief Set Electromagnetic Calorimeter Energy
    void setTrackpfEcal(float trkpfEcal) { fTrkpfEcal = trkpfEcal; }
    ///@brief Set Number of Hits
    void setTrackNHits(unsigned char trkNHits) { fTrkNHits = trkNHits; }
    ///@brief Set Normalized Chi2
    void setTrackChi2(float trkNormChi2) { fTrkNormChi2 = trkNormChi2; }
    ///@brief Set Number of Layers
    void setTrackNLayers(unsigned char trkNLayers) { fTrkNLayers = trkNLayers; }
    ///@brief Set Number of degrees of freedom in track fitting
    void setTrackNDOF(unsigned char trkNDOF) { fTrkNDOF = trkNDOF; }
    ///@brief Set Track MVA
    void setTrackMVA(float trkMVA) { fTrkMVA = trkMVA; }
    ///@brief Set Track Algortihms
    void setTrackAlgo(unsigned char trkAlgo) { fTrkAlgo = trkAlgo; }
    ///@brief Set Track Pt Error
    void setTrackPtErr(float trkPtErr) { fTrkPtErr = trkPtErr; }

    /// Getter

    /// Get High Purity
    bool TrackHighPurity() const { return fHighPurity; }
    /// Get Track Pt Error
    float TrackPtErro() const { return fTrkPtErr; }
    /// Get Associated vertex XY
    float TrackVertexDxy() const { return fVertexDxy; }
    /// Get Associated vertex XY Error
    float TrackVertexDxyErr() const { return fVertexDxyErr; }
    /// Get Associated vertex Z
    float TrackVertexDz() const { return fVertexDz; }
    /// Get Associated vertex Z Error
    float TrackVertexDzErr() const { return fVertexDzErr; }
    /// Get Hadronic Calorimeter Energy
    float TrackpfHcal() const { return fTrkpfHcal; }
    /// Get Electromagentic Calorimeter Energy
    float TrackpfEcal() const { return fTrkpfEcal; }
    /// Get Number of Hits
    char TrackNhits() const { return fTrkNHits; }
    /// Get Normalized Chi2
    float TrackChi2() const { return fTrkNormChi2; }
    /// Get Number of Layers
    char TrackNLayers() const { return fTrkNLayers; }
    /// Get Track NDOF
    unsigned char TrackNDOF() const { return fTrkNDOF; }
    /// Get Track MVA
    float TrackMVA() const { return fTrkMVA; }
    /// Get Track Algo
    unsigned char TrackAlgo() const { return fTrkAlgo; }

   private:
    ///@brief High Purity tracks
    bool fHighPurity{false};
    ///@brief Track Pt Error
    float fTrkPtErr{0.};
    ///@brief Associated Vertex XY
    float fVertexDxy{0.};
    /// @brief Assocoaited Vertex XY Error
    float fVertexDxyErr{0.};
    /// @brief Associated Vertex Z
    float fVertexDz{0.};
    ///@brief Associated Vertex Z Error
    float fVertexDzErr{0.};
    ///@brief Hadronic Calorimeter energy
    float fTrkpfHcal{0.};
    ///@brief ElectroMagnetic Calorimeter
    float fTrkpfEcal{0.};
    ///@brief Number of hits
    unsigned char fTrkNHits{0};
    ///@brief Normalized Chi2
    float fTrkNormChi2{0.};
    ///@brief Number of Layers
    unsigned char fTrkNLayers{0};
    ///@brief Number of degrees of freedom
    unsigned char fTrkNDOF{0};
    ///@brief Track MVA for each step
    float fTrkMVA{0.};
    ///@brief Track algorithms/step
    unsigned char fTrkAlgo{0};
};

#endif  // #define Track_h