/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * SysMgr constructor and scxmlcc actions. Mirrors sys_mgr.uxf (m.user is SysMgrModel).
 ******************************************************************************/

#include "SysMgr.h"
#include "sys_mgr_event_map.h"
#include "SysMgrInterface.h"
#include "SysMgrModel.h"
#include "CompositeActInterface.h"
#include "SimpleActInterface.h"
#include "DemoInterface.h"
#include "app_config.h"
#include "fw_error.h"
#include "fw_macro.h"
#include "fw_util.h"
#include "periph.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>

SysMgr::SysMgr()
    : fw::Active("SysMgr", app::kSysMgr, app::kPrioSysMgr, fw::MakeSpan(stack_),
                 fw::MakeSpan(queue_mem_)),
      model_(hsmn(), this),
      machine_(model_),
      adapter_(model_, machine_, sys_mgr_evt::type_to_handler) {
  RegisterHsm(&adapter_, &model_);
}

using Machine = sc_sys_mgr;

namespace {

#undef ADD_EVT
#define ADD_EVT(e_) #e_,

static char const* const kSysMgrTimerEvtName[] = {
    "kSysMgrTimerEvtStart",
    SYSMGR_TIMER_EVT
};

static char const* const kSysMgrPrivateEvtName[] = {
    "kSysMgrPrivateEvtStart",
    SYSMGR_PRIVATE_EVT
};

static char const* const kSysMgrInterfaceEvtName[] = {
    "kSysMgrInterfaceEvtStart",
    SYSMGR_INTERFACE_EVT
};

// Temporary: CompositeAct/SimpleAct event names for printf until the log API is done.
static char const* const kCompositeActInterfaceEvtName[] = {
    "kCompositeActInterfaceEvtStart",
    COMPOSITE_ACT_INTERFACE_EVT
};

static char const* const kSimpleActInterfaceEvtName[] = {
    "kSimpleActInterfaceEvtStart",
    SIMPLE_ACT_INTERFACE_EVT
};

static char const* const kDemoInterfaceEvtName[] = {
    "kDemoInterfaceEvtStart",
    DEMO_INTERFACE_EVT
};

#undef ADD_EVT

char const* SysMgrEvtName(uint16_t const t) {
  if (fw::IsTimerEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kSysMgrTimerEvtName)) {
      return kSysMgrTimerEvtName[i];
    }
  } else if (fw::IsPrivateEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    if (i < ARRAY_COUNT(kSysMgrPrivateEvtName)) {
      return kSysMgrPrivateEvtName[i];
    }
  } else if (fw::IsInterfaceEvt(t)) {
    uint8_t const i = fw::EvtIdx(t);
    fw::Hsmn const hsmn = fw::EvtHsmn(t);
    if (hsmn == app::kSysMgr && i < ARRAY_COUNT(kSysMgrInterfaceEvtName)) {
      return kSysMgrInterfaceEvtName[i];
    }
    if (hsmn == app::kCompositeAct && i < ARRAY_COUNT(kCompositeActInterfaceEvtName)) {
      return kCompositeActInterfaceEvtName[i];
    }
    if (hsmn == app::kSimpleAct && i < ARRAY_COUNT(kSimpleActInterfaceEvtName)) {
      return kSimpleActInterfaceEvtName[i];
    }
    if ((hsmn == app::kDemo1 || hsmn == app::kDemo2) && i < ARRAY_COUNT(kDemoInterfaceEvtName)) {
      return kDemoInterfaceEvtName[i];
    }
  }
  return "?";
}

void LogEvt(SysMgrModel const& model) {
  fw::Evt const& e = model.e();
  std::printf("[SysMgr] %s\n", SysMgrEvtName(e.type()));
}

