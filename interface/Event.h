/**
 * @file Event.h
 * @author Grigory Nigmatkulov (gnigmat@uic.edu)
 * @brief Internal event structure of the framework
 * @version 0.1
 * @date 2023-10-19
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef Event_h
#define Event_h

// ROOT headers
#include "Collections.h"
#include "TObject.h"
#include "TString.h"

// C++ headers
#include <iostream>
#include <string>
#include <utility>
#include <vector>

//________________
class Event : public TObject
{
   public:
    /// @brief List of (trigger or skim filter name, decision) pairs
    typedef std::vector<std::pair<std::string, int>> NameValueList;

    /// @brief Default constructor: every field starts at the default given below
    Event() = default;
    /// @brief Destructor: the jets and tracks go with their collections
    virtual ~Event() = default;

    //
    // Setters
    //

    /// @brief Set run index
    void setRunId(unsigned int id) { fRunId = id; }
    /// @brief Set event index
    void setEventId(unsigned long long id) { fEventId = id; }
    /// @brief Set luminosity
    void setLumi(unsigned int lumi) { fLumi = lumi; }
    /// @brief Set vertex z position
    void setVz(float vz) { fVz = vz; }
    /// @brief Set centrality bin (0-200)
    void setHiBin(int hiBin) { fHiBin = hiBin; }
    ///@brief Set Shifted Centrality Bin
    void setHiBinShifted(int hiBinShifted) { fHiBinShifted = hiBinShifted; }
    /// @brief Set ptHat
    void setPtHat(float ptHat) { fPtHat = ptHat; }
    /// @brief Set event weight
    void setPtHatWeight(float w) { fPtHatWeight = w; }
    /// @brief Set reference multiplicity (CMS way)
    void setMultiplicity(int mult) { fMult = (unsigned short)mult; }
    /// @brief Set generated multiplicity
    void setGenMultiplicity(int genMult) { fGenMult = (unsigned short)genMult; }
    /// @brief Set the flag that generated jet collection is filled to true
    void setGenJetCollectionIsFilled() { fGenJetsCollectionIsFilled = true; }
    /// @brief Set event number in the process
    void setEventNumber(long long eventNumber) { fEventNumber = eventNumber; }
    /// @brief Set trigger names and values
    void setTriggerNameAndValue(NameValueList triggerNameValuePair) { fTriggerNamesAndValues = std::move(triggerNameValuePair); }
    /// @brief Set skim filter names and values
    void setSkimFilterNameAndValue(NameValueList filterNameValuePair) { fSkimFilterNamesAndValues = std::move(filterNameValuePair); }
    /// @brief Set HiHFPlus
    void setHiHFPlus(float hiHFPlus) { fHiHFPlus = hiHFPlus; }
    /// @brief Set HiHFMinus
    void setHiHFMinus(float hiHFMinus) { fHiHFMinus = hiHFMinus; }
    ///@brief Set Corrected Multiplicity
    void setCorrectedNtrkoff(int corrNtrkoff) { fCorrectedNtrkoff = corrNtrkoff; }
    /// @brief Set Subevent Multiplicity
    void setSubEventMultiplicity(int subEventMult) { fSubEventMultiplicity = subEventMult; }
    ///@brief Set PYTHIA Multiplicity
    void setPYTHIAMultiplicity(int pythiaMult) { fPYTHIAMultiplicity = pythiaMult; }
    ///@brief Set HiHFPF
    void setHiHFPF(float hiHFPF) { fHiHFPF = hiHFPF; }
    /// @brief set Impact parameter
    void setImpactPara(float impactPara) { fImpactParameter = impactPara; }
    /// @brief Set number of reconstructed non-fake primary vertices
    void setNVertices(int n) { fNVertices = n; }

    /// @brief  Print event information
    void print() const;

    //
    // Getters
    //

    /// @brief Return run index
    unsigned int runId() const { return fRunId; }
    /// @brief Return event index
    unsigned long long eventId() const { return fEventId; }
    /// @brief Return luminosity
    unsigned int lumi() const { return fLumi; }
    /// @brief Return vertex z
    float vz() const { return fVz; }
    /// @brief Return hiBin bin
    int hiBin() const { return (int)fHiBin; }
    /// @brief Return hiBin bin for PYTHIA+HYDJET. This hiBin is -5% shifted to match multiplicity
    /// distribution with MB PbPb data
    int hiBinWithShift() const { return (fHiBinShifted); }
    /// @brief Return centrality bin
    double centrality() const { return (fHiBin < 0) ? -5 : 100. - double(200 - fHiBin) * 0.5; }
    /// @brief Return ptHat
    float ptHat() const { return fPtHat; }
    /// @brief Return event weight
    float ptHatWeight() const { return fPtHatWeight; }
    /// @brief Return reference multiplicity (CMS way). It is 10 unless the tracks or the OO skim set it
    int multiplicity() const { return (int)fMult; }
    /// @brief Return gen multiplicity (CMS way)
    int genMultiplicity() const { return (int)fGenMult; }
    /// @brief Return if generated jet collection filled
    bool isGenJetCollectionFilled() const { return fGenJetsCollectionIsFilled; }
    /// @brief Return number of particle flow jets
    unsigned int numberOfRecoJets() const { return this->recoJetCollection()->size(); }
    /// @brief Return number of generated jets
    unsigned int numberOfGenJets() const { return this->genJetCollection()->size(); }
    /// @brief Return event number in the process
    long long eventNumber() const { return fEventNumber; }
    /// @brief Return HiHFPlus
    float hiHFPlus() const { return fHiHFPlus; }
    /// @brief Return HiHFMinus
    float hiHFMinus() const { return fHiHFMinus; }
    ///@brief Return Corrected Ntrkoff
    int correctedNtrkoff() const { return fCorrectedNtrkoff; }
    /// @brief Return Subevent Multiplicity
    int subEventMultiplicity() const { return fSubEventMultiplicity; }
    ///@brief Return PYTHIA Multiplicity
    int pythiaMultiplicity() const { return fPYTHIAMultiplicity; }
    /// @brief Rerturns impact parameter
    float impactParameter() const { return fImpactParameter; }
    /// @brief Return number of reconstructed non-fake primary vertices (-1 if not read, see ForestReader::useVertexCount)
    int nVertices() const { return fNVertices; }
    ///@brief Return HiHFPF
    float hiHFPF() const { return fHiHFPF; }
    /// @brief Return pointer to a collection of tracks. The event owns the collections and their elements: the non-const
    /// accessors are for filling the event (the reader), the const ones for reading it (the analyses)
    TrackCollection* trackCollection() { return &fTrackCollection; }
    const TrackCollection* trackCollection() const { return &fTrackCollection; }
    /// @brief Return pointer to a collection of MC tracks
    GenTrackCollection* genTrackCollection() { return &fGenTrackCollection; }
    const GenTrackCollection* genTrackCollection() const { return &fGenTrackCollection; }
    /// @brief Return pointer to a collection of reco jets
    RecoJetCollection* recoJetCollection() { return &fRecoJetCollection; }
    const RecoJetCollection* recoJetCollection() const { return &fRecoJetCollection; }
    /// @brief Return pointer to a collection of generated jets
    GenJetCollection* genJetCollection() { return &fGenJetCollection; }
    const GenJetCollection* genJetCollection() const { return &fGenJetCollection; }
    /// @brief Return trigger names and values (a reference: no copy)
    const NameValueList& triggerNamesAndValues() const { return fTriggerNamesAndValues; }
    /// @brief Return skim filter names and values (a reference: no copy)
    const NameValueList& skimFilterNamesAndValues() const { return fSkimFilterNamesAndValues; }

   private:
    /// @brief Run index
    unsigned int fRunId{0};
    /// @brief Event index
    unsigned long long fEventId{0};
    /// @brief Luminosity value
    unsigned int fLumi{0};
    /// @brief Vertex z position
    float fVz{0};
    /// @brief Centrality bin
    short fHiBin{-1};
    ///@brief Shifted Centrality Bin
    short fHiBinShifted{-10};
    /// @brief pthat sclaing
    float fPtHat{-1};
    /// @brief Event weight scaling
    float fPtHatWeight{-1};
    /// @brief Reference charged track multiplicity (CMS way)
    unsigned short fMult{10};
    /// @brief Reference Gen Charged track multiplicity (CMS way)
    unsigned short fGenMult{0};
    /// @brief Subevent Multiplicity
    int fSubEventMultiplicity{-1};
    ///@brief PYTHIA Multiplicity
    int fPYTHIAMultiplicity{-1};
    ///@brief Corrected Ntrkoff
    int fCorrectedNtrkoff{0};
    /// @brief Check if collection of generated jets is filled
    bool fGenJetsCollectionIsFilled{false};
    ///@brief Event number in the process
    long long fEventNumber{0};
    ///@brief Hi FOrward Calorimeter positive eta energy
    float fHiHFPlus{0};
    ///@brief Hi Forward Calorimeter negative eta energy
    float fHiHFMinus{0};
    ///@brief HiHFPF
    float fHiHFPF{0.};
    ///@brief Trigger name and triggervalue vector for event
    NameValueList fTriggerNamesAndValues;
    ///@brief Skim filter name and filter value vector for event
    NameValueList fSkimFilterNamesAndValues;
    /// @brief Impact parameter
    float fImpactParameter{-1.};
    /// @brief Number of reconstructed non-fake primary vertices (-1 if not read)
    int fNVertices{-1};

    /// @brief Reco jet collection
    RecoJetCollection fRecoJetCollection;  //!
    /// @brief Generated jet collection
    GenJetCollection fGenJetCollection;  //!

    /// @brief Track collection
    TrackCollection fTrackCollection;  //!
    /// @brief MC track collection
    GenTrackCollection fGenTrackCollection;  //!

    ClassDef(Event, 3)
};

#endif  // #define Event_h