/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * scxmlcc transition_actions and state_actions specializations.
 * Mirrors simple_act.uxf pseudocode (m.user is SimpleActModel).
 ******************************************************************************/

#include "simple_act.h"
#include "SimpleActInterface.h"
#include "SimpleAct.h"
#include "SimpleActModel.h"

#include "fw_error.h"
#include "fw_macro.h"
#include "fw_pool.h"
#include "main.h"

#include <cstdio>

using Machine = sc_simple_act;

namespace {

#undef ADD_EVT
#define ADD_EVT(e_) #e_,

static char const* const kSimpleActTimerEvtName[] = {
    "kSimpleActTimerEvtStart",
    SIMPLE_ACT_TIMER_EVT
};

static char const* const kSimpleActPrivateEvtName[] = {
    "kSimpleActPrivateEvtStart",
    SIMPLE_ACT_PRIVATE_EVT
};

static char const* const kSimpleActInterfaceEvtName[] = {
    "kSimpleActInterfaceEvtStart",
    SIMPLE_ACT_INTERFACE_EVT
};

#undef ADD_EVT

// Returns the name for a packed evt type (fw::EvtIdx tables).
char const* SimpleActEvtName(uint16_t const t) {
  if (fw::IsTimerEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kSimpleActTimerEvtName)) {
      return kSimpleActTimerEvtName[i];
    }
  } else if (fw::IsPrivateEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kSimpleActPrivateEvtName)) {
      return kSimpleActPrivateEvtName[i];
    }
  } else if (fw::IsInterfaceEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kSimpleActInterfaceEvtName)) {
      return kSimpleActInterfaceEvtName[i];
    }
  }
  return "?";
}

// Discovery board LEDs (active-low).
void GreenLedOn() {
  HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
}

void GreenLedOff() {
  HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
}

void RedLedOn() {
  HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
}

void RedLedOff() {
  HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
}

// Logs the curr_evt type name.
void LogEvt(SimpleActModel const* model) {
  if (model == nullptr) {
    return;
  }
  fw::Evt const* const e = model->curr_evt();
  if (e == nullptr) {
    return;
  }
  std::printf("[SimpleAct] %s\n", SimpleActEvtName(e->type()));
}

// Logs error events with printf until a fw_log helper exists.
void LogErrorEvt(SimpleActModel const* model) {
  if (model == nullptr) {
    return;
  }
  fw::Evt const* const e = model->curr_evt();
  if (e == nullptr) {
    return;
  }
  fw::ErrorEvt const& err = ERROR_EVT_CAST(*e);
  std::printf("[SimpleAct] %s from %u seq=%u error=%u origin=%u reason=%u\n",
              SimpleActEvtName(e->type()), static_cast<unsigned>(e->from()),
              static_cast<unsigned>(e->seq()), static_cast<unsigned>(err.error()),
              static_cast<unsigned>(err.origin()), static_cast<unsigned>(err.reason()));
}

}  // namespace

// =============================================================================
// top
// =============================================================================

// initial
template <>
void Machine::transition_actions<&Machine::state::initial, Machine::scxml,
                                 Machine::state_root>::run(Machine::data_model& m) {
  LogEvt(m.user);
}

// =============================================================================
// root
// =============================================================================

// initial
template <>
void Machine::transition_actions<&Machine::state::initial, Machine::state_root,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
}

template <>
void Machine::state_actions<Machine::state_root>::enter(Machine::data_model&) {
  std::printf("[SimpleAct] enter root\n");

  void* const payload = fw::pool::Alloc(8);
  fw::pool::BlockHdr const* const hdr = fw::pool::HdrFromPayload(payload);
  std::printf("[SimpleAct] generic pool alloc tier=%u payload=%p\n",
              static_cast<unsigned>(hdr->tier_), payload);
  fw::pool::FreePayload(payload);
  std::printf("[SimpleAct] generic pool free\n");
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_SimpleActStartReq, Machine::state_root,
                                 Machine::no_state>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SimpleAct] send %s (STATE)\n", SimpleActEvtName(app::evt::SimpleActStartCfm));
  m.user->SendCfm(new app::SimpleActStartCfm(fw::kErrorState, m.user->hsmn()), *m.user->curr_evt());
}

// targeted
template <>
void Machine::transition_actions<&Machine::state::event_SimpleActStopReq, Machine::state_root,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  // Printf only when a saved req is present.
  if (m.user->in_evt.in_use()) {
    std::printf("[SimpleAct] send %s (ABORTED)\n", SimpleActEvtName(app::evt::SimpleActStartCfm));
  }
  m.user->SendCfm(new app::SimpleActStartCfm(fw::kErrorAborted), m.user->in_evt);
  m.user->in_evt = *m.user->curr_evt();
}

