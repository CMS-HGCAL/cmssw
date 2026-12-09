#ifndef RecoLocalCalo_HGCalRecAlgos_interface_alpaka_HGCalPedestalAccumulatorAlgorithms_h
#define RecoLocalCalo_HGCalRecAlgos_interface_alpaka_HGCalPedestalAccumulatorAlgorithms_h

// Alpaka imports
#include <alpaka/alpaka.hpp>
#include "HeterogeneousCore/AlpakaInterface/interface/config.h"

// Host & devide HGCal RecHit data formats
#include "DataFormats/HGCalDigi/interface/HGCalDigiHost.h"
#include "DataFormats/HGCalDigi/interface/alpaka/HGCalDigiDevice.h"
#include "DataFormats/HGCalDigi/interface/alpaka/HGCalECONDPacketInfoDevice.h"

namespace ALPAKA_ACCELERATOR_NAMESPACE {

  using namespace hgcaldigi;

  class HGCalPedestalAccumulatorAlgorithms {
  public:
    HGCalPedestalAccumulatorAlgorithms(int n_blocks, int n_threads) : n_blocks_(n_blocks), n_threads_(n_threads) {}

    /**
     @short steer event-by-event pedestal accumulation
     */
    void munch(Queue& queue,
           HGCalDigiDevice const& device_digis,
           HGCalECONDPacketInfoDevice const& device_econdPackets,
           HGCalPedestalAccumulatorsDevice& device_pedAcc,
           HGCalCMAccumulatorsDevice& device_cmAcc) const;

    /**
     @short steer end of IOV pedestal regression FIXME
     */
    //HGCalPedestalParamDevice regress(Queue& queue, HGCalPedestalAccumulatorsDevice const& device_pedAcc) const;

  private:

    int n_blocks_;
    int n_threads_;
  };

}  // namespace ALPAKA_ACCELERATOR_NAMESPACE

#endif  // RecoLocalCalo_HGCalRecAlgos_interface_alpaka_HGCalPedestalAccumulatorAlgorithms_h
