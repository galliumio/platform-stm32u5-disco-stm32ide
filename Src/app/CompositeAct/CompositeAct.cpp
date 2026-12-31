/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * CompositeAct constructor and scxmlcc actions. Mirrors composite_act.uxf (m.user is CompositeActModel).
 ******************************************************************************/

#include "CompositeAct.h"
#include "composite_act_event_map.h"
#include "CompositeActInterface.h"
#include "CompositeActModel.h"
#include "CompositeReg.h"
#include "CompositeRegInterface.h"
#include "fw_error.h"
#include "fw_macro.h"
#include "main.h"

#include <cstdio>

CompositeAct::CompositeAct()
    : fw::Active("CompositeAct", app::kCompositeAct, app::kPrioCompositeAct, fw::MakeSpan(stack_),
                 fw::MakeSpan(queue_mem_)),
      model_(hsmn(), this),
      machine_(model_),
      adapter_(model_, machine_, composite_act_evt::type_to_handler) {
  RegisterHsm(&adapter_, &model_);
}

using Machine = sc_composite_act;

namespace {

#undef ADD_EVT
#define ADD_EVT(e_) #e_,

static char const* const kCompositeActTimerEvtName[] = {
    "kCompositeActTimerEvtStart",
    COMPOSITE_ACT_TIMER_EVT
};

static char const* const kCompositeActPrivateEvtName[] = {
    "kCompositeActPrivateEvtStart",
    COMPOSITE_ACT_PRIVATE_EVT
};

static char const* const kCompositeActInterfaceEvtName[] = {
    "kCompositeActInterfaceEvtStart",
    COMPOSITE_ACT_INTERFACE_EVT
};

#undef ADD_EVT

char const* CompositeActEvtName(uint16_t const t) {
  if (fw::IsTimerEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kCompositeActTimerEvtName)) {
      return kCompositeActTimerEvtName[i];
    }
  } else if (fw::IsPrivateEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kCompositeActPrivateEvtName)) {
      return kCompositeActPrivateEvtName[i];
    }
  } else if (fw::IsInterfaceEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    fw::Hsmn const hsmn = fw::EvtHsmn(t);
    if (hsmn == app::kCompositeAct && i < ARRAY_COUNT(kCompositeActInterfaceEvtName)) {
      return kCompositeActInterfaceEvtName[i];
    }
    if (hsmn == app::kCompositeReg) {
      // TEMP: until a shared log layer names interface events by origin.
      return app::CompositeRegEvtName(t);
    }
  }
  return "?";
}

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

void LogEvt(CompositeActModel const& model) {
  fw::Evt const& e = model.e();
  std::printf("[CompositeAct] %s\n", CompositeActEvtName(e.type()));
}

void LogErrorEvt(CompositeActModel const& model) {
  fw::Evt const& e = model.e();
  fw::ErrorEvt const& err = ERROR_EVT_CAST(e);
  std::printf("[CompositeAct] %s from %u seq=%u error=%u origin=%u reason=%u\n",
              CompositeActEvtName(e.type()), static_cast<unsigned>(e.from()),
              static_cast<unsigned>(e.seq()), static_cast<unsigned>(err.error()),
              static_cast<unsigned>(err.origin()), static_cast<unsigned>(err.reason()));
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
  std::printf("[CompositeAct] enter root\n");
  for (uint8_t i = 0; i < CompositeActModel::kRegionCount; ++i) {
    m.user.regions_[i].Init();
  }
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeActStartReq,
                                 Machine::state_root>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeAct] send %s (STATE)\n",
              CompositeActEvtName(app::evt::CompositeActStartCfm));
  m.user.SendCfm(new app::CompositeActStartCfm(fw::kErrorState, m.user.hsmn()),
                  m.user.e());
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeActStopReq, Machine::state_root,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeAct] send %s (ABORTED)\n",
                CompositeActEvtName(app::evt::CompositeActStartCfm));
  }
  m.user.SendCfm(new app::CompositeActStartCfm(fw::kErrorAborted), m.user.in_evt_);
  m.user.in_evt_ = m.user.e();
}

// =============================================================================
// stopped
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopped>::enter(Machine::data_model&) {
  std::printf("[CompositeAct] enter stopped\n");
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeActStopReq,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeAct] send %s (SUCCESS)\n",
              CompositeActEvtName(app::evt::CompositeActStopCfm));
  m.user.SendCfm(new app::CompositeActStopCfm(fw::kErrorSuccess), m.user.e());
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeActStartReq,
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
  static_assert(app::CompositeActStartReq::kTimeoutMs > app::CompositeRegStartReq::kTimeoutMs);
  std::printf("[CompositeAct] enter starting\n");
  m.user.state_timer_.Start(app::CompositeActStartReq::kTimeoutMs);
  GreenLedOn();
  for (uint8_t i = 0; i < CompositeActModel::kRegionCount; ++i) {
    fw::Hsmn const to = static_cast<fw::Hsmn>(app::kCompositeReg + i);
    m.user.SendReq(new app::CompositeRegStartReq(), to, (i == 0));
  }
}

