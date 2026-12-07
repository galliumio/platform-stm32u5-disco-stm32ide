/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * scxmlcc transition_actions and state_actions specializations.
 * Mirrors composite_reg.uxf (m.user is CompositeRegModel).
 ******************************************************************************/

#include "composite_reg.h"
#include "CompositeRegInterface.h"
#include "CompositeReg.h"
#include "CompositeRegModel.h"

#include "fw_error.h"
#include "fw_macro.h"

#include <cstdio>

using Machine = sc_composite_reg;

namespace {

#undef ADD_EVT
#define ADD_EVT(e_) #e_,

static char const* const kCompositeRegInterfaceEvtName[] = {
    "kCompositeRegInterfaceEvtStart",
    COMPOSITE_REG_INTERFACE_EVT
};

#undef ADD_EVT

}  // namespace

namespace app {

// TEMP debug helper for printf in this file (and CompositeActActions). Declared in
// CompositeRegInterface.h; a shared log layer will replace evt-name lookup later.
char const* CompositeRegEvtName(uint16_t const t) {
  if (fw::IsInterfaceEvt(t) && fw::EvtHsmn(t) == app::kCompositeReg) {
    uint8_t const i = fw::EvtIdx(t);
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

}  // namespace

// =============================================================================
// top
// =============================================================================

template <>
void Machine::transition_actions<&Machine::state::initial, Machine::scxml,
                                 Machine::state_root>::run(Machine::data_model&) {
}

// =============================================================================
// root
// =============================================================================

template <>
void Machine::transition_actions<&Machine::state::initial, Machine::state_root,
                                 Machine::state_stopped>::run(Machine::data_model&) {
}

template <>
void Machine::state_actions<Machine::state_root>::enter(Machine::data_model& m) {
  std::printf("[CompositeReg %u] enter root\n", static_cast<unsigned>(m.user.hsmn()));
}

// targetless catch-all
template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStartReq,
                                 Machine::state_root>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeReg %u] send %s (STATE)\n", static_cast<unsigned>(m.user.hsmn()),
              app::CompositeRegEvtName(app::evt::CompositeRegStartCfm));
  m.user.SendCfm(new app::CompositeRegStartCfm(fw::kErrorState, m.user.hsmn()),
                  m.user.e());
}

// =============================================================================
// stopped
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopped>::enter(Machine::data_model& m) {
  std::printf("[CompositeReg %u] enter stopped\n", static_cast<unsigned>(m.user.hsmn()));
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStartReq,
                                 Machine::state_stopped,
                                 Machine::state_started>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeReg %u] send %s (SUCCESS)\n", static_cast<unsigned>(m.user.hsmn()),
              app::CompositeRegEvtName(app::evt::CompositeRegStartCfm));
  m.user.SendCfm(new app::CompositeRegStartCfm(fw::kErrorSuccess), m.user.e());
}

// =============================================================================
// started
// =============================================================================

template <>
void Machine::state_actions<Machine::state_started>::enter(Machine::data_model& m) {
  std::printf("[CompositeReg %u] enter started\n", static_cast<unsigned>(m.user.hsmn()));
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStopReq, Machine::state_started,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeReg %u] send %s (SUCCESS)\n", static_cast<unsigned>(m.user.hsmn()),
              app::CompositeRegEvtName(app::evt::CompositeRegStopCfm));
  m.user.SendCfm(new app::CompositeRegStopCfm(fw::kErrorSuccess), m.user.e());
}
