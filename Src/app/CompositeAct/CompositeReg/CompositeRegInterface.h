/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef COMPOSITE_REG_INTERFACE_H
#define COMPOSITE_REG_INTERFACE_H

#include "app_hsmn.h"
#include "fw_def.h"
#include "fw_evt.h"

namespace app {

namespace evt {

#define COMPOSITE_REG_INTERFACE_EVT \
  ADD_EVT(CompositeRegStartReq) \
  ADD_EVT(CompositeRegStartCfm) \
  ADD_EVT(CompositeRegStopReq) \
  ADD_EVT(CompositeRegStopCfm)

#undef ADD_EVT
#define ADD_EVT(e_) e_,

enum : uint16_t {
  kCompositeRegInterfaceEvtStart = fw::InterfaceEvtStart(kCompositeReg),
  COMPOSITE_REG_INTERFACE_EVT
};

enum : fw::Reason {
  kCompositeRegReasonUnspec = 0,
};

}  // namespace evt

constexpr uint32_t kCompositeRegTestTimerMs = 200U;
constexpr uint32_t kCompositeRegTimeoutMargin = 50U;

// Interface evt classes for CompositeReg.
class CompositeRegStartReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs =
      kCompositeRegTestTimerMs + kCompositeRegTimeoutMargin;

  CompositeRegStartReq() : Evt(evt::CompositeRegStartReq) {}
};

class CompositeRegStopReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs =
      kCompositeRegTestTimerMs + kCompositeRegTimeoutMargin;

  CompositeRegStopReq() : Evt(evt::CompositeRegStopReq) {}
};

class CompositeRegStartCfm : public fw::ErrorEvt {
 public:
  CompositeRegStartCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                       fw::Reason reason = evt::kCompositeRegReasonUnspec)
      : ErrorEvt(evt::CompositeRegStartCfm, error, origin, reason) {}
};

class CompositeRegStopCfm : public fw::ErrorEvt {
 public:
  CompositeRegStopCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                      fw::Reason reason = evt::kCompositeRegReasonUnspec)
      : ErrorEvt(evt::CompositeRegStopCfm, error, origin, reason) {}
};

// Debug printf naming (table in CompositeReg.cpp). A shared log layer will own this later.
char const* CompositeRegEvtName(uint16_t type);

}  // namespace app

#endif  // COMPOSITE_REG_INTERFACE_H
