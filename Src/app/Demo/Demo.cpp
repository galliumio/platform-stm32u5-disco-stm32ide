/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Demo constructor and scxmlcc actions. Mirrors demo_sm.uxf (m.user is DemoModel).
 ******************************************************************************/

#include "Demo.h"
#include "demo_sm_event_map.h"
#include "DemoInterface.h"
#include "DemoModel.h"
#include "fw_error.h"
#include "fw_macro.h"
#include "main.h"

#include <cstdio>

Demo::Demo(char const* name, fw::Hsmn hsmn, uint8_t fw_priority, fw::Hsmn peer_hsmn,
           bool kickoff_ping)
    : fw::Active(name, hsmn, fw_priority, fw::MakeSpan(stack_), fw::MakeSpan(queue_mem_)),
      model_(hsmn, this, peer_hsmn, kickoff_ping),
      machine_(model_),
      adapter_(model_, machine_, demo_evt::type_to_handler) {
  RegisterHsm(&adapter_, &model_);
}

using Machine = sc_demo;

namespace {

#undef ADD_EVT
#define ADD_EVT(e_) #e_,

static char const* const kDemoTimerEvtName[] = {
    "kDemoTimerEvtStart",
    DEMO_TIMER_EVT
};

static char const* const kDemoPrivateEvtName[] = {
    "kDemoPrivateEvtStart",
    DEMO_PRIVATE_EVT
};

static char const* const kDemoInterfaceEvtName[] = {
    "kDemoInterfaceEvtStart",
    DEMO_INTERFACE_EVT
};

#undef ADD_EVT

char const* DemoEvtName(uint16_t const t) {
  if (fw::IsTimerEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kDemoTimerEvtName)) {
      return kDemoTimerEvtName[i];
    }
  } else if (fw::IsPrivateEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kDemoPrivateEvtName)) {
      return kDemoPrivateEvtName[i];
    }
  } else if (fw::IsInterfaceEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kDemoInterfaceEvtName)) {
      return kDemoInterfaceEvtName[i];
    }
  }
  return "?";
}

void SetPingLed(DemoModel const& model) {
  // Board LEDs are active-low (RESET means lit).
  if (model.hsmn() == app::kDemo1) {
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
  } else {
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
  }
  std::printf("[%s] ping LED on\n", model.name());
}

void ClearPingLed(DemoModel const& model) {
  if (model.hsmn() == app::kDemo1) {
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
  } else {
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
  }
  std::printf("[%s] ping LED off\n", model.name());
}

void LogEvt(DemoModel const& model) {
  fw::Evt const& e = model.e();
  std::printf("[%s] %s\n", model.name(), DemoEvtName(e.type()));
}

