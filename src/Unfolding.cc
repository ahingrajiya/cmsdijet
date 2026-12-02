#include "../interface/Unfolding.h"

#include <stdexcept>

Unfolding::Unfolding()
{
}

Unfolding::~Unfolding()
{
}

std::vector<TH1D*> Unfolding::unflattenHistogram(std::vector<double> ptBins, std::vector<double> xjBins, TH1D* flattenedHist, std::string name)
{
    std::vector<TH1D*> xjhistos;
    xjhistos.clear();
    int nptbins = ptBins.size() - 1;

    for (int i = 0; i < nptbins; ++i)
    {
        TH1D* xjhist = new TH1D(Form("%s_xj_histo_%i_%i", name.c_str(), (int)ptBins[i], (int)ptBins[i + 1]),
                                Form("Xj Histo for Pt %i to %i", (int)ptBins[i], (int)ptBins[i + 1]), xjBins.size() - 1, xjBins.data());

        xjhistos.push_back(xjhist);
    }

    for (int i = 1; i < flattenedHist->GetNbinsX() + 1; ++i)
    {
        float bincont = flattenedHist->GetBinContent(i);
        float binerr = flattenedHist->GetBinError(i);
        int histo_num = (i - 1) % nptbins;
        xjhistos[histo_num]->SetBinContent((int)(i / nptbins) + 1, bincont);

        xjhistos[histo_num]->SetBinError((int)(i / nptbins) + 1, binerr);
    }
    return xjhistos;
}

TH1D* Unfolding::unfold(RooUnfoldResponse* response, TH1D* measured, TH1D* purity, TH1D* efficiency, int iteration)
{
    TH1D* toUnfold = (TH1D*)measured->Clone("toUnfold");
    toUnfold->Multiply(purity);
    RooUnfoldBayes unfold(response, toUnfold, iteration);
    TH1D* unfolded = (TH1D*)unfold.Hunfold(RooUnfold::kCovariance)->Clone("unfolded");
    unfolded->Multiply(efficiency);
    return unfolded;
}

void Unfolding::readHistograms(TFile* mcIn, TFile* dataIn, bool validation)
{
    if (validation)
    {
        hResponseMatrix3D[0] = (TH3D*)mcIn->Get("Unfolding/hResponseMatrixA_W");
        hResponseMatrix3D[1] = (TH3D*)mcIn->Get("Unfolding/hResponseMatrixB_W");

        hTotalReco2D[0] = (TH2D*)mcIn->Get("Unfolding/hTotalRecoA_W");
        hTotalReco2D[1] = (TH2D*)mcIn->Get("Unfolding/hTotalRecoB_W");

        hTotalTruth2D[0] = (TH2D*)mcIn->Get("Unfolding/hTotalTruthA_W");
        hTotalTruth2D[1] = (TH2D*)mcIn->Get("Unfolding/hTotalTruthB_W");
    }
    else
    {
        hResponseMatrix3D[0] = (TH3D*)mcIn->Get("Unfolding/hResponseMatrix_W");
        hTotalReco2D[0] = (TH2D*)mcIn->Get("Unfolding/hTotalReco_W");
        hTotalTruth2D[0] = (TH2D*)mcIn->Get("Unfolding/hTotalTruth_W");
        hDataReco2D = (TH2D*)dataIn->Get("Unfolding/hTotalRecoFlat_W");
        // hDataReco2D = (TH2D*)dataIn->Get("Unfolding/hTotalRecoFlatHiHF_W");
    }
}