template <>
void Machine::state_actions<Machine::state_starting>::exit(Machine::data_model& m) {
  m.user.state_timer_.Stop();
  GreenLedOff();
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStartCfm,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& cfm = ERROR_EVT_CAST(m.user.e());
  bool all_received = false;
  if (!m.user.CheckCfm(cfm, all_received)) {
    m.user.Raise(new CompositeAct::Failed(cfm.error(), cfm.origin(), cfm.reason()));
  } else if (all_received) {
    m.user.Raise(new fw::Evt(CompositeAct::evt::Done));
  }
}

template <>
void Machine::transition_actions<&Machine::state::event_StateTimer,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.Raise(new CompositeAct::Failed(fw::kErrorTimeout, m.user.hsmn()));
}

template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_starting,
                                 Machine::state_started>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeAct] send %s (SUCCESS)\n",
                CompositeActEvtName(app::evt::CompositeActStartCfm));
  }
  m.user.SendCfm(new app::CompositeActStartCfm(fw::kErrorSuccess), m.user.in_evt_);
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_starting,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& failed = ERROR_EVT_CAST(m.user.e());
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeAct] send %s\n", CompositeActEvtName(app::evt::CompositeActStartCfm));
  }
  m.user.SendCfm(new app::CompositeActStartCfm(failed.error(), failed.origin(), failed.reason()),
                  m.user.in_evt_);
}

// =============================================================================
// started
// =============================================================================

template <>
void Machine::state_actions<Machine::state_started>::enter(Machine::data_model&) {
  std::printf("[CompositeAct] enter started\n");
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
  static_assert(app::CompositeActStopReq::kTimeoutMs > app::CompositeRegStopReq::kTimeoutMs);
  std::printf("[CompositeAct] enter stopping\n");
  m.user.state_timer_.Start(app::CompositeActStopReq::kTimeoutMs);
  GreenLedOn();
  for (uint8_t i = 0; i < CompositeActModel::kRegionCount; ++i) {
    fw::Hsmn const to = static_cast<fw::Hsmn>(app::kCompositeReg + i);
    m.user.SendReq(new app::CompositeRegStopReq(), to, (i == 0));
  }
}

template <>
void Machine::state_actions<Machine::state_stopping>::exit(Machine::data_model& m) {
  m.user.state_timer_.Stop();
  GreenLedOff();
  std::printf("[CompositeAct] recall\n");
  m.user.Recall();
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeActStopReq,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeAct] defer\n");
  m.user.Defer();
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeRegStopCfm,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& cfm = ERROR_EVT_CAST(m.user.e());
  bool all_received = false;
  if (!m.user.CheckCfm(cfm, all_received)) {
    m.user.Raise(new CompositeAct::Failed(cfm.error(), cfm.origin(), cfm.reason()));
  } else if (all_received) {
    m.user.Raise(new fw::Evt(CompositeAct::evt::Done));
  }
}

template <>
void Machine::transition_actions<&Machine::state::event_StateTimer,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.Raise(new CompositeAct::Failed(fw::kErrorTimeout, m.user.hsmn()));
}

template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_stopping,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeAct] send %s (SUCCESS)\n",
                CompositeActEvtName(app::evt::CompositeActStopCfm));
  }
  m.user.SendCfm(new app::CompositeActStopCfm(fw::kErrorSuccess), m.user.in_evt_);
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_stopping,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& failed = ERROR_EVT_CAST(m.user.e());
  if (m.user.in_evt_.in_use()) {
    std::printf("[CompositeAct] send %s\n",
                CompositeActEvtName(app::evt::CompositeActStopCfm));
  }
  m.user.SendCfm(new app::CompositeActStopCfm(failed.error(), failed.origin(), failed.reason()),
                  m.user.in_evt_);
}

// =============================================================================
// fault
// =============================================================================

template <>
void Machine::state_actions<Machine::state_fault>::enter(Machine::data_model&) {
  std::printf("[CompositeAct] enter fault\n");
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeActStopReq,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[CompositeAct] send %s (STATE)\n",
              CompositeActEvtName(app::evt::CompositeActStopCfm));
  m.user.SendCfm(new app::CompositeActStopCfm(fw::kErrorState, m.user.hsmn()),
                  m.user.e());
}