void LogErrorEvt(SysMgrModel const& model) {
  fw::Evt const& e = model.e();
  fw::ErrorEvt const& err = ERROR_EVT_CAST(e);
  std::printf("[SysMgr] %s from %u seq=%u error=%u origin=%u reason=%u\n",
              SysMgrEvtName(e.type()), static_cast<unsigned>(e.from()),
              static_cast<unsigned>(e.seq()), static_cast<unsigned>(err.error()),
              static_cast<unsigned>(err.origin()), static_cast<unsigned>(err.reason()));
}

bool IsInEvtRestartReq(SysMgrModel const& model) {
  return model.in_evt_.type() == app::evt::SysMgrRestartReq;
}

void SendStartOrRestartCfm(SysMgrModel& model, fw::Error error,
                           fw::Hsmn origin = fw::kHsmnUndef, fw::Reason reason = 0) {
  if (IsInEvtRestartReq(model)) {
    std::printf("[SysMgr] send %s\n", SysMgrEvtName(app::evt::SysMgrRestartCfm));
    model.SendCfm(new app::SysMgrRestartCfm(error, origin, reason), model.in_evt_);
  } else {
    if (model.in_evt_.in_use()) {
      std::printf("[SysMgr] send %s\n", SysMgrEvtName(app::evt::SysMgrStartCfm));
    }
    model.SendCfm(new app::SysMgrStartCfm(error, origin, reason), model.in_evt_);
  }
}

void HandleCfm(SysMgrModel& model, uint16_t completion_evt) {
  LogErrorEvt(model);
  fw::ErrorEvt const& cfm = ERROR_EVT_CAST(model.e());
  bool all_received = false;
  if (!model.CheckCfm(cfm, all_received)) {
    model.Raise(new SysMgr::Failed(cfm.error(), cfm.origin(), cfm.reason()));
  } else if (all_received) {
    model.Raise(new fw::Evt(completion_evt));
  }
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
void Machine::state_actions<Machine::state_root>::enter(Machine::data_model&) {
  std::printf("[SysMgr] enter root\n");
  app::Periph::SetupNormal();
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrStartReq,
                                 Machine::state_root>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SysMgr] send %s (STATE)\n", SysMgrEvtName(app::evt::SysMgrStartCfm));
  m.user.SendCfm(new app::SysMgrStartCfm(fw::kErrorState, m.user.hsmn()), m.user.e());
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrRestartReq,
                                 Machine::state_root>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SysMgr] send %s (STATE)\n", SysMgrEvtName(app::evt::SysMgrRestartCfm));
  m.user.SendCfm(new app::SysMgrRestartCfm(fw::kErrorState, m.user.hsmn()), m.user.e());
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrStopReq, Machine::state_root,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  SendStartOrRestartCfm(m.user, fw::kErrorAborted);
  m.user.in_evt_ = m.user.e();
}

// =============================================================================
// stopped
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopped>::enter(Machine::data_model&) {
  std::printf("[SysMgr] enter stopped\n");
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrStopReq,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SysMgr] send %s (SUCCESS)\n", SysMgrEvtName(app::evt::SysMgrStopCfm));
  m.user.SendCfm(new app::SysMgrStopCfm(fw::kErrorSuccess), m.user.e());
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrStartReq, Machine::state_stopped,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.in_evt_ = m.user.e();
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrRestartReq, Machine::state_stopped,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.in_evt_ = m.user.e();
}

// =============================================================================
// starting
// =============================================================================

template <>
void Machine::transition_actions<&Machine::state::initial, Machine::state_starting,
                                 Machine::state_prestarting>::run(Machine::data_model&) {
}

template <>
void Machine::state_actions<Machine::state_starting>::enter(Machine::data_model& m) {
  static_assert(app::SysMgrStartReq::kTimeoutMs >
                (app::kSysMgrIdleCntInitMs +
                 fw::Max(APP_ENABLE_COMPOSITE_ACT ? app::CompositeActStartReq::kTimeoutMs : 0U,
                         APP_ENABLE_SIMPLE_ACT ? app::SimpleActStartReq::kTimeoutMs : 0U,
                         APP_ENABLE_DEMO_PING ? app::DemoStartReq::kTimeoutMs : 0U)));
  std::printf("[SysMgr] enter starting\n");
  m.user.state_timer_.Start(app::SysMgrStartReq::kTimeoutMs);
}

template <>
void Machine::state_actions<Machine::state_starting>::exit(Machine::data_model& m) {
  m.user.state_timer_.Stop();
}

template <>
void Machine::transition_actions<&Machine::state::event_StateTimer,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.Raise(new SysMgr::Failed(fw::kErrorTimeout, m.user.hsmn()));
}

template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_starting,
                                 Machine::state_started>::run(Machine::data_model& m) {
  LogEvt(m.user);
  SendStartOrRestartCfm(m.user, fw::kErrorSuccess);
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_starting,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogErrorEvt(m.user);
  fw::ErrorEvt const& failed = ERROR_EVT_CAST(m.user.e());
  SendStartOrRestartCfm(m.user, failed.error(), failed.origin(), failed.reason());
}

// =============================================================================
// prestarting
// =============================================================================

template <>
void Machine::state_actions<Machine::state_prestarting>::enter(Machine::data_model& m) {
  std::printf("[SysMgr] enter prestarting\n");
  GetIdleCnt();
  m.user.idle_cnt_timer_.Start(app::kSysMgrIdleCntInitMs);
}

template <>
void Machine::state_actions<Machine::state_prestarting>::exit(Machine::data_model& m) {
  m.user.idle_cnt_timer_.Stop();
}

template <>
void Machine::transition_actions<&Machine::state::event_IdleCntTimer,
                                 Machine::state_prestarting>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.max_idle_cnt_ = GetIdleCnt() * SysMgrModel::kIdleCntScale;
  std::printf("[SysMgr] max_idle_cnt=%u\n", static_cast<unsigned>(m.user.max_idle_cnt_));
  m.user.Raise(new fw::Evt(SysMgr::evt::Next));
}

// =============================================================================
// starting1
// =============================================================================

