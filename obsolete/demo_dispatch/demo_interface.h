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
  ADD_EVT(DemoPingReq) \
  ADD_EVT(DemoPingCfm)

#undef ADD_EVT
#define ADD_EVT(e_) e_,

enum : uint16_t {
  kDemoInterfaceEvtStart = fw::InterfaceEvtStart(kDemo),
  DEMO_INTERFACE_EVT
};

}  // namespace evt

// Interface evt classes for Demo.
class DemoPingReq : public fw::Evt {
 public:
  DemoPingReq(fw::Hsmn to, fw::Hsmn from, fw::Sequence seq = 0)
      : Evt(evt::DemoPingReq, to, from, seq) {}
};

class DemoPingCfm : public fw::Evt {
 public:
  DemoPingCfm(fw::Hsmn to, fw::Hsmn from, fw::Sequence seq)
      : Evt(evt::DemoPingCfm, to, from, seq) {}
};

}  // namespace app

#endif  // DEMO_INTERFACE_H
