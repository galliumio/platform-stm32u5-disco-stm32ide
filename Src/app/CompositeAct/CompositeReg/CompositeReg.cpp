/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * CompositeReg constructor and scxmlcc actions. Mirrors composite_reg.uxf (m.user is CompositeRegModel).
 ******************************************************************************/

#include "CompositeReg.h"
#include "app_hsmn.h"
#include "composite_reg_event_map.h"
#include "fw_assert.h"
#include "CompositeRegInterface.h"
#include "CompositeRegModel.h"
#include "fw_error.h"
#include "fw_macro.h"

#include <cstdio>

CompositeReg::CompositeReg(fw::Active* container, uint16_t index)
    : index_(index),
      model_(static_cast<fw::Hsmn>(app::kCompositeReg + index), container),
      machine_(model_),
      adapter_(model_, machine_, composite_reg_evt::type_to_handler) {
  FW_ASSERT(container != nullptr);
  FW_ASSERT(index < app::kCompositeRegCount);
  Attach(&adapter_, &model_);
}

using Machine = sc_composite_reg;

namespace {

#undef ADD_EVT
#define ADD_EVT(e_) #e_,

static char const* const kCompositeRegTimerEvtName[] = {
    "kCompositeRegTimerEvtStart",
    COMPOSITE_REG_TIMER_EVT
};

static char const* const kCompositeRegPrivateEvtName[] = {
    "kCompositeRegPrivateEvtStart",
    COMPOSITE_REG_PRIVATE_EVT
};

static char const* const kCompositeRegInterfaceEvtName[] = {
    "kCompositeRegInterfaceEvtStart",
    COMPOSITE_REG_INTERFACE_EVT
};

#undef ADD_EVT

}  // namespace

namespace app {

// TEMP debug helper for printf in this file (and CompositeAct.cpp). Declared in
// CompositeRegInterface.h; a shared log layer will replace evt-name lookup later.
char const* CompositeRegEvtName(uint16_t const t) {
  fw::Hsmn const hsmn = fw::EvtHsmn(t);
  if (hsmn != app::kCompositeReg) {
    return "?";
  }
  uint8_t const i = fw::EvtIdx(t);
  if (fw::IsTimerEvt(t)) {
    if (i < ARRAY_COUNT(kCompositeRegTimerEvtName)) {
      return kCompositeRegTimerEvtName[i];
    }
  } else if (fw::IsPrivateEvt(t)) {
    if (i < ARRAY_COUNT(kCompositeRegPrivateEvtName)) {
      return kCompositeRegPrivateEvtName[i];
    }
  } else if (fw::IsInterfaceEvt(t)) {
    if (i < ARRAY_COUNT(kCompositeRegInterfaceEvtName)) {
      return kCompositeRegInterfaceEvtName[i];
    }
  }
  return "?";
}

}  // namespace app

namespace {

void LogEvt(CompositeRegModel const& model) {
  fw::Evt const& e = model.e();
  std::printf("[CompositeReg %u] %s\n", static_cast<unsigned>(model.hsmn()),
              app::CompositeRegEvtName(e.type()));
}

void LogErrorEvt(CompositeRegModel const& model) {
  fw::Evt const& e = model.e();
  fw::ErrorEvt const& err = ERROR_EVT_CAST(e);
  std::printf("[CompositeReg %u] %s from %u seq=%u error=%u origin=%u reason=%u\n",
              static_cast<unsigned>(model.hsmn()), app::CompositeRegEvtName(e.type()),
              static_cast<unsigned>(e.from()), static_cast<unsigned>(e.seq()),
              static_cast<unsigned>(err.error()), static_cast<unsigned>(err.origin()),
              static_cast<unsigned>(err.reason()));
}

}  // namespace

// =============================================================================
// top
// =============================================================================

// initial
template <>
void Machine::transition_actions<&Machine::state::initial, Machine::scxml,
                                 Machine::state_root>::run(Machine::data_model&) {
}

// =============================================================================
// root
// =============================================================================

// initial
template <>
void Machine::transition_actions<&Machine::state::initial, Machine::state_root,
                                 Machine::state_stopped>::run(Machine::data_model&) {
}

template <>
void Machine::state_actions<Machine::state_root>::enter(Machine::data_model& m) {
  std::printf("[CompositeReg %u] enter root\n", static_cast<unsigned>(m.user.hsmn()));
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStartReq,
                                 Machine::state_root>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeReg %u] send %s (STATE)\n", static_cast<unsigned>(m.user.hsmn()),
              app::CompositeRegEvtName(app::evt::CompositeRegStartCfm));
  m.user.SendCfm(new app::CompositeRegStartCfm(fw::kErrorState, m.user.hsmn()), m.user.e());
}

