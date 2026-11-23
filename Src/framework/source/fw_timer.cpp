/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_timer.h"

#include "fw.h"
#include "fw_assert.h"
#include "fw_evt.h"
#include "fw_evt_pool.h"
#include "fw_model.h"
#include "fw_os_timer.h"

#include <cstddef>

namespace fw {

Timer::Timer(Hsmn hsmn, uint16_t type) : hsmn_(hsmn), type_(type) {
  FW_ASSERT(hsmn_ != kHsmnUndef);
  FW_ASSERT(IsTimerEvt(type_));
}

Timer::Timer(uint16_t type, Model* model) : type_(type), model_(model) {
  FW_ASSERT(model != nullptr);
  FW_ASSERT(model->hsmn() != kHsmnUndef);
  hsmn_ = model->hsmn();
  FW_ASSERT(IsTimerEvt(type_));
  model_->RegisterTimer(this);
}

os::TimerHandle Timer::TimerHandle() {
  return &timer_control_;
}

Timer::~Timer() {
  if (created_) {
    os::TimerDelete(TimerHandle());
    created_ = false;
  }
  if (model_ != nullptr) {
    model_->UnregisterTimer(this);
    model_ = nullptr;
  }
}

uint32_t Timer::MsToTicks(uint32_t timeout_ms) const {
  if (timeout_ms == 0) {
    return 1U;
  }
  return (timeout_ms * os::kOsTicksPerSec + 999U) / 1000U;
}

void os::OnTimerExpiration(uintptr_t timer_self) {
  auto* const timer = reinterpret_cast<Timer*>(timer_self);
  FW_ASSERT(timer != nullptr);
  timer->OnExpire();
}

void Timer::OnExpire() {
  Evt* const evt = new Evt(type_, hsmn_, kHsmnUndef, seq_);
  evt_pool::SetDynamic(evt);
  Fw::Post(evt);
}

void Timer::Start(uint32_t timeout_ms, Type type) {
  FW_ASSERT(type == Type::Once || type == Type::Periodic);
  if (!created_) {
    if (!os::TimerCreate(TimerHandle(), reinterpret_cast<uintptr_t>(this))) {
      return;
    }
    created_ = true;
  }

  ++seq_;
  uint32_t const ticks = MsToTicks(timeout_ms);
  uint32_t const reschedule =
      (type == Type::Periodic) ? ticks : 0U;
  (void)os::TimerArm(TimerHandle(), ticks, reschedule);
}

void Timer::Restart(uint32_t timeout_ms, Type type) {
  Stop();
  Start(timeout_ms, type);
}

void Timer::Stop() {
  ++seq_;
  if (!created_) {
    return;
  }
  os::TimerDisarm(TimerHandle());
}

bool Timer::IsCurrent(Evt const* evt) const {
  if (evt == nullptr || evt->type() != type_) {
    return false;
  }
  if (!IsTimerEvt(evt->type())) {
    return false;
  }
  if (evt->to() != hsmn_) {
    return false;
  }
  return evt->seq() == seq_;
}

}  // namespace fw