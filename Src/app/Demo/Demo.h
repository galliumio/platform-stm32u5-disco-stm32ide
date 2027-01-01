/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef APP_DEMO_H
#define APP_DEMO_H

#include "fw_active.h"
#include "fw_evt.h"
#include "fw_scxml_adapter.h"

#include "app_hsmn.h"
#include "fw_def.h"
#include "DemoModel.h"
#include "demo_sm.h"

#include <array>

#undef ADD_EVT
#define ADD_EVT(e_) e_,

#define DEMO_TIMER_EVT \
  ADD_EVT(PingPauseTimer)

#define DEMO_PRIVATE_EVT \
  ADD_EVT(Done) \
  ADD_EVT(Failed) \
  ADD_EVT(Kickoff) \
  ADD_EVT(Wait)

class Demo : public fw::Active {
 public:
  // Timer and private evt ids for this chart.
  class evt {
   public:
    enum : uint16_t {
      kTimerEvtStart = fw::TimerEvtStart(app::kDemo),
      DEMO_TIMER_EVT
    };

    enum : uint16_t {
      kPrivateEvtStart = fw::PrivateEvtStart(app::kDemo),
      DEMO_PRIVATE_EVT
    };
  };

  Demo(char const* name, fw::Hsmn hsmn, uint8_t fw_priority, fw::Hsmn peer_hsmn,
       bool kickoff_ping);

  // Timer and private evt classes for this chart.
  class Failed : public fw::ErrorEvt {
   public:
    Failed(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef, fw::Reason reason = 0)
        : ErrorEvt(evt::Failed, error, origin, reason) {}
  };

 private:
  DemoModel model_;
  sc_demo machine_;
  fw::ScxmlAdapter<sc_demo> adapter_;

  alignas(8) std::array<uint8_t, kDefaultStackBytes> stack_;
  std::array<fw::os::QueueRingWord, kDefaultQueueDepth> queue_mem_;
};

#endif  // APP_DEMO_H
