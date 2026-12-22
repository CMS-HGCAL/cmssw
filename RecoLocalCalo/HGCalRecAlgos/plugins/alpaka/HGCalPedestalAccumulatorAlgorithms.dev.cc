#include <cstddef>

// CMSSW imports
#include "FWCore/MessageLogger/interface/MessageLogger.h"

// Alpaka imports
//#include <alpaka/alpaka.hpp>
#include "HeterogeneousCore/AlpakaInterface/interface/traits.h"
#include "HeterogeneousCore/AlpakaInterface/interface/workdivision.h"

// HGCal imports
#include "RecoLocalCalo/HGCalRecAlgos/interface/alpaka/HGCalPedestalAccumulatorAlgorithms.h"
#include "RecoLocalCalo/HGCalRecAlgos/interface/alpaka/HGCalPedestalAccumulatorKernels.h"

namespace ALPAKA_ACCELERATOR_NAMESPACE {

  using namespace cms::alpakatools;

  // @short accumulate pedestal sums per channel
  struct HGCalPedestalAccumulatorKernel_regress {
    ALPAKA_FN_ACC void operator()(Acc1D const& acc1d,
                                  HGCalPedestalAccumulatorsDevice::ConstView &accums,
                                  HGCalPedestalParamDevice::View &pedParam,
                                  HGCalCMPedestalParamDevice::View &cmpedParam) const {

      for (auto idx : uniform_elements(acc1d, accums.metadata().size())) {
        auto acc = accums[idx];
        if (acc.N() <= 0.) continue;
        auto p = pedParam[idx];

        //pedestal and noise from the first two moments of the ADC distribution
        p.p = acc.A() / acc.N();
        auto deltaA = acc.AA() / acc.N() - p.p * p.p;
        auto sgnA = deltaA<0 ? -1 : 1;
        p.noise = sgnA*std::sqrt(fabs(deltaA));

        //common mode pedestal and noise
        //move this to another kernel first
        auto pcm = cmpedParam[jdx];
        pcm.cm_p = acc.C() / acc.N();
        //check if elements are positive if not ascribe sign on final noise value and take the absolute
        pcm.cm_noise = (acc.CC().diagonal() / acc.N() - p.cm_p.cwiseProduct(p.cm_p)).cwiseMax(0.).cwiseSqrt();

        //multivariate regression of ADC on all CM channels: beta = cov(CM)^-1 * cov(ADC,CM)
        const VecCM cov = acc.AC() / acc.N() - p.p * p.cm_p;
        const MatCM cmCov = acc.CC() / acc.N() - p.cm_p * p.cm_p.transpose();

        //select CM channels with positive variance
        const VecCM var = cmCov.diagonal();
        //FIXME: selection should not rely on vectors
        std::vector<int> good;
        for (int j = 0; j < static_cast<int>(maxCM); ++j) {
            if (var[j] > 0.) good.push_back(j);
        }
        
        //solve the regression restricted to the selected channels
        const int ngood = static_cast<int>(good.size());
        if (ngood > 0) {
            Eigen::MatrixXd sub(ngood, ngood);
            Eigen::VectorXd rhs(ngood);
            for (int a = 0; a < ngood; ++a) {
                rhs[a] = cov[good[a]];
                for (int b = 0; b < ngood; ++b) sub(a, b) = cmCov(good[a], good[b]);
            }
            const Eigen::VectorXd beta = sub.ldlt().solve(rhs);
            for (int a = 0; a < ngood; ++a) p.cm_slope[good[a]] = beta[a];
        }
                  
      }
    }
  };


  // 
  void HGCalPedestalAccumulatorAlgorithms::munch(
      Queue& queue,
      HGCalDigiDevice const& device_digis,
      HGCalECONDPacketInfoDevice const& device_econdPackets,
      HGCalPedestalAccumulatorsDevice& device_pedAcc,
      HGCalCMAccumulatorsDevice& device_cmAcc) const {

    uint32_t items = n_threads_;

    //common mode
    uint32_t groups = divide_up_by(device_econdPackets.view().metadata().size(), items);
    auto grid = make_workdiv<Acc1D>(groups, items);
    alpaka::exec<Acc1D>(queue,
                        grid,
                        HGCalPedestalAccumulatorKernel_munch_commonmode{},
                        device_cmAcc.view(),
                        device_econdPackets.const_view());

    //channel pedestals
    uint32_t ped_groups = divide_up_by(device_digis.view().metadata().size(), items);
    auto ped_grid = make_workdiv<Acc1D>(ped_groups, items);
    alpaka::exec<Acc1D>(queue,
                        ped_grid,
                        HGCalPedestalAccumulatorKernel_munch_pedestals{},
                        device_pedAcc.view(),
                        device_digis.const_view(),
                        device_econdPackets.const_view());

    //synch jobs
    alpaka::wait(queue);
  }

  //
  /*
  HGCalPedestalParamDevice HGCalPedestalAccumulatorAlgorithms::regress(Queue& queue, HGCalPedestalAccumulatorsDevice const& device_pedAcc) const {
    uint32_t items = n_threads_;
    uint32_t groups = divide_up_by(ndigis, items);
    auto grid = make_workdiv<Acc1D>(groups, items);
    HGCalPedestalParamDevice pedParam;
    alpaka::exec<Acc1D>(queue,
                        grid,
                        HGCalPedestalAccumulatorKernel_regress{},
                        device_pedAcc.const_view(),
                        pedParam.view());
    alpaka::wait(queue);
    return pedParam;
  }
  */

}  // namespace ALPAKA_ACCELERATOR_NAMESPACE
