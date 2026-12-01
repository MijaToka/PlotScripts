#include <ROOT/RDF/InterfaceUtils.hxx>
#include <ROOT/RDataFrame.hxx>
#include <Rtypes.h>
#include <RtypesCore.h>
#include <TCanvas.h>
#include <TROOT.h>
#include <TString.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#pragma cling add_include_path(                                                \
    "/eos/user/m/mtokarev/work_area/currentCMSSW/src")
#include "PlotScripts/H4lPlots/src/ChannelNames.hxx"
#include "PlotScripts/H4lPlots/src/Paths.hxx"

const std::vector<std::string> CRChannelsPre2024 = {
    "DYJetsToLL",
    "ggTo4e_Contin_MCFM701",
    "ggTo2e2mu_Contin_MCFM701",
    "ggTo2e2tau_Contin_MCFM701",
    "ggTo4mu_Contin_MCFM701",
    "ggTo2mu2tau_Contin_MCFM701",
    "ggTo4tau_Contin_MCFM701",
    "TTto2L2Nu",
    "WZto3LNu",
    "ZZTo4l"};
const std::vector<std::string> CRChannelsPost2024 = {
    "DYJetsTo2E",
    "DYJetsTo2Mu",
    "ggTo4e_Contin_MCFM701",
    "ggTo2e2mu_Contin_MCFM701",
    "ggTo2e2tau_Contin_MCFM701",
    "ggTo4mu_Contin_MCFM701",
    "ggTo2mu2tau_Contin_MCFM701",
    "ggTo4tau_Contin_MCFM701",
    "TTto2L2Nu",
    "WZto3LNu",
    "ZZTo4l"};

void test(std::string year = "2025") {
  ROOT::EnableImplicitMT();
  std::vector<std::string> files;

  bool isPre2024 = static_cast<bool>(getMCIdx(periodIndex.at(year)));
  for (const std::string &channel :
       (isPre2024) ? CRChannelsPre2024 : CRChannelsPost2024) {
    if (channel == "ZZTo4l" && year == "2025") {
      for (int part = 0; part < 3; part++)
        files.emplace_back(
            MC_PATHS.at(year) / channel /
            TString::Format("ZZ4lAnalysis_part%d.root", part).Data());

      continue;
    }
    files.emplace_back(MC_PATHS.at(year) / channel / "ZZ4lAnalysis.root");
  }

  std::cout << "Opening the following files,";
  for (std::string file : files)
    std::cout << file << ",\t";
  ROOT::RDF::RNode df = ROOT::RDataFrame("Events", files);

  df = df.Filter("ZLCand_lepIdx>=0")
           .Define("LepFlavor", "Lepton_pdgId[ZLCand_lepIdx]")
           .Define("ZFlavor", "ZCand_flav[bestZIdx]")
           .Define("dataMCEff",
                   [](ROOT::RVecF ElectronWeights, ROOT::RVecF MuonWeights,
                      int nElectron, Short_t bestZIdx, Short_t bestZLIdx,
                      ROOT::VecOps::RVec<Short_t> l1Idxs,
                      ROOT::VecOps::RVec<Short_t> l2Idxs) {
                     Float_t dataMC(1);
                     for (Short_t lIdx : {l1Idxs[bestZIdx], l2Idxs[bestZIdx]}) {
                       if (lIdx < 0)
                         continue;
                       dataMC *= (lIdx < nElectron)
                                     ? ElectronWeights[lIdx]
                                     : MuonWeights[lIdx - nElectron];
                     }
                     return dataMC;
                   },
                   {"Electron_dataMC", "Muon_dataMC", "nElectron", "bestZIdx",
                    "ZLCand_lepIdx", "ZCand_l1Idx", "ZCand_l2Idx"});

  auto histo = df.Histo1D("dataMCEff");
  auto electron = df.Filter("abs(LepFlavor) == 11").Histo1D("dataMCEff");
  auto muon = df.Filter("abs(LepFlavor) == 13").Histo1D("dataMCEff");
  TCanvas c("canvas", "c", 800, 600);
  histo->SetLineColor(kBlack);
  histo->Draw("HIST");
  electron->SetLineColor(kBlue);
  electron->Draw("SAME HISTO");
  muon->SetLineColor(kGreen);
  muon->Draw("SAME HISTO");
  c.SaveAs(TString::Format("dataMCEff%s.pdf", year.c_str()));
}
