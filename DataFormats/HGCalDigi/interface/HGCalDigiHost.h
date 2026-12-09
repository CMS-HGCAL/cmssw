#ifndef DataFormats_HGCalDigi_interface_HGCalDigiHost_h
#define DataFormats_HGCalDigi_interface_HGCalDigiHost_h

#include "DataFormats/Portable/interface/PortableHostCollection.h"
#include "DataFormats/HGCalDigi/interface/HGCalDigiSoA.h"

namespace hgcaldigi {

  // SoA with HGCal Digi fields in host memory
  using HGCalDigiHost = PortableHostCollection<HGCalDigiSoA>;

  // SoA with HGCal Pedestal Accumulators fields in host memory
  using HGCalPedestalAccumulatorsHost = PortableHostCollection<HGCalPedestalAccumulatorsSoA>;
  using HGCalCMAccumulatorsHost = PortableHostCollection<HGCalCMAccumulatorsSoA>;

}  // namespace hgcaldigi

#endif  // DataFormats_HGCalDigi_interface_HGCalDigiHost_h
