#ifndef DataFormats_HGCalDigi_interface_HGCalDigiSoA_h
#define DataFormats_HGCalDigi_interface_HGCalDigiSoA_h

#include <cstdint>  // for uint8_t

#include <Eigen/Core>

#include "DataFormats/SoATemplate/interface/SoACommon.h"
#include "DataFormats/SoATemplate/interface/SoALayout.h"

namespace hgcaldigi {

  // Generate structure of arrays (SoA) layout with Digi dataformat
  GENERATE_SOA_LAYOUT(HGCalDigiSoALayout,
                      SOA_COLUMN(uint8_t, tctp),
                      SOA_COLUMN(uint16_t, adcm1),
                      SOA_COLUMN(uint16_t, adc),
                      SOA_COLUMN(uint16_t, tot),
                      SOA_COLUMN(uint16_t, toa),
                      SOA_COLUMN(uint16_t, cm),
                      SOA_COLUMN(uint16_t, flags))
  using HGCalDigiSoA = HGCalDigiSoALayout<>;

  // pedestal accumulators
  using VecCM = Eigen::Matrix<double, 12, 1>;
  using MatCM = Eigen::Matrix<double, 12, 12>;
  GENERATE_SOA_LAYOUT(HGCalPedestalAccumulatorsSoALayout,
                      SOA_COLUMN(double, N),   //channel normalization
                      SOA_COLUMN(double, A),   //ADC sum
                      SOA_COLUMN(double, AA),  //ADC x ADC sum
                      SOA_COLUMN(VecCM, C),    //CM sum
                      SOA_COLUMN(VecCM, AC),   //ADC x CM sum
                      SOA_COLUMN(MatCM, CC)    //CM x CM sum
  )
  using HGCalPedestalAccumulatorsSoA = HGCalPedestalAccumulatorsSoALayout<>;

}  // namespace hgcaldigi

#endif  // DataFormats_HGCalDigi_interface_HGCalDigiSoA_h
