#ifndef RecoLocalCalo_HGCalRecAlgos_interface_alpaka_HGCalPedestalAccumulatorKernel_h
#define RecoLocalCalo_HGCalRecAlgos_interface_alpaka_HGCalPedestalAccumulatorKernel_h

#include "HeterogeneousCore/AlpakaInterface/interface/traits.h"
#include "DataFormats/HGCalDigi/interface/alpaka/HGCalDigiDevice.h"
#include "DataFormats/HGCalDigi/interface/alpaka/HGCalECONDPacketInfoDevice.h"
#include "HeterogeneousCore/AlpakaInterface/interface/config.h"

namespace ALPAKA_ACCELERATOR_NAMESPACE {

  using namespace cms::alpakatools;
  using namespace hgcaldigi;

  /**
   * @short kernel to accumulate module common mode channels
   */
  struct HGCalPedestalAccumulatorKernel_munch_commonmode {
    ALPAKA_FN_ACC void operator()(Acc1D const& acc1d,
                                  HGCalCMAccumulatorsDevice::View cmAccums,
                                  HGCalECONDPacketInfoDevice::ConstView econdPackets) const {
      
      //loop over ECON-D packets summaries and accumulate common mode related sums
      for (auto idx : uniform_elements(acc1d, econdPackets.metadata().size())) {
          auto cm = econdPackets[idx].cm();
          VecCM cmd = VecCM::Zero();
          for (int cmIndex = 0; cmIndex < cm.size(); ++cmIndex) {
              cmd[cmIndex] = static_cast<double>(cm.data()[cmIndex]);
          }

          auto cmAcc = cmAccums[idx];
          cmAcc.C() += cmd;
          cmAcc.CC() += cmd * cmd.transpose();
      }// end for loop
    } // end method
  }; // end struct

  /**
   * @short kernel to accumulate pedestal sums
   */
  struct HGCalPedestalAccumulatorKernel_munch_pedestals {
    ALPAKA_FN_ACC void operator()(Acc1D const& acc1d,
                                  HGCalPedestalAccumulatorsDevice::View pedAccums,
                                  HGCalDigiDevice::ConstView digis,
                                  HGCalECONDPacketInfoDevice::ConstView econdPackets) const {
      
      //loop over channels
      for (auto idx : uniform_elements(acc1d, digis.metadata().size())) {
        auto acc = pedAccums[idx];
        auto digi = digis[idx];
        const double adc = digi.adc();
        acc.N() += 1.;
        acc.A() += adc;
        acc.AA() += adc * adc;

        //fix me, needs the index of the common mode corresponding to this channel : needs the dense indexer as well here
        //acc.AC() += adc * cm;

      } //end loop
    } //end method
  }; //end struct

}  // namespace ALPAKA_ACCELERATOR_NAMESPACE

#endif  // RecoLocalCalo_HGCalRecAlgos_interface_alpaka_HGCalPedestalAccumulatorKernel_h