template <>
void Machine::state_actions<Machine::state_starting1>::enter(Machine::data_model& m) {
  std::printf("[SysMgr] enter starting1\n");
  bool first = true;
#if APP_ENABLE_COMPOSITE_ACT
  m.user.SendReq(new app::CompositeActStartReq(), app::kCompositeAct, first);
  first = false;
#endif
#if APP_ENABLE_SIMPLE_ACT
  m.user.SendReq(new app::SimpleActStartReq(), app::kSimpleAct, first);
  first = false;
#endif
#if APP_ENABLE_DEMO_PING
  m.user.SendReq(new app::DemoStartReq(), app::kDemo1, first);
  first = false;
  m.user.SendReq(new app::DemoStartReq(), app::kDemo2, first);
#endif
  if (first) {
    m.user.Raise(new fw::Evt(SysMgr::evt::Next));
  }
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeActStartCfm,
                                 Machine::state_starting1>::run(Machine::data_model& m) {
  HandleCfm(m.user, SysMgr::evt::Next);
}

template <>
void Machine::transition_actions<&Machine::state::event_SimpleActStartCfm,
                                 Machine::state_starting1>::run(Machine::data_model& m) {
  HandleCfm(m.user, SysMgr::evt::Next);
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoStartCfm,
                                 Machine::state_starting1>::run(Machine::data_model& m) {
  HandleCfm(m.user, SysMgr::evt::Next);
}

// =============================================================================
// starting2
// =============================================================================

template <>
void Machine::state_actions<Machine::state_starting2>::enter(Machine::data_model& m) {
  std::printf("[SysMgr] enter starting2\n");
  m.user.Raise(new fw::Evt(SysMgr::evt::Next));
}

// =============================================================================
// starting3
// =============================================================================

template <>
void Machine::state_actions<Machine::state_starting3>::enter(Machine::data_model& m) {
  std::printf("[SysMgr] enter starting3\n");
  m.user.Raise(new fw::Evt(SysMgr::evt::Done));
}

// =============================================================================
// started
// =============================================================================

template <>
void Machine::state_actions<Machine::state_started>::enter(Machine::data_model&) {
  std::printf("[SysMgr] enter started\n");
}

template <>
void Machine::state_actions<Machine::state_started>::exit(Machine::data_model& m) {
  m.user.idle_cnt_timer_.Stop();
}

template <>
void Machine::transition_actions<&Machine::state::event_IdleCntTimer,
                                 Machine::state_started>::run(Machine::data_model& m) {
  SysMgrModel& user = m.user;
  uint32_t idle_cnt = GetIdleCnt();
  if (idle_cnt > user.max_idle_cnt_) {
    idle_cnt = user.max_idle_cnt_;
  }
  if (user.max_idle_cnt_ == 0U) {
    user.cpu_util_percent_ = 0U;
  } else {
    user.cpu_util_percent_ = 100U - (idle_cnt * 100U / user.max_idle_cnt_);
  }
  std::printf("[SysMgr] Utilization = %u\n", static_cast<unsigned>(user.cpu_util_percent_));
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrCpuUtilReq,
                                 Machine::state_started>::run(Machine::data_model& m) {
  LogEvt(m.user);
  app::SysMgrCpuUtilReq const& req = static_cast<app::SysMgrCpuUtilReq const&>(m.user.e());
  if (req.enable()) {
    GetIdleCnt();
    m.user.idle_cnt_timer_.Restart(SysMgrModel::kIdleCntPollMs, fw::Timer::Type::Periodic);
  } else {
    m.user.idle_cnt_timer_.Stop();
  }
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrRestartReq, Machine::state_started,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  SendStartOrRestartCfm(m.user, fw::kErrorAborted);
  m.user.in_evt_ = m.user.e();
}

// =============================================================================
// stopping
// =============================================================================

template <>
void Machine::transition_actions<&Machine::state::initial, Machine::state_stopping,
                                 Machine::state_stopping3>::run(Machine::data_model&) {
}

template <>
void Machine::state_actions<Machine::state_stopping>::enter(Machine::data_model& m) {
  static_assert(app::SysMgrStopReq::kTimeoutMs >
                fw::Max(APP_ENABLE_COMPOSITE_ACT ? app::CompositeActStopReq::kTimeoutMs : 0U,
                        APP_ENABLE_SIMPLE_ACT ? app::SimpleActStopReq::kTimeoutMs : 0U,
                        APP_ENABLE_DEMO_PING ? app::DemoStopReq::kTimeoutMs : 0U));
  std::printf("[SysMgr] enter stopping\n");
  m.user.state_timer_.Start(app::SysMgrStopReq::kTimeoutMs);
}

template <>
void Machine::state_actions<Machine::state_stopping>::exit(Machine::data_model& m) {
  m.user.state_timer_.Stop();
  std::printf("[SysMgr] recall\n");
  m.user.Recall();
}

template <>
void Machine::transition_actions<&Machine::state::event_StateTimer,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  m.user.Raise(new SysMgr::Failed(fw::kErrorTimeout, m.user.hsmn()));
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrStopReq,
                                 Machine::state_stopping>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SysMgr] defer\n");
  m.user.Defer();
}

template <>
bool Machine::transition_actions<&Machine::state::event_Done, Machine::state_stopping,
                                 Machine::state_stopped>::condition(Machine::data_model& m) {
  return !IsInEvtRestartReq(m.user);
}

template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_stopping,
                                 Machine::state_stopped>::run(Machine::data_model& m) {
  LogEvt(m.user);
  if (m.user.in_evt_.in_use()) {
    std::printf("[SysMgr] send %s (SUCCESS)\n", SysMgrEvtName(app::evt::SysMgrStopCfm));
  }
  m.user.SendCfm(new app::SysMgrStopCfm(fw::kErrorSuccess), m.user.in_evt_);
}

template <>
bool Machine::transition_actions<&Machine::state::event_Done, Machine::state_stopping,
                                 Machine::state_starting>::condition(Machine::data_model& m) {
  return IsInEvtRestartReq(m.user);
}

template <>
void Machine::transition_actions<&Machine::state::event_Done, Machine::state_stopping,
                                 Machine::state_starting>::run(Machine::data_model& m) {
  LogEvt(m.user);
}

template <>
void Machine::transition_actions<&Machine::state::event_Failed, Machine::state_stopping,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  SysMgrModel& user = m.user;
  LogErrorEvt(user);
  fw::ErrorEvt const& failed = ERROR_EVT_CAST(user.e());
  if (IsInEvtRestartReq(user)) {
    std::printf("[SysMgr] send %s\n", SysMgrEvtName(app::evt::SysMgrRestartCfm));
    user.SendCfm(new app::SysMgrRestartCfm(failed.error(), failed.origin(), failed.reason()),
                 user.in_evt_);
  } else {
    if (user.in_evt_.in_use()) {
      std::printf("[SysMgr] send %s\n", SysMgrEvtName(app::evt::SysMgrStopCfm));
    }
    user.SendCfm(new app::SysMgrStopCfm(failed.error(), failed.origin(), failed.reason()),
                 user.in_evt_);
  }
}

// =============================================================================
// stopping3
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopping3>::enter(Machine::data_model& m) {
  std::printf("[SysMgr] enter stopping3\n");
  m.user.Raise(new fw::Evt(SysMgr::evt::Next));
}

// =============================================================================
// stopping2
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopping2>::enter(Machine::data_model& m) {
  std::printf("[SysMgr] enter stopping2\n");
  m.user.Raise(new fw::Evt(SysMgr::evt::Next));
}

// =============================================================================
// stopping1
// =============================================================================

template <>
void Machine::state_actions<Machine::state_stopping1>::enter(Machine::data_model& m) {
  std::printf("[SysMgr] enter stopping1\n");
  bool first = true;
#if APP_ENABLE_COMPOSITE_ACT
  m.user.SendReq(new app::CompositeActStopReq(), app::kCompositeAct, first);
  first = false;
#endif
#if APP_ENABLE_SIMPLE_ACT
  m.user.SendReq(new app::SimpleActStopReq(), app::kSimpleAct, first);
  first = false;
#endif
#if APP_ENABLE_DEMO_PING
  m.user.SendReq(new app::DemoStopReq(), app::kDemo1, first);
  first = false;
  m.user.SendReq(new app::DemoStopReq(), app::kDemo2, first);
#endif
  if (first) {
    m.user.Raise(new fw::Evt(SysMgr::evt::Done));
  }
}

template <>
void Machine::transition_actions<&Machine::state::event_CompositeActStopCfm,
                                 Machine::state_stopping1>::run(Machine::data_model& m) {
  HandleCfm(m.user, SysMgr::evt::Done);
}

template <>
void Machine::transition_actions<&Machine::state::event_SimpleActStopCfm,
                                 Machine::state_stopping1>::run(Machine::data_model& m) {
  HandleCfm(m.user, SysMgr::evt::Done);
}

template <>
void Machine::transition_actions<&Machine::state::event_DemoStopCfm,
                                 Machine::state_stopping1>::run(Machine::data_model& m) {
  HandleCfm(m.user, SysMgr::evt::Done);
}

// =============================================================================
// fault
// =============================================================================

template <>
void Machine::state_actions<Machine::state_fault>::enter(Machine::data_model&) {
  std::printf("[SysMgr] enter fault\n");
}

template <>
void Machine::transition_actions<&Machine::state::event_SysMgrStopReq,
                                 Machine::state_fault>::run(Machine::data_model& m) {
  LogEvt(m.user);
  std::printf("[SysMgr] send %s (STATE)\n", SysMgrEvtName(app::evt::SysMgrStopCfm));
  m.user.SendCfm(new app::SysMgrStopCfm(fw::kErrorState, m.user.hsmn()), m.user.e());
}