void Unfolding::projections(bool validation, float centMin, float centMax, float centMinData, float centMaxData)
{
    if (validation)
    {
        for (int i = 0; i < 2; ++i)
        {
            hResponseMatrix3D[i]->GetZaxis()->SetRange(hResponseMatrix3D[i]->GetZaxis()->FindBin(centMin), hResponseMatrix3D[i]->GetZaxis()->FindBin(centMax - 0.001));
            hTotalReco2D[i]->GetYaxis()->SetRange(hTotalReco2D[i]->GetYaxis()->FindBin(centMin), hTotalReco2D[i]->GetYaxis()->FindBin(centMax - 0.001));
            hTotalTruth2D[i]->GetYaxis()->SetRange(hTotalTruth2D[i]->GetYaxis()->FindBin(centMin), hTotalTruth2D[i]->GetYaxis()->FindBin(centMax - 0.001));

            hResponseMatrix[i] = (TH2D*)hResponseMatrix3D[i]->Project3D("yx");
            hResponseMatrix[i]->SetName(Form("hResponseMatrix%i_%i_%i", i, (int)centMin, (int)centMax));

            hMatchedReco[i] = hResponseMatrix[i]->ProjectionX();
            hMatchedReco[i]->SetName(Form("hMatchedReco%i_%i_%i", i, (int)centMin, (int)centMax));

            hMatchedTruth[i] = hResponseMatrix[i]->ProjectionY();
            hMatchedTruth[i]->SetName(Form("hMatchedTruth%i_%i_%i", i, (int)centMin, (int)centMax));

            hTotalReco[i] = hTotalReco2D[i]->ProjectionX();
            hTotalReco[i]->SetName(Form("hTotalReco%i_%i_%i", i, (int)centMin, (int)centMax));

            hTotalTruth[i] = hTotalTruth2D[i]->ProjectionX();
            hTotalTruth[i]->SetName(Form("hTotalTruth%i_%i_%i", i, (int)centMin, (int)centMax));

            hPurity[i] = purity(hTotalReco[i], hMatchedReco[i]);
            hPurity[i]->SetName(Form("hPurity%i_%i_%i", i, (int)centMin, (int)centMax));

            hEfficiency[i] = efficiency(hTotalTruth[i], hMatchedTruth[i]);
            hEfficiency[i]->SetName(Form("hEfficiency%i_%i_%i", i, (int)centMin, (int)centMax));
        }
    }

    else
    {
        int i = 0;
        hResponseMatrix3D[i]->GetZaxis()->SetRange(hResponseMatrix3D[i]->GetZaxis()->FindBin(centMin), hResponseMatrix3D[i]->GetZaxis()->FindBin(centMax - 0.001));
        hTotalReco2D[i]->GetYaxis()->SetRange(hTotalReco2D[i]->GetYaxis()->FindBin(centMin), hTotalReco2D[i]->GetYaxis()->FindBin(centMax - 0.001));
        hTotalTruth2D[i]->GetYaxis()->SetRange(hTotalTruth2D[i]->GetYaxis()->FindBin(centMin), hTotalTruth2D[i]->GetYaxis()->FindBin(centMax - 0.001));
        hDataReco2D->GetYaxis()->SetRange(hDataReco2D->GetYaxis()->FindBin(centMinData), hDataReco2D->GetYaxis()->FindBin(centMaxData - 0.001));

        hResponseMatrix[i] = (TH2D*)hResponseMatrix3D[i]->Project3D("yx");
        hResponseMatrix[i]->SetName(Form("hResponseMatrix%i_%i_%i", i, (int)centMin, (int)centMax));

        hMatchedReco[i] = hResponseMatrix[i]->ProjectionX();
        hMatchedReco[i]->SetName(Form("hMatchedReco%i_%i_%i", i, (int)centMin, (int)centMax));

        hMatchedTruth[i] = hResponseMatrix[i]->ProjectionY();
        hMatchedTruth[i]->SetName(Form("hMatchedTruth%i_%i_%i", i, (int)centMin, (int)centMax));

        hDataReco = hDataReco2D->ProjectionX();
        hDataReco->SetName(Form("hDataReco%i_%i_%i", i, (int)centMinData, (int)centMaxData));

        hTotalReco[i] = hTotalReco2D[i]->ProjectionX();
        hTotalReco[i]->SetName(Form("hTotalReco%i_%i_%i", i, (int)centMin, (int)centMax));

        hTotalTruth[i] = hTotalTruth2D[i]->ProjectionX();
        hTotalTruth[i]->SetName(Form("hTotalTruth%i_%i_%i", i, (int)centMin, (int)centMax));

        hPurity[i] = purity(hTotalReco[i], hMatchedReco[i]);
        hPurity[i]->SetName(Form("hPurity%i_%i_%i", i, (int)centMin, (int)centMax));

        hEfficiency[i] = efficiency(hTotalTruth[i], hMatchedTruth[i]);
        hEfficiency[i]->SetName(Form("hEfficiency%i_%i_%i", i, (int)centMin, (int)centMax));
    }
}
// Purity = matched reco / total reco. The matched entries are a subset of the total, with the same
// weights, so the errors are binomial (option "B", which handles weighted histograms), not those of two
// independent histograms.
TH1D* Unfolding::purity(TH1D* totalReco, TH1D* matchedReco)
{
    TH1D* hPurity_ = (TH1D*)matchedReco->Clone("hPurity_");
    hPurity_->Divide(matchedReco, totalReco, 1., 1., "B");
    return hPurity_;
}

// Efficiency correction = total truth / matched truth = 1 / eps, with eps = matched truth / total truth
// (binomial, as for the purity). 1 / eps has the same relative error as eps.
TH1D* Unfolding::efficiency(TH1D* totalTruth, TH1D* matchedtruth)
{
    TH1D* eps = (TH1D*)matchedtruth->Clone("eps_");
    eps->Divide(matchedtruth, totalTruth, 1., 1., "B");
    TH1D* hEfficiency_ = (TH1D*)totalTruth->Clone("hEfficiency_");
    for (int i = 0; i <= eps->GetNbinsX() + 1; ++i)
    {
        const double e = eps->GetBinContent(i);
        hEfficiency_->SetBinContent(i, e > 0 ? 1. / e : 0.);
        hEfficiency_->SetBinError(i, e > 0 ? eps->GetBinError(i) / (e * e) : 0.);
    }
    delete eps;
    return hEfficiency_;
}

TH1D* Unfolding::ErrHist(const TH1D* h, const char* name, bool rel)
{
    TH1D* e = (TH1D*)h->Clone(name);
    // e->SetDirectory(nullptr);
    for (int b = 1; b <= h->GetNbinsX(); ++b)
    {
        const double err = h->GetBinError(b);
        const double c = h->GetBinContent(b);
        e->SetBinContent(b, rel ? (c != 0 ? err / std::fabs(c) : 0.0) : err);
        e->SetBinError(b, 0);
    }
    return e;
}

void Unfolding::performUnfolding()
{
    TFile* out = TFile::Open(outputFile, "RECREATE");

    readHistograms(fMCIn, fDataIn, mcValidation);

    std::vector<TH1D*> genXjHisto;
    std::vector<TH1D*> recoXjHisto;
    std::vector<TH1D*> unfoldedHisto;
    std::vector<TH1D*> dataRecoHisto;
    std::vector<TH1D*> unfoldValidationHisto;
    std::vector<TH1D*> dataErrHisto;
    std::vector<TH1D*> priorErrHisto;
    std::vector<TH1D*> iterErrHisto;

    // Centrality ranges. Validation runs over the MC ranges alone. Data unfolding takes either one MC
    // range per data range (the same edges), or a single MC range whose response unfolds every data
    // range (e.g. MC {0, 160}, data {0, 20, 40, 80, 120, 160}); its outputs are named by the data range.
    const bool oneMCRange = !mcValidation && fMultCentBinsMC.size() == 2 && fMultCentBinsData.size() > 2;
    if (!mcValidation && !oneMCRange && fMultCentBinsData.size() != fMultCentBinsMC.size())
    {
        throw std::runtime_error("Unfolding: give MC the same centrality edges as data, or a single MC range for every data range");
    }
    const size_t nRanges = (mcValidation ? fMultCentBinsMC.size() : fMultCentBinsData.size()) - 1;
    for (size_t i = 0; i < nRanges; ++i)
    {
        const double mcLo = oneMCRange ? fMultCentBinsMC[0] : fMultCentBinsMC[i];
        const double mcHi = oneMCRange ? fMultCentBinsMC[1] : fMultCentBinsMC[i + 1];
        const double dataLo = mcValidation ? mcLo : fMultCentBinsData[i];
        const double dataHi = mcValidation ? mcHi : fMultCentBinsData[i + 1];
        projections(mcValidation, mcLo, mcHi, dataLo, dataHi);
        if (mcValidation)
        {
            for (int j = 0; j < 2; ++j)
            {
                RooUnfoldResponse response(hMatchedReco[j], hMatchedTruth[j], hResponseMatrix[j], "response", "Response Validation");
                TH1D* validation = unfold(&response, hTotalReco[j], hPurity[j], hEfficiency[j], 1);
                validation->SetName(Form("Validation%i_%i_%i", j, (int)mcLo, (int)mcHi));

                std::stringstream validation_name;
                validation_name << "Validation_" << mcLo << "_" << mcHi << "_" << j;
                unfoldValidationHisto = unflattenHistogram(fPtBins, fXjBins, validation, validation_name.str());
                writeHisto(out, unfoldValidationHisto);
                unfoldValidationHisto.clear();

                validation_name.str("");
                validation_name << "Gen_" << mcLo << "_" << mcHi << "_" << j;
                genXjHisto = unflattenHistogram(fPtBins, fXjBins, hTotalTruth[j], validation_name.str());
                writeHisto(out, genXjHisto);
                genXjHisto.clear();

                validation_name.str("");
                validation_name << "Reco_" << mcLo << "_" << mcHi << "_" << j;
                recoXjHisto = unflattenHistogram(fPtBins, fXjBins, hTotalReco[j], validation_name.str());
                writeHisto(out, recoXjHisto);
                recoXjHisto.clear();
            }

            RooUnfoldResponse response0(hMatchedReco[0], hMatchedTruth[0], hResponseMatrix[0], "response0", "Response Validation");
            TH1D* unfolded1 = unfold(&response0, hTotalReco[1], hPurity[0], hEfficiency[0], iterations);
            unfolded1->SetName(Form("Unfolded%i_%i_%i", 1, (int)mcLo, (int)mcHi));
            std::stringstream unfold_name;
            unfold_name << "Unfolded_" << 1 << "_" << mcLo << "_" << mcHi;
            unfoldedHisto = unflattenHistogram(fPtBins, fXjBins, unfolded1, unfold_name.str());
            writeHisto(out, unfoldedHisto);
            unfoldedHisto.clear();

            RooUnfoldResponse response1(hMatchedReco[1], hMatchedTruth[1], hResponseMatrix[1], "response0", "Response Validation");
            TH1D* unfolded0 = unfold(&response1, hTotalReco[0], hPurity[1], hEfficiency[1], iterations);
            unfolded0->SetName(Form("Unfolded%i_%i_%i", 0, (int)mcLo, (int)mcHi));
            unfold_name.str("");
            unfold_name << "Unfolded_" << 0 << "_" << mcLo << "_" << mcHi;
            unfoldedHisto = unflattenHistogram(fPtBins, fXjBins, unfolded0, unfold_name.str());
            writeHisto(out, unfoldedHisto);
            unfoldedHisto.clear();
        }
        else
        {
            RooUnfoldResponse response(hMatchedReco[0], hMatchedTruth[0], hResponseMatrix[0], "response", "Response Validation");
            TH1D* dataUnfold = unfold(&response, hDataReco, hPurity[0], hEfficiency[0], iterations);
            dataUnfold->SetName(Form("dataUnfold_%i_%i", (int)dataLo, (int)dataHi));

            std::stringstream dataUnfold_name;
            dataUnfold_name << "dataUnfold_" << dataLo << "_" << dataHi;
            unfoldedHisto = unflattenHistogram(fPtBins, fXjBins, dataUnfold, dataUnfold_name.str());

            writeHisto(out, unfoldedHisto);
            unfoldedHisto.clear();

            std::stringstream dataReco_name;
            dataReco_name << "dataReco_" << dataLo << "_" << dataHi;
            dataRecoHisto = unflattenHistogram(fPtBins, fXjBins, hDataReco, dataReco_name.str());
            writeHisto(out, dataRecoHisto);
            dataRecoHisto.clear();

            std::stringstream gen_name;
            gen_name << "Gen_" << dataLo << "_" << dataHi;
            genXjHisto = unflattenHistogram(fPtBins, fXjBins, hTotalTruth[0], gen_name.str());
            writeHisto(out, genXjHisto);
            genXjHisto.clear();

            std::stringstream reco_name;
            reco_name << "Reco_" << dataLo << "_" << dataHi;
            recoXjHisto = unflattenHistogram(fPtBins, fXjBins, hTotalReco[0], reco_name.str());
            writeHisto(out, recoXjHisto);
            recoXjHisto.clear();
        }
        if (errValidation)
        {
            for (int k = 1; k <= iterations; ++k)
            {
                unfoldedHisto.clear();
                iterErrHisto.clear();
                RooUnfoldResponse response(hMatchedReco[0], hMatchedTruth[0], hResponseMatrix[0], "response", "Response Validation");
                TH1D* dataUnfold = unfold(&response, hDataReco, hPurity[0], hEfficiency[0], k);
                dataUnfold->SetName(Form("dataUnfold_%i_%i", (int)dataLo, (int)dataHi));

                std::stringstream dataUnfold_name;
                dataUnfold_name << "dataUnfold_" << dataLo << "_" << dataHi;
                unfoldedHisto = unflattenHistogram(fPtBins, fXjBins, dataUnfold, dataUnfold_name.str());

                std::stringstream iterErr_name;
                iterErr_name << "iterErr_" << dataLo << "_" << dataHi << "_" << k;
                TH1D* iterErr = ErrHist(dataUnfold, Form("IterationErr_%i", iterations), false);
                iterErrHisto = unflattenHistogram(fPtBins, fXjBins, iterErr, iterErr_name.str());
                writeHisto(out, iterErrHisto);
            }
        }
    }

    if (errValidation)
    {
        TH1D* dataErr = ErrHist(hDataReco, "DataErrorHisto", false);
        TH1D* priorErr = ErrHist(hMatchedTruth[0], "PriorErrorHisto", false);
        dataErrHisto = unflattenHistogram(fPtBins, fXjBins, dataErr, "DataError");
        priorErrHisto = unflattenHistogram(fPtBins, fXjBins, priorErr, "PriorError");
        writeHisto(out, dataErrHisto);
        writeHisto(out, priorErrHisto);
    }
    if (fMCIn) fMCIn->Close();
    if (fDataIn) fDataIn->Close();
    out->Close();
}

void Unfolding::writeHisto(TFile* out, std::vector<TH1D*> histo)
{
    out->cd();
    for (int i = 0; i < histo.size(); ++i)
    {
        if (histo[i]->GetEffectiveEntries() == 0) continue;
        histo[i]->Write();
    }
}