// targeted
template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStopReq, Machine::state_root,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeReg %u] send %s (ABORTED)\n", static_cast<unsigned>(m.user.hsmn()),
                app::CompositeRegEvtName(app::evt::CompositeRegStartCfm));
  }
  m.user.SendCfm(new app::CompositeRegStartCfm(fw::kErrorAborted), m.user.in_evt_);
  m.user.in_evt_ = m.user.e();
}

// =============================================================================
// stopped
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopped>::enter(Machine::data_model& m) {
  std::printf("[CompositeReg %u] enter stopped\n", static_cast<unsigned>(m.user.hsmn()));
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStopReq,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeReg %u] send %s (SUCCESS)\n", static_cast<unsigned>(m.user.hsmn()),
              app::CompositeRegEvtName(app::evt::CompositeRegStopCfm));
  m.user.SendCfm(new app::CompositeRegStopCfm(fw::kErrorSuccess), m.user.e());
}

// targeted
template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStartReq,
                                 Machine::state_stopped,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.in_evt_ = m.user.e();
}

// =============================================================================
// starting
// =============================================================================

template <>
void Machine::state_actions<Machine::state_starting>::enter(Machine::data_model& m) {
  static_assert(app::CompositeRegStartReq::kTimeoutMs > app::kCompositeRegTestTimerMs);
  std::printf("[CompositeReg %u] enter starting\n", static_cast<unsigned>(m.user.hsmn()));
  m.user.test_timer_.Start(app::kCompositeRegTestTimerMs);
}

template <>
void Machine::state_actions<Machine::state_starting>::exit(Machine::data_model& m) {
  m.user.test_timer_.Stop();
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_TestTimer,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.Raise(new fw::Evt(CompositeReg::evt::Done));
}

// targeted
template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_starting,
                                 Machine::state_started>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeReg %u] send %s (SUCCESS)\n", static_cast<unsigned>(m.user.hsmn()),
                app::CompositeRegEvtName(app::evt::CompositeRegStartCfm));
  }
  m.user.SendCfm(new app::CompositeRegStartCfm(fw::kErrorSuccess), m.user.in_evt_);
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_starting,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& failed = ERROR_EVT_CAST(m.user.e());
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeReg %u] send %s\n", static_cast<unsigned>(m.user.hsmn()),
                app::CompositeRegEvtName(app::evt::CompositeRegStartCfm));
  }
  m.user.SendCfm(new app::CompositeRegStartCfm(failed.error(), failed.origin(), failed.reason()),
                  m.user.in_evt_);
}

// =============================================================================
// started
// =============================================================================

template <>
void Machine::state_actions<Machine::state_started>::enter(Machine::data_model& m) {
  std::printf("[CompositeReg %u] enter started\n", static_cast<unsigned>(m.user.hsmn()));
}

// =============================================================================
// stopping
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopping>::enter(Machine::data_model& m) {
  static_assert(app::CompositeRegStopReq::kTimeoutMs > app::kCompositeRegTestTimerMs);
  std::printf("[CompositeReg %u] enter stopping\n", static_cast<unsigned>(m.user.hsmn()));
  m.user.test_timer_.Start(app::kCompositeRegTestTimerMs);
}

template <>
void Machine::state_actions<Machine::state_stopping>::exit(Machine::data_model& m) {
  m.user.test_timer_.Stop();
  std::printf("[CompositeReg %u] recall\n", static_cast<unsigned>(m.user.hsmn()));
  m.user.Recall();
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_TestTimer,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.Raise(new fw::Evt(CompositeReg::evt::Done));
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStopReq,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeReg %u] defer\n", static_cast<unsigned>(m.user.hsmn()));
  m.user.Defer();
}

// targeted
template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_stopping,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeReg %u] send %s (SUCCESS)\n", static_cast<unsigned>(m.user.hsmn()),
                app::CompositeRegEvtName(app::evt::CompositeRegStopCfm));
  }
  m.user.SendCfm(new app::CompositeRegStopCfm(fw::kErrorSuccess), m.user.in_evt_);
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_stopping,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& failed = ERROR_EVT_CAST(m.user.e());
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeReg %u] send %s\n", static_cast<unsigned>(m.user.hsmn()),
                app::CompositeRegEvtName(app::evt::CompositeRegStopCfm));
  }
  m.user.SendCfm(new app::CompositeRegStopCfm(failed.error(), failed.origin(), failed.reason()),
                  m.user.in_evt_);
}

// =============================================================================
// fault
// =============================================================================

template <>
void Machine::state_actions<Machine::state_fault>::enter(Machine::data_model& m) {
  std::printf("[CompositeReg %u] enter fault\n", static_cast<unsigned>(m.user.hsmn()));
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStopReq,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeReg %u] send %s (STATE)\n", static_cast<unsigned>(m.user.hsmn()),
              app::CompositeRegEvtName(app::evt::CompositeRegStopCfm));
  m.user.SendCfm(new app::CompositeRegStopCfm(fw::kErrorState, m.user.hsmn()), m.user.e());
}
