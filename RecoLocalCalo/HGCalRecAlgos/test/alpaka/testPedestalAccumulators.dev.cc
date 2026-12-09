#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <chrono>

#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>

#include <alpaka/alpaka.hpp>

#include "DataFormats/HGCalDigi/interface/HGCalDigiHost.h"
#include "DataFormats/HGCalDigi/interface/HGCalECONDPacketInfoHost.h"
#include "DataFormats/HGCalDigi/interface/alpaka/HGCalDigiDevice.h"
#include "DataFormats/HGCalDigi/interface/alpaka/HGCalECONDPacketInfoDevice.h"
#include "HeterogeneousCore/AlpakaInterface/interface/workdivision.h"
#include "RecoLocalCalo/HGCalRecAlgos/interface/alpaka/HGCalPedestalAccumulatorKernels.h"

TEST_CASE("HGCal pedestal accumulator kernel", "[testPedestalAccumulators]") {
  using namespace ALPAKA_ACCELERATOR_NAMESPACE;
  using namespace ALPAKA_ACCELERATOR_NAMESPACE::hgcaldigi;
  using namespace cms::alpakatools;

  constexpr std::size_t nDigis = 444; // HD module with 444 channels
  constexpr std::size_t nPackets = 1; //1 ECON-D packet associated to the module
  constexpr uint32_t nEvents = 1000;  //number of events to accumulate
  

  Platform platform;
  std::vector<Device> alpakaDevices = ::alpaka::getDevs(platform);
  REQUIRE(!alpakaDevices.empty());
  const auto& alpakaDevice = alpakaDevices[0];
  Queue queue{alpakaDevice};
  
  constexpr uint32_t nThreads = 128;
  const uint32_t ped_groups = divide_up_by(nDigis, nThreads);
  const auto grid = make_workdiv<Acc1D>(ped_groups, nThreads);
  const uint32_t econd_groups = divide_up_by(nPackets, nThreads);
  const auto econd_grid = make_workdiv<Acc1D>(econd_groups, nThreads);
  const double alpha = 0.4; //common mode slope
  const double pedestal = 100.; //pedestal mean
  const double noise = 2.; //pedestal noise
  const double tol = noise;
  const double tol_tot = tol*sqrt(1+alpha*alpha);
  
  //digis and accumulators
  ::hgcaldigi::HGCalDigiHost hostDigis(nDigis);
  HGCalDigiDevice deviceDigis(queue, nDigis);
  ::hgcaldigi::HGCalPedestalAccumulatorsHost hostPedAccums(nDigis);
  HGCalPedestalAccumulatorsDevice devicePedAccums(queue, nDigis);

  //ECON-D packets and common mode accumulators
  ::hgcaldigi::HGCalECONDPacketInfoHost hostPackets(nPackets);
  HGCalECONDPacketInfoDevice devicePackets(queue, nPackets);
  ::hgcaldigi::HGCalCMAccumulatorsHost hostCMAccums(nPackets);
  HGCalCMAccumulatorsDevice deviceCMAccums(queue, nPackets);

  //
  for (std::size_t idx = 0; idx < nDigis; ++idx) {
    auto acc = hostPedAccums.view()[idx];
    acc.N() = 0.;
    acc.A() = 0.;
    acc.AA() = 0.;
    acc.AC() = ::hgcaldigi::VecCM::Zero();
  }
  auto cmAcc = hostCMAccums.view()[0];
  cmAcc.C() = ::hgcaldigi::VecCM::Zero();
  cmAcc.CC() = ::hgcaldigi::MatCM::Zero();
  alpaka::memcpy(queue, devicePedAccums.buffer(), hostPedAccums.const_buffer());
  alpaka::memcpy(queue, deviceCMAccums.buffer(), hostCMAccums.const_buffer());

  unsigned seed1 = std::chrono::system_clock::now().time_since_epoch().count();
  std::minstd_rand0 myrand(seed1);
  std::normal_distribution<double> gaussian(pedestal, noise);
  auto round_and_clamp = [](double x) { return static_cast<uint16_t>(std::clamp(std::lround(x), 0l, 1023l)); };
  auto sample = [&]() { return round_and_clamp(gaussian(myrand)); };

  //loop over events
  for (uint32_t event = 0; event < nEvents; ++event) {

    //generate common mode
    auto packet = hostPackets.view()[0];
    for (auto cmIndex = 0; cmIndex < packet.cm().size(); ++cmIndex) {
      packet.cm().data()[cmIndex] = sample();
    }

    //generate pedestals affected by common mode
    for (std::size_t idx = 0; idx < nDigis; ++idx) {
      size_t ierx = idx/37;
      auto cmv = static_cast<double>(packet.cm().data()[ierx]);
      auto delta_ped = alpha * (cmv -static_cast<double>(pedestal) );
      hostDigis.view()[idx].adc() = round_and_clamp( sample() + delta_ped);
    }

    //copy to device and accumulate
    alpaka::memcpy(queue, deviceDigis.buffer(), hostDigis.const_buffer());
    alpaka::memcpy(queue, devicePackets.buffer(), hostPackets.const_buffer());
    alpaka::exec<Acc1D>(queue,
                        econd_grid,
                        HGCalPedestalAccumulatorKernel_munch_commonmode{},
                        deviceCMAccums.view(),
                        devicePackets.const_view());
    alpaka::exec<Acc1D>(queue,
                        grid,
                        HGCalPedestalAccumulatorKernel_munch_pedestals{},
                        devicePedAccums.view(),
                        deviceDigis.const_view(),
                        devicePackets.const_view());                        
    alpaka::wait(queue);
  }

  //copy back the accumulators to the host and check the results
  alpaka::memcpy(queue, hostPedAccums.buffer(), devicePedAccums.buffer());
  alpaka::memcpy(queue, hostCMAccums.buffer(), deviceCMAccums.buffer());
  alpaka::wait(queue);

  auto totalNoise = noise*sqrt(1+alpha*alpha);
  for (std::size_t idx = 0; idx < nDigis; ++idx) {
    auto const acc = hostPedAccums.view()[idx];
    REQUIRE(acc.N() == nEvents);
    const double mean = acc.A() / acc.N();
    const double variance = acc.AA() / acc.N() - mean * mean;
    REQUIRE(mean == Catch::Approx(pedestal).margin(tol_tot));
    REQUIRE(std::sqrt(std::max(0., variance)) == Catch::Approx(totalNoise).margin(tol_tot));
  }

  auto const finalCM = hostCMAccums.view()[0];
  for (auto cmIndex = 0; cmIndex < finalCM.C().size(); ++cmIndex) {
    const double mean = finalCM.C()[cmIndex] / nEvents;
    const double variance = finalCM.CC()(cmIndex, cmIndex) / nEvents - mean * mean;
    REQUIRE(mean == Catch::Approx(pedestal).margin(tol));
    REQUIRE(std::sqrt(std::max(0., variance)) == Catch::Approx(noise).margin(tol));
  }
}