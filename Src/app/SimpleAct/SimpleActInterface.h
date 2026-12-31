/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef SIMPLE_ACT_INTERFACE_H
#define SIMPLE_ACT_INTERFACE_H

#include "app_hsmn.h"
#include "fw_def.h"
#include "fw_evt.h"

namespace app {

namespace evt {

#define SIMPLE_ACT_INTERFACE_EVT \
  ADD_EVT(SimpleActStartReq) \
  ADD_EVT(SimpleActStartCfm) \
  ADD_EVT(SimpleActStopReq) \
  ADD_EVT(SimpleActStopCfm)

#undef ADD_EVT
#define ADD_EVT(e_) e_,

enum : uint16_t {
  kSimpleActInterfaceEvtStart = fw::InterfaceEvtStart(kSimpleAct),
  SIMPLE_ACT_INTERFACE_EVT
};

enum : fw::Reason {
  kSimpleActReasonUnspec = 0,
  kSimpleActReasonTestOnly,
};

}  // namespace evt

constexpr uint32_t kSimpleActTestTimerMs = 2000U;
constexpr uint32_t kSimpleActTimeoutMargin = 500U;

// Interface evt classes for SimpleAct.
class SimpleActStartReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs =
      kSimpleActTestTimerMs + kSimpleActTimeoutMargin;

  SimpleActStartReq() : Evt(evt::SimpleActStartReq) {}
};

class SimpleActStopReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs =
      kSimpleActTestTimerMs + kSimpleActTimeoutMargin;

  SimpleActStopReq() : Evt(evt::SimpleActStopReq) {}
};

class SimpleActStartCfm : public fw::ErrorEvt {
 public:
  SimpleActStartCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                    fw::Reason reason = evt::kSimpleActReasonUnspec)
      : ErrorEvt(evt::SimpleActStartCfm, error, origin, reason) {}
};

class SimpleActStopCfm : public fw::ErrorEvt {
 public:
  SimpleActStopCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                   fw::Reason reason = evt::kSimpleActReasonUnspec)
      : ErrorEvt(evt::SimpleActStopCfm, error, origin, reason) {}
};

}  // namespace app

#endif  // SIMPLE_ACT_INTERFACE_H
