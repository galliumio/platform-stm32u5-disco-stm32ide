/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Demo interface Req/Cfm events.
 ******************************************************************************/

#ifndef DEMO_INTERFACE_H
#define DEMO_INTERFACE_H

#include "app_hsmn.h"
#include "fw_def.h"
#include "fw_evt.h"

namespace app {

namespace evt {

#define DEMO_INTERFACE_EVT \
  ADD_EVT(DemoStartReq) \
  ADD_EVT(DemoStartCfm) \
  ADD_EVT(DemoStopReq) \
  ADD_EVT(DemoStopCfm) \
  ADD_EVT(DemoPingReq) \
  ADD_EVT(DemoPingCfm)

#undef ADD_EVT
#define ADD_EVT(e_) e_,

enum : uint16_t {
  kDemoInterfaceEvtStart = fw::InterfaceEvtStart(kDemo),
  DEMO_INTERFACE_EVT
};

enum : fw::Reason {
  kDemoReasonUnspec = 0,
};

}  // namespace evt

constexpr uint32_t kDemoTimeoutMargin = 500U;

// Interface evt classes for Demo.
class DemoStartReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs = kDemoTimeoutMargin;

  DemoStartReq() : Evt(evt::DemoStartReq) {}
};

class DemoStopReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs = kDemoTimeoutMargin;

  DemoStopReq() : Evt(evt::DemoStopReq) {}
};

class DemoStartCfm : public fw::ErrorEvt {
 public:
  DemoStartCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
               fw::Reason reason = evt::kDemoReasonUnspec)
      : ErrorEvt(evt::DemoStartCfm, error, origin, reason) {}
};

class DemoStopCfm : public fw::ErrorEvt {
 public:
  DemoStopCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
              fw::Reason reason = evt::kDemoReasonUnspec)
      : ErrorEvt(evt::DemoStopCfm, error, origin, reason) {}
};

class DemoPingReq : public fw::Evt {
 public:
  DemoPingReq() : Evt(evt::DemoPingReq) {}
};

class DemoPingCfm : public fw::ErrorEvt {
 public:
  DemoPingCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
              fw::Reason reason = evt::kDemoReasonUnspec)
      : ErrorEvt(evt::DemoPingCfm, error, origin, reason) {}
};

}  // namespace app

#endif  // DEMO_INTERFACE_H
