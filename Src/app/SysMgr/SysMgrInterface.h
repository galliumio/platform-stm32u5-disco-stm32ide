/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef SYSMGR_INTERFACE_H
#define SYSMGR_INTERFACE_H

#include "app_config.h"
#include "app_hsmn.h"
#include "fw_def.h"
#include "fw_evt.h"
#include "fw_util.h"

#include "CompositeActInterface.h"
#include "SimpleActInterface.h"
#include "DemoInterface.h"

namespace app {

namespace evt {

#define SYSMGR_INTERFACE_EVT \
  ADD_EVT(SysMgrStartReq) \
  ADD_EVT(SysMgrStartCfm) \
  ADD_EVT(SysMgrStopReq) \
  ADD_EVT(SysMgrStopCfm) \
  ADD_EVT(SysMgrRestartReq) \
  ADD_EVT(SysMgrRestartCfm) \
  ADD_EVT(SysMgrCpuUtilReq)

#undef ADD_EVT
#define ADD_EVT(e_) e_,

enum : uint16_t {
  kSysMgrInterfaceEvtStart = fw::InterfaceEvtStart(kSysMgr),
  SYSMGR_INTERFACE_EVT
};

enum : fw::Reason {
  kSysMgrReasonUnspec = 0,
};

}  // namespace evt

constexpr uint32_t kSysMgrIdleCntInitMs = 200U;
constexpr uint32_t kSysMgrTimeoutMargin = 500U;

// Interface evt classes for SysMgr.
class SysMgrStartReq : public fw::Evt {
 public:
  // prestarting + max enabled child start + margin. Pass-through stages add 0.
  static constexpr uint32_t kTimeoutMs =
      kSysMgrIdleCntInitMs +
      fw::Max(APP_ENABLE_COMPOSITE_ACT ? CompositeActStartReq::kTimeoutMs : 0U,
              APP_ENABLE_SIMPLE_ACT ? SimpleActStartReq::kTimeoutMs : 0U,
              APP_ENABLE_DEMO_PING ? DemoStartReq::kTimeoutMs : 0U) +
      kSysMgrTimeoutMargin;

  SysMgrStartReq() : Evt(evt::SysMgrStartReq) {}
};

class SysMgrStopReq : public fw::Evt {
 public:
  // max enabled child stop + margin. Pass-through stages add 0.
  static constexpr uint32_t kTimeoutMs =
      fw::Max(APP_ENABLE_COMPOSITE_ACT ? CompositeActStopReq::kTimeoutMs : 0U,
              APP_ENABLE_SIMPLE_ACT ? SimpleActStopReq::kTimeoutMs : 0U,
              APP_ENABLE_DEMO_PING ? DemoStopReq::kTimeoutMs : 0U) +
      kSysMgrTimeoutMargin;

  SysMgrStopReq() : Evt(evt::SysMgrStopReq) {}
};

class SysMgrRestartReq : public fw::Evt {
 public:
  static constexpr uint32_t kTimeoutMs =
      SysMgrStopReq::kTimeoutMs + SysMgrStartReq::kTimeoutMs + kSysMgrTimeoutMargin;

  SysMgrRestartReq() : Evt(evt::SysMgrRestartReq) {}
};

class SysMgrStartCfm : public fw::ErrorEvt {
 public:
  SysMgrStartCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                 fw::Reason reason = evt::kSysMgrReasonUnspec)
      : ErrorEvt(evt::SysMgrStartCfm, error, origin, reason) {}
};

class SysMgrStopCfm : public fw::ErrorEvt {
 public:
  SysMgrStopCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                fw::Reason reason = evt::kSysMgrReasonUnspec)
      : ErrorEvt(evt::SysMgrStopCfm, error, origin, reason) {}
};

class SysMgrRestartCfm : public fw::ErrorEvt {
 public:
  SysMgrRestartCfm(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef,
                   fw::Reason reason = evt::kSysMgrReasonUnspec)
      : ErrorEvt(evt::SysMgrRestartCfm, error, origin, reason) {}
};

class SysMgrCpuUtilReq : public fw::Evt {
 public:
  explicit SysMgrCpuUtilReq(bool enable) : Evt(evt::SysMgrCpuUtilReq), enable_(enable) {}

  bool enable() const { return enable_; }

 private:
  bool enable_;
};

}  // namespace app

#endif  // SYSMGR_INTERFACE_H