void LogErrorEvt(DemoModel const& model) {
  fw::Evt const& e = model.e();
  fw::ErrorEvt const& err = ERROR_EVT_CAST(e);
  std::printf("[%s] %s from %u seq=%u error=%u origin=%u reason=%u\n", model.name(),
              DemoEvtName(e.type()), static_cast<unsigned>(e.from()),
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
  std::printf("[%s] enter root\n", m.user.name());
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoStartReq,
                                 Machine::state_root>::run(Machine::data_model& m) {
  DemoModel& user = m.user;
  LogEvt(user);
  std::printf("[%s] send %s (STATE)\n", user.name(), DemoEvtName(app::evt::DemoStartCfm));
  user.SendCfm(new app::DemoStartCfm(fw::kErrorState, user.hsmn()), user.e());
}

// =============================================================================
// stopped
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopped>::enter(Machine::data_model& m) {
  std::printf("[%s] enter stopped\n", m.user.name());
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoStopReq,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  DemoModel& user = m.user;
  LogEvt(user);
  std::printf("[%s] send %s (SUCCESS)\n", user.name(), DemoEvtName(app::evt::DemoStopCfm));
  user.SendCfm(new app::DemoStopCfm(fw::kErrorSuccess), user.e());
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoStartReq, Machine::state_stopped,
                                 Machine::state_started>::run(Machine::data_model& m) {
  DemoModel& user = m.user;
  LogEvt(user);
  std::printf("[%s] send %s (SUCCESS)\n", user.name(), DemoEvtName(app::evt::DemoStartCfm));
  user.SendCfm(new app::DemoStartCfm(fw::kErrorSuccess), user.e());
}

// =============================================================================
// started
// =============================================================================

template <>
void Machine::transition_actions<&Machine::state::initial, Machine::state_started,
                                 Machine::state_started_init>::run(Machine::data_model&) {
}

template <>
void Machine::state_actions<Machine::state_started>::enter(Machine::data_model& m) {
  std::printf("[%s] enter started\n", m.user.name());
}

template <>
void Machine::state_actions<Machine::state_started>::exit(Machine::data_model& m) {
  ClearPingLed(m.user);
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoStopReq, Machine::state_started,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  DemoModel& user = m.user;
  LogEvt(user);
  std::printf("[%s] send %s (SUCCESS)\n", user.name(), DemoEvtName(app::evt::DemoStopCfm));
  user.SendCfm(new app::DemoStopCfm(fw::kErrorSuccess), user.e());
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_started,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
}

// =============================================================================
// started_init
// =============================================================================

template <>
void Machine::state_actions<Machine::state_started_init>::enter(Machine::data_model& m) {
  DemoModel& user = m.user;
  std::printf("[%s] enter started_init\n", user.name());
  if (user.kickoff_ping_) {
    user.Raise(new fw::Evt(Demo::evt::Kickoff));
  } else {
    user.Raise(new fw::Evt(Demo::evt::Wait));
  }
}

template <>
void Machine::transition_actions<&Machine::state::event_Kickoff, Machine::state_started_init,
                                 Machine::state_waiting_cfm>::run(Machine::data_model& m) {
  LogEvt(m.user);
  SetPingLed(m.user);
}

template <>
void Machine::transition_actions<&Machine::state::event_Wait, Machine::state_started_init,
                                 Machine::state_waiting_req>::run(Machine::data_model& m) {
  LogEvt(m.user);
}

// =============================================================================
// waiting_req
// =============================================================================

template <>
void Machine::state_actions<Machine::state_waiting_req>::enter(Machine::data_model& m) {
  std::printf("[%s] enter waiting_req\n", m.user.name());
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoPingReq, Machine::state_waiting_req,
                                 Machine::state_pausing>::run(Machine::data_model& m) {
  DemoModel& user = m.user;
  LogEvt(user);
  fw::Evt const& req = user.e();
  std::printf("[%s] DemoPingReq from hsmn %u seq %u\n", user.name(),
              static_cast<unsigned>(req.from()), static_cast<unsigned>(req.seq()));
  std::printf("[%s] SendCfm DemoPingCfm to hsmn %u seq %u\n", user.name(),
              static_cast<unsigned>(req.from()), static_cast<unsigned>(req.seq()));
  user.SendCfm(new app::DemoPingCfm(fw::kErrorSuccess), req);
}

// =============================================================================
// pausing
// =============================================================================

template <>
void Machine::state_actions<Machine::state_pausing>::enter(Machine::data_model& m) {
  DemoModel& user = m.user;
  std::printf("[%s] enter pausing\n", user.name());
  user.ping_pause_timer_.Start(DemoModel::kPingPauseMs);
  SetPingLed(user);
}

template <>
void Machine::state_actions<Machine::state_pausing>::exit(Machine::data_model& m) {
  m.user.ping_pause_timer_.Stop();
}

// =============================================================================
// waiting_cfm
// =============================================================================

template <>
void Machine::state_actions<Machine::state_waiting_cfm>::enter(Machine::data_model& m) {
  DemoModel& user = m.user;
  std::printf("[%s] enter waiting_cfm\n", user.name());
  std::printf("[%s] SendReq DemoPingReq to hsmn %u\n", user.name(),
              static_cast<unsigned>(user.peer_hsmn_));
  user.SendReq(new app::DemoPingReq(), user.peer_hsmn_, true);
}

template <>
void Machine::state_actions<Machine::state_waiting_cfm>::exit(Machine::data_model& m) {
  ClearPingLed(m.user);
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoPingCfm,
                                 Machine::state_waiting_cfm>::run(Machine::data_model& m) {
  DemoModel& user = m.user;
  fw::ErrorEvt const& cfm = ERROR_EVT_CAST(user.e());
  bool all_received = false;
  // CheckCfm may return true while ignoring a seq mismatch; Done only when evt_seq_ clears.
  if (!user.CheckCfm(cfm, all_received)) {
    LogErrorEvt(user);
    user.Raise(new Demo::Failed(cfm.error(), cfm.origin(), cfm.reason()));
  } else if (all_received) {
    LogEvt(user);
    user.Raise(new fw::Evt(Demo::evt::Done));
  }
}

template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_waiting_cfm,
                                 Machine::state_waiting_req>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[%s] DemoPingCfm matched\n", m.user.name());
}

// =============================================================================
// fault
// =============================================================================

template <>
void Machine::state_actions<Machine::state_fault>::enter(Machine::data_model& m) {
  std::printf("[%s] enter fault\n", m.user.name());
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoStopReq,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  DemoModel& user = m.user;
  LogEvt(user);
  std::printf("[%s] send %s (STATE)\n", user.name(), DemoEvtName(app::evt::DemoStopCfm));
  user.SendCfm(new app::DemoStopCfm(fw::kErrorState, user.hsmn()), user.e());
}