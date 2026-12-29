// MaCh3 spline includes
#include "Utils/Comparison.h"
#include "Parameters/ParameterHandlerGeneric.h"

void DumpHist(TH1* hist, std::ostream& outFile) {
  outFile << "\nHistogram: " << hist->GetName() << "\n";
  outFile << "Integral: " << hist->Integral() << "\n";
  for (int bin = 0; bin <= hist->GetNbinsX() + 1; ++bin) {
    outFile << "Bin " << bin << " LowEdge " << hist->GetXaxis()->GetBinLowEdge(bin)
    << " Content " << std::fixed << std::setprecision(6) << hist->GetBinContent(bin)
    << " Error " << std::fixed << std::setprecision(6) << hist->GetBinError(bin) << "\n";
  }
}

void DumpHist2D(TH2* hist, std::ostream& outFile) {
  outFile << "\nHistogram2D: " << hist->GetName() << "\n";
  outFile << "Integral: " << hist->Integral() << "\n";
  for (int binx = 0; binx <= hist->GetNbinsX() + 1; ++binx) {
    for (int biny = 0; biny <= hist->GetNbinsY() + 1; ++biny) {
      const double content = hist->GetBinContent(binx, biny);
      // Skip empty bins to keep the reference file small
      if (content == 0.0) continue;

      outFile << "Bin " << binx << " " << biny
      << " LowEdgeX " << hist->GetXaxis()->GetBinLowEdge(binx)
      << " LowEdgeY " << hist->GetYaxis()->GetBinLowEdge(biny)
      << " Content " << std::fixed << std::setprecision(6) << content
      << " Error " << std::fixed << std::setprecision(6) << hist->GetBinError(binx, biny) << "\n";
    }
  }
}

void TestProcessor(const std::string& FileName, std::ostream& outFile) {
  TFile *Output = TFile::Open(FileName.c_str(), "READ");
  if (!Output || Output->IsZombie()) {
    MACH3LOG_CRITICAL("Couldn't find umbrella file, please run via CIValidations/MaCh3CLI ----CLIValidations");
    throw MaCh3Exception(__FILE__ , __LINE__ );
  }
  outFile << "\n##### File: " << FileName << " #####\n";
/////////// Testing 1D Posteriors ///////////
  TDirectory *HistDir = Output->GetDirectory("Post_1d_hists");
  TIter next(HistDir->GetListOfKeys());
  TKey *key = nullptr;
  while ((key = (TKey*)next())) {
    TObject *obj = key->ReadObj();
    TH1 *hist = dynamic_cast<TH1*>(obj);
    DumpHist(hist, outFile);
    delete obj;
  }
/////////// Testing Central Values and errors ///////////
  const char *VectorNames[] = {"Central_Value", "Means_HPD", "Errors_HPD", "Errors_HPD_Positive", "Errors_HPD_Negative"};
  for (const char *VectorName : VectorNames) {
    outFile << VectorName << "\n";
    TVectorD *vec = nullptr;
    Output->GetObject(VectorName, vec);
    outFile << "Vector size: " << vec->GetNrows() << "\n";
    for (int i = 0; i < vec->GetNrows(); ++i) {
      outFile << i << " " << std::fixed << std::setprecision(6) << (*vec)[i] << "\n";
    }
  }
  /////////// Testing Posterior Covariance ///////////
  TMatrixDSym *Covariance = nullptr;
  Output->GetObject("Covariance", Covariance);
  outFile << "Matrix dimensions: " << Covariance->GetNrows() << " x " << Covariance->GetNcols() << "\n";
  for (int row = 0; row < Covariance->GetNrows(); ++row) {
    for (int col = 0; col < Covariance->GetNcols(); ++col) {
      // Just avoid -0 and +0 issue...
      double cov = (*Covariance)(row, col);
      outFile << row << " " << col << " " << std::fixed << std::setprecision(6) << std::fabs(cov) << "\n";
    }
  }
/////////// Testing Jarlskog ///////////
  TDirectory *JarlDir = Output->GetDirectory("Jarlskog");
  const char *JarlHistNames[] = {"jarlskog_both"};
  for (const char *HistName : JarlHistNames) {
    TH1D *hist = nullptr;
    JarlDir->GetObject(HistName, hist);
    DumpHist(hist, outFile);
  }
/////////// Testing Unitarity Triangles ///////////
  TDirectory *TriDir = Output->GetDirectory("UnitarityTriangles");
  TIter nextTri(TriDir->GetListOfKeys());
  TKey *triKey = nullptr;
  while ((triKey = (TKey*)nextTri())) {
    TObject *obj = triKey->ReadObj();
    TH2 *hist2D = dynamic_cast<TH2*>(obj);
    if (!hist2D) {
      delete obj;
      continue;
    }
    DumpHist2D(hist2D, outFile);
    delete obj;
  }
}

int main(int argc, char *argv[]) {
  SetMaCh3LoggerFormat();
  if (argc != 1) {
    MACH3LOG_CRITICAL("You specified arguments, but none are needed. (Program name: ", argv[0]);
    throw MaCh3Exception(__FILE__ , __LINE__ );
  }
  if(!std::getenv("MaCh3Tutorial_ROOT")){
    MACH3LOG_CRITICAL("${MaCh3Tutorial_ROOT} is not defined in the environment,"
    " have you sourced setup.MaCh3Tutorial.sh? ");
    throw MaCh3Exception(__FILE__ , __LINE__ );
  }
  std::string TutorialPath = std::getenv("MaCh3Tutorial_ROOT");

  // Open a file in write mode
  std::ofstream outFile("NewProcessorOut.txt");
  TestProcessor("FriendlyMCMC_drawCorr.root", outFile);
  TestProcessor("FriendlyMCMC_reweighted_PDG_2023_1D_drawCorr.root", outFile);
  TestProcessor("FriendlyMCMC_reweighted_Example_2D_drawCorr.root", outFile);
  outFile.close();
  bool TheSame = CompareTwoFiles(TutorialPath + "/CIValidations/TestOutputs/ProcessorOut.txt", "NewProcessorOut.txt");

  if(!TheSame) {
    MACH3LOG_CRITICAL("Different weights mate");
    throw MaCh3Exception(__FILE__ , __LINE__ );
  } else {
    MACH3LOG_INFO("Everything is correct");
  }

  return 0;
}

