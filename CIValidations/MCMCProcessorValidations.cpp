// MaCh3 spline includes
#include "Utils/Comparison.h"
#include "Parameters/ParameterHandlerGeneric.h"

int main(int argc, char *argv[])
{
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
  TFile *Output = TFile::Open("FriendlyMCMC_drawCorr.root", "READ");
  if (!Output || Output->IsZombie()) {
    MACH3LOG_CRITICAL("Couldn't find umbrella file, please run via CIValidations/MaCh3CLI ----CLIValidations");
    throw MaCh3Exception(__FILE__ , __LINE__ );
  }

  TDirectory *HistDir = Output->GetDirectory("Post_1d_hists");
  TIter next(HistDir->GetListOfKeys());
  TKey *key = nullptr;
  while ((key = (TKey*)next())) {

    TObject *obj = key->ReadObj();

    TH1 *hist = dynamic_cast<TH1*>(obj);
    if (!hist) {
      delete obj;
      continue;
    }

    outFile << "\nHistogram: " << hist->GetName() << "\n";
    outFile << "Integral: " << hist->Integral() << "\n";
    for (int bin = 0; bin <= hist->GetNbinsX() + 1; ++bin) {
      outFile << "Bin " << bin << " LowEdge " << hist->GetXaxis()->GetBinLowEdge(bin)
      << " Content " << std::fixed << std::setprecision(6) << hist->GetBinContent(bin)
      << " Error " << std::fixed << std::setprecision(6) << hist->GetBinError(bin) << "\n";
    }
    delete obj;
  }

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

  TMatrixDSym *Covariance = nullptr;
  Output->GetObject("Covariance", Covariance);
  outFile << "Matrix dimensions: " << Covariance->GetNrows() << " x " << Covariance->GetNcols() << "\n";
  for (int row = 0; row < Covariance->GetNrows(); ++row) {
    for (int col = 0; col < Covariance->GetNcols(); ++col) {
      // Just avoid -0 and +0 issue...
      double cov = (*Covariance)(row, col);
      if (std::abs(cov) < 1E-12) {
        cov = 0.0;
      }
      outFile << row << " " << col << " " << std::fixed << std::setprecision(6) << (*Covariance)(row, col) << "\n";
    }
  }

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