// =============================================================================
// stopped
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopped>::enter(Machine::data_model&) {
  std::printf("[SimpleAct] enter stopped\n");
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_SimpleActStopReq, Machine::state_stopped,
                                 Machine::no_state>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SimpleAct] send %s (SUCCESS)\n", SimpleActEvtName(app::evt::SimpleActStopCfm));
  m.user->SendCfm(new app::SimpleActStopCfm(fw::kErrorSuccess), *m.user->curr_evt());
}

// targeted
template <>
void Machine::transition_actions<&Machine::state::event_SimpleActStartReq, Machine::state_stopped,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user->in_evt = *m.user->curr_evt();
}

// =============================================================================
// starting
// =============================================================================

template <>
void Machine::state_actions<Machine::state_starting>::enter(Machine::data_model& m) {
  std::printf("[SimpleAct] enter starting\n");
  m.user->test_timer_.Start(SimpleAct::kTestTimerMs);
  GreenLedOn();
}

template <>
void Machine::state_actions<Machine::state_starting>::exit(Machine::data_model& m) {
  m.user->test_timer_.Stop();
  GreenLedOff();
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_TestTimer, Machine::state_starting>::run(
    Machine::data_model& m) {
  LogEvt(m.user);
#if SIMPLE_ACT_TEST_TIMER_RAISE_FAILED
  m.user->Raise(new SimpleAct::Failed(fw::kErrorTimeout, m.user->hsmn(),
                                      app::evt::kSimpleActReasonTestOnly));
#else
  m.user->Raise(new fw::Evt(SimpleAct::evt::Done));
#endif
}

// targeted
template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_starting,
                                 Machine::state_started>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user->in_evt.in_use()) {
    std::printf("[SimpleAct] send %s (SUCCESS)\n", SimpleActEvtName(app::evt::SimpleActStartCfm));
  }
  m.user->SendCfm(new app::SimpleActStartCfm(fw::kErrorSuccess), m.user->in_evt);
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_starting,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& failed = ERROR_EVT_CAST(*m.user->curr_evt());
  if (m.user->in_evt.in_use()) {
    std::printf("[SimpleAct] send %s\n", SimpleActEvtName(app::evt::SimpleActStartCfm));
  }
  m.user->SendCfm(new app::SimpleActStartCfm(failed.error(), failed.origin(), failed.reason()),
                  m.user->in_evt);
}

// =============================================================================
// started
// =============================================================================

template <>
void Machine::state_actions<Machine::state_started>::enter(Machine::data_model&) {
  std::printf("[SimpleAct] enter started\n");
  RedLedOn();
}

template <>
void Machine::state_actions<Machine::state_started>::exit(Machine::data_model&) {
  RedLedOff();
}

// =============================================================================
// stopping
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopping>::enter(Machine::data_model& m) {
  std::printf("[SimpleAct] enter stopping\n");
  m.user->test_timer_.Start(SimpleAct::kTestTimerMs);
  GreenLedOn();
}

template <>
void Machine::state_actions<Machine::state_stopping>::exit(Machine::data_model& m) {
  m.user->test_timer_.Stop();
  GreenLedOff();
  std::printf("[SimpleAct] recall\n");
  m.user->Recall();
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_TestTimer, Machine::state_stopping>::run(
    Machine::data_model& m) {
  LogEvt(m.user);
  m.user->Raise(new fw::Evt(SimpleAct::evt::Done));
}

template <>
void Machine::transition_actions<&Machine::state::event_SimpleActStopReq, Machine::state_stopping,
                                 Machine::no_state>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SimpleAct] defer\n");
  m.user->Defer();
}

// targeted
template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_stopping,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user->in_evt.in_use()) {
    std::printf("[SimpleAct] send %s (SUCCESS)\n", SimpleActEvtName(app::evt::SimpleActStopCfm));
  }
  m.user->SendCfm(new app::SimpleActStopCfm(fw::kErrorSuccess), m.user->in_evt);
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_stopping,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& failed = ERROR_EVT_CAST(*m.user->curr_evt());
  if (m.user->in_evt.in_use()) {
    std::printf("[SimpleAct] send %s\n", SimpleActEvtName(app::evt::SimpleActStopCfm));
  }
  m.user->SendCfm(new app::SimpleActStopCfm(failed.error(), failed.origin(), failed.reason()),
                  m.user->in_evt);
}

// =============================================================================
// fault
// =============================================================================

template <>
void Machine::state_actions<Machine::state_fault>::enter(Machine::data_model&) {
  std::printf("[SimpleAct] enter fault\n");
}

// targetless
template <>
void Machine::transition_actions<&Machine::state::event_SimpleActStopReq, Machine::state_fault,
                                 Machine::no_state>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SimpleAct] send %s (STATE)\n", SimpleActEvtName(app::evt::SimpleActStopCfm));
  m.user->SendCfm(new app::SimpleActStopCfm(fw::kErrorState, m.user->hsmn()), *m.user->curr_evt());
}