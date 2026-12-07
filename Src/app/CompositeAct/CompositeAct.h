/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef APP_COMPOSITE_ACT_H
#define APP_COMPOSITE_ACT_H

#include "fw_active.h"
#include "fw_evt.h"
#include "fw_scxml_adapter.h"

#include "app_hsmn.h"
#include "fw_def.h"
#include "CompositeActModel.h"
#include "composite_act.h"

#include <array>
#include <cstdint>

#undef ADD_EVT
#define ADD_EVT(e_) e_,

#define COMPOSITE_ACT_TIMER_EVT \
  ADD_EVT(StateTimer)

#define COMPOSITE_ACT_PRIVATE_EVT \
  ADD_EVT(Done) \
  ADD_EVT(Failed)

class CompositeAct : public fw::Active {
 public:
  // Timer and private evt ids for this chart.
  class evt {
   public:
    enum : uint16_t {
      kTimerEvtStart = fw::TimerEvtStart(app::kCompositeAct),
      COMPOSITE_ACT_TIMER_EVT
    };

    enum : uint16_t {
      kPrivateEvtStart = fw::PrivateEvtStart(app::kCompositeAct),
      COMPOSITE_ACT_PRIVATE_EVT
    };
  };

  CompositeAct();

  bool Start() { return Active::Start(); }

  // Timer and private evt classes for this chart.
  class Failed : public fw::ErrorEvt {
   public:
    Failed(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef, fw::Reason reason = 0)
        : ErrorEvt(evt::Failed, error, origin, reason) {}
  };

 private:
  CompositeActModel model_;
  sc_composite_act machine_;
  fw::ScxmlAdapter<sc_composite_act> adapter_;

  alignas(8) std::array<uint8_t, kDefaultStackBytes> stack_;
  std::array<fw::os::QueueRingWord, kDefaultQueueDepth> queue_mem_;
};

#endif  // APP_COMPOSITE_ACT_H