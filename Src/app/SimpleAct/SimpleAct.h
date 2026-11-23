/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef APP_SIMPLE_ACT_H
#define APP_SIMPLE_ACT_H

#include "fw_active.h"
#include "fw_evt.h"
#include "fw_scxml_adapter.h"

#include "app_hsmn.h"
#include "fw_def.h"
#include "SimpleActModel.h"
#include "simple_act.h"

#include <array>
#include <cstdint>

// When 1, starting::TestTimer raises Failed instead of Done.
#ifndef SIMPLE_ACT_TEST_TIMER_RAISE_FAILED
#define SIMPLE_ACT_TEST_TIMER_RAISE_FAILED 0
#endif

#undef ADD_EVT
#define ADD_EVT(e_) e_,

#define SIMPLE_ACT_TIMER_EVT \
  ADD_EVT(TestTimer)

#define SIMPLE_ACT_PRIVATE_EVT \
  ADD_EVT(Done) \
  ADD_EVT(Failed)

class SimpleAct : public fw::Active {
 public:
  // Test timer period (milliseconds).
  static constexpr uint32_t kTestTimerMs = 2000U;

  // Timer and private evt ids for this chart.
  class evt {
   public:
    enum : uint16_t {
      kTimerEvtStart = fw::TimerEvtStart(app::kSimpleAct),
      SIMPLE_ACT_TIMER_EVT
    };

    enum : uint16_t {
      kPrivateEvtStart = fw::PrivateEvtStart(app::kSimpleAct),
      SIMPLE_ACT_PRIVATE_EVT
    };
  };

  SimpleAct();

  bool Start() { return Active::Start(); }

  // Timer and private evt classes for this chart.
  class Failed : public fw::ErrorEvt {
   public:
    Failed(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef, fw::Reason reason = 0)
        : ErrorEvt(evt::Failed, error, origin, reason) {}
  };

 private:
  SimpleActModel model_;
  sc_simple_act machine_;
  fw::ScxmlAdapter<sc_simple_act> adapter_;

  alignas(8) std::array<uint8_t, kDefaultStackBytes> stack_;
  std::array<fw::os::QueueRingWord, kDefaultQueueDepth> queue_mem_;
};

#endif  // APP_SIMPLE_ACT_H