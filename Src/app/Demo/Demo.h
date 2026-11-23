/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef APP_DEMO_H
#define APP_DEMO_H

#include "fw_active.h"
#include "fw_timer.h"

#include "app_hsmn.h"
#include "fw_def.h"

#include <array>
#include <cstdint>

// Demo timer-band evt ids (not in demo_interface.h).
namespace app {

enum : uint16_t {
  kDemoTimerEvtStart = fw::TimerEvtStart(kDemo),
  PingPauseTimer,
};

}  // namespace app

class Demo : public fw::Active {
 public:
  Demo(char const* name, fw::Hsmn hsmn, uint8_t fw_priority, fw::Hsmn peer_hsmn,
       bool kickoff_ping);

  bool Start() { return Active::Start(); }

 protected:
  void OnStart() override;
  void Dispatch(fw::Evt* evt) override;

 private:
  void SetPingLed();
  void ClearPingLed();
  void PostPingReq();
  void SendPingCfm(fw::Evt const* req);

  alignas(8) std::array<uint8_t, kDefaultStackBytes> stack_;
  std::array<fw::os::QueueRingWord, kDefaultQueueDepth> queue_mem_;

  fw::Hsmn peer_hsmn_;
  fw::Sequence next_ping_seq_{1};
  // Tracks seq of the last DemoPingReq posted.
  fw::Sequence pending_ping_seq_{0};
  fw::Timer ping_pause_timer_;
  bool kickoff_ping_;

  static constexpr uint32_t kPingPauseMs = 500;
};

#endif  // APP_DEMO_H
