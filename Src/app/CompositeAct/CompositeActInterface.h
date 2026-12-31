/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef COMPOSITE_ACT_INTERFACE_H
#define COMPOSITE_ACT_INTERFACE_H

#include "app_hsmn.h"
#include "fw_def.h"
#include "fw_evt.h"

#include "CompositeRegInterface.h"

namespace app {

namespace evt {

#define COMPOSITE_ACT_INTERFACE_EVT \
  ADD_EVT(CompositeActStartReq) \
  ADD_EVT(CompositeActStartCfm) \
  ADD_EVT(CompositeActStopReq) \
  ADD_EVT(CompositeActStopCfm)

#undef ADD_EVT
#define ADD_EVT(e_) e_,

enum : uint16_t {
  kCompositeActInterfaceEvtStart = fw::InterfaceEvtStart(kCompositeAct),
  COMPOSITE_ACT_INTERFACE_EVT
};

enum : fw::Reason {
  kCompositeActReasonUnspec = 0,
};

}  // namespace evt

constexpr uint32_t kCompositeActTimeoutMargin = 250U;

// Interface evt classes for CompositeAct.
class CompositeActStartReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs =
      CompositeRegStartReq::kTimeoutMs + kCompositeActTimeoutMargin;

  CompositeActStartReq() : Evt(evt::CompositeActStartReq) {}
};

class CompositeActStopReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs =
      CompositeRegStopReq::kTimeoutMs + kCompositeActTimeoutMargin;

  CompositeActStopReq() : Evt(evt::CompositeActStopReq) {}
};

class CompositeActStartCfm : public fw::ErrorEvt {
 public:
  CompositeActStartCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                       fw::Reason reason = evt::kCompositeActReasonUnspec)
      : ErrorEvt(evt::CompositeActStartCfm, error, origin, reason) {}
};

class CompositeActStopCfm : public fw::ErrorEvt {
 public:
  CompositeActStopCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                      fw::Reason reason = evt::kCompositeActReasonUnspec)
      : ErrorEvt(evt::CompositeActStopCfm, error, origin, reason) {}
};

}  // namespace app

#endif  // COMPOSITE_ACT_INTERFACE_H
