/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_model.h"

#include "fw.h"
#include "fw_active.h"
#include "fw_assert.h"
#include "fw_error.h"
#include "fw_evt.h"
#include "fw_scxml_adapter.h"
#include "fw_evt_pool.h"
#include "fw_timer.h"

#include <cstdio>

namespace fw {

Model::Model(Hsmn hsmn, Active* container) : hsmn_(hsmn), container_(container) {
  FW_ASSERT(hsmn != kHsmnUndef);
  FW_ASSERT(container != nullptr);
  FW_ASSERT(container->hsmn() != kHsmnUndef);
}

char const* Model::name() const {
  FW_ASSERT(container() != nullptr);
  return container()->name();
}

void Model::RegisterTimer(Timer const* timer) {
  FW_ASSERT(timer != nullptr);
  if (registered_timer_count_ >= kMaxRegisteredTimers) {
    std::printf("fw::Model: RegisterTimer full hsmn %u\n", static_cast<unsigned>(hsmn_));
    FW_ASSERT(false);
    return;
  }
  registered_timers_[registered_timer_count_++] = timer;
}

void Model::UnregisterTimer(Timer const* timer) {
  FW_ASSERT(timer != nullptr);
  for (uint16_t i = 0; i < registered_timer_count_; ++i) {
    if (registered_timers_[i] != timer) {
      continue;
    }
    registered_timers_[i] = registered_timers_[registered_timer_count_ - 1U];
    registered_timers_[registered_timer_count_ - 1U] = nullptr;
    --registered_timer_count_;
    return;
  }
}

bool Model::AcceptTimerEvt(Evt* evt) const {
  FW_ASSERT(evt != nullptr);
  if (!IsTimerEvt(evt->type())) {
    return true;
  }
  FW_ASSERT(evt->to() == hsmn_);
  for (uint16_t i = 0; i < registered_timer_count_; ++i) {
    Timer const* const timer = registered_timers_[i];
    FW_ASSERT(timer != nullptr);
    if (timer->type() != evt->type()) {
      continue;
    }
    if (timer->IsCurrent(evt)) {
      return true;
    }
    std::printf("fw::Model: stale timer type 0x%x seq %u (current %u) hsmn %u\n",
                static_cast<unsigned>(evt->type()), static_cast<unsigned>(evt->seq()),
                static_cast<unsigned>(timer->seq()), static_cast<unsigned>(hsmn_));
    return false;
  }
  std::printf("fw::Model: timer type 0x%x not registered on hsmn %u\n",
              static_cast<unsigned>(evt->type()), static_cast<unsigned>(hsmn_));
  FW_ASSERT(false);
  return false;
}

Evt const& Model::e() const {
  FW_ASSERT(curr_evt_ != nullptr);
  return *curr_evt_;
}

void Model::Defer() {
  FW_ASSERT(curr_evt_ != nullptr);
  FW_ASSERT(!processing_internal_);
  Evt* const evt = curr_evt_;
  FW_ASSERT(!IsTimerEvt(evt->type()));
  FW_ASSERT(evt->IsDynamic());
  FW_ASSERT(evt_pool::RetainGet(evt) == 1);
  FW_ASSERT(defer_count_ < kDeferQueueDepth);
  evt_pool::RetainInc(evt);
  defer_stack_[defer_count_++] = evt;
}

void Model::Recall() {
  FW_ASSERT(container_ != nullptr);
  while (defer_count_ > 0) {
    Evt* const evt = defer_stack_[--defer_count_];
    FW_ASSERT(container_->EnqueueFront(evt));
  }
}

void Model::Raise(Evt* evt) {
  FW_ASSERT(evt != nullptr);
  evt_pool::SetDynamic(evt);
  evt->set_to(hsmn_);
  evt->set_from(hsmn_);
  evt->set_seq(GenSeq());
  FW_ASSERT(!IsTimerEvt(evt->type()));
  FW_ASSERT(IsEvtHsmnValid(evt->type()));
  FW_ASSERT(internal_count_ < kInternalQueueDepth);
  internal_ring_[internal_tail_] = evt;
  internal_tail_ = static_cast<uint16_t>((internal_tail_ + 1U) % kInternalQueueDepth);
  ++internal_count_;
}

void Model::DispatchInternals(IScxmlAdapter& adapter) {
  processing_internal_ = true;
  while (internal_count_ > 0) {
    Evt* const evt = internal_ring_[internal_head_];
    internal_head_ = static_cast<uint16_t>((internal_head_ + 1U) % kInternalQueueDepth);
    --internal_count_;

    adapter.DispatchMicroStep(evt);
    Fw::Gc(evt);
  }
  processing_internal_ = false;
}

void Model::Send(Evt* evt) {
  FW_ASSERT(evt != nullptr);
  evt_pool::SetDynamic(evt);
  if (evt->from() == kHsmnUndef) {
    evt->set_from(hsmn_);
  }
  Post(evt);
}

void Model::Send(Evt* evt, Hsmn to) {
  FW_ASSERT(evt != nullptr);
  evt->set_to(to);
  evt->set_seq(GenSeq());
  Send(evt);
}

void Model::Send(Evt* evt, Hsmn to, Sequence seq) {
  FW_ASSERT(evt != nullptr);
  evt->set_to(to);
  evt->set_seq(seq);
  Send(evt);
}

void Model::SendReq(Evt* evt, Hsmn to, bool reset) {
  FW_ASSERT(evt != nullptr);
  Sequence const seq = GenSeq();
  evt_seq_.Save(to, seq, reset);
  Send(evt, to, seq);
}

bool Model::CheckCfm(ErrorEvt const& cfm, bool& all_received) {
  all_received = evt_seq_.IsAllCleared();
  // If all_received is true, Match() below must return false and this function returns true.
  if (evt_seq_.Match(cfm.from(), cfm.seq())) {
    // Matched sequence in evt_seq_ is auto-cleared.
    all_received = evt_seq_.IsAllCleared();
    if (cfm.error() != kErrorSuccess) {
      return false;
    }
  }
  return true;
}

void Model::Post(Evt* evt) {
  Fw::Post(evt);
}

void Model::SendCfm(Evt* cfm, Evt const& req) {
  FW_ASSERT(cfm != nullptr);
  Send(cfm, req.from(), req.seq());
}

void Model::SendCfm(Evt* cfm, Evt& saved_req) {
  SendCfm(cfm, static_cast<Evt const&>(saved_req));
  saved_req.Clear();
}

}  // namespace fw
