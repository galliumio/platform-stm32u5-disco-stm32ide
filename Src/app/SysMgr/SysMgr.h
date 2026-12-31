/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef APP_SYSMGR_H
#define APP_SYSMGR_H

#include "fw_active.h"
#include "fw_evt.h"
#include "fw_scxml_adapter.h"

#include "app_hsmn.h"
#include "fw_def.h"
#include "SysMgrModel.h"
#include "sys_mgr.h"

#include <array>

#undef ADD_EVT
#define ADD_EVT(e_) e_,

#define SYSMGR_TIMER_EVT \
  ADD_EVT(StateTimer) \
  ADD_EVT(IdleCntTimer)

#define SYSMGR_PRIVATE_EVT \
  ADD_EVT(Done) \
  ADD_EVT(Failed) \
  ADD_EVT(Next)

class SysMgr : public fw::Active {
 public:
  // Timer and private evt ids for this chart.
  class evt {
   public:
    enum : uint16_t {
      kTimerEvtStart = fw::TimerEvtStart(app::kSysMgr),
      SYSMGR_TIMER_EVT
    };

    enum : uint16_t {
      kPrivateEvtStart = fw::PrivateEvtStart(app::kSysMgr),
      SYSMGR_PRIVATE_EVT
    };
  };

  SysMgr();

  // Timer and private evt classes for this chart.
  class Failed : public fw::ErrorEvt {
   public:
    Failed(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef, fw::Reason reason = 0)
        : ErrorEvt(evt::Failed, error, origin, reason) {}
  };

 private:
  SysMgrModel model_;
  sc_sys_mgr machine_;
  fw::ScxmlAdapter<sc_sys_mgr> adapter_;

  alignas(8) std::array<uint8_t, kDefaultStackBytes> stack_;
  std::array<fw::os::QueueRingWord, kDefaultQueueDepth> queue_mem_;
};

#endif  // APP_SYSMGR_H
