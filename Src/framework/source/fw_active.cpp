/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_active.h"

#include "fw.h"
#include "fw_assert.h"
#include "fw_def.h"
#include "fw_evt.h"
#include "fw_model.h"
#include "fw_os_port.h"
#include "fw_scxml_adapter.h"

#include <cstdio>

namespace fw {

Active::Active(char const* name, Hsmn hsmn, uint8_t fw_priority, Span<uint8_t> stack,
               Span<os::QueueRingWord> queue_mem)
    : name_(name),
      hsmn_(hsmn),
      fw_priority_(fw_priority),
      stack_(stack),
      queue_mem_(queue_mem) {}

os::ActiveHandle Active::ActiveHandle() {
  return &active_control_;
}

os::QueueHandle Active::QueueHandle() {
  return &queue_control_;
}

bool Active::Enqueue(Evt* evt) {
  FW_ASSERT(active_started_ && evt != nullptr);
  return os::QueueSend(QueueHandle(), evt, 0);
}

bool Active::EnqueueFront(Evt* evt) {
  FW_ASSERT(active_started_ && evt != nullptr);
  return os::QueueSendFront(QueueHandle(), evt, 0);
}

bool Active::Start() {
  FW_ASSERT(!active_started_);

  os::QueueHandle queue = QueueHandle();
  os::QueueParams qp{name_, queue_mem_};
  if (!os::QueueCreate(queue, qp)) {
    std::printf("fw::Active(%s): QueueCreate failed\n", name_);
    return false;
  }

  os::ActiveHandle active = ActiveHandle();
  os::ActiveParams ap{};
  ap.name_ = name_;
  ap.stack_ = stack_;
  ap.fw_priority_ = fw_priority_;
  ap.entry_ = &Active::Entry;
  ap.active_ = this;

  if (!os::ActiveStart(active, ap, queue)) {
    std::printf("fw::Active(%s): ActiveStart failed\n", name_);
    return false;
  }

  active_started_ = true;
  Fw::Add(hsmn_, this);

  return true;
}

void Active::Entry(Active* self) {
  FW_ASSERT(self != nullptr);
  self->Run();
}

void Active::Run() {
  FW_ASSERT(active_started_);
  os::ActiveHandle active = ActiveHandle();
  os::QueueHandle bound_queue = os::ActiveQueue(active);
  FW_ASSERT(bound_queue != nullptr && bound_queue == QueueHandle());

  OnStart();

  for (uint8_t i = 0; i < hsm_slot_count_; ++i) {
    HsmSlot& slot = hsm_slots_[i];
    FW_ASSERT(slot.adapter() != nullptr && slot.model() != nullptr);
    slot.adapter()->Init();
    slot.model()->DispatchInternals(*slot.adapter());
  }

  for (;;) {
    Evt* evt = nullptr;
    FW_ASSERT(os::QueueReceive(bound_queue, &evt, os::kWaitForever));
    FW_ASSERT(evt != nullptr);
    Dispatch(evt);
    Fw::Gc(evt);
  }
}

void Active::Dispatch(Evt* evt) {
  FW_ASSERT(evt != nullptr);
  FW_ASSERT(fw::IsEvtHsmnValid(evt->type()));
  HsmSlot* slot = nullptr;
  for (uint8_t i = 0; i < hsm_slot_count_; ++i) {
    if (hsm_slots_[i].hsmn() == evt->to()) {
      slot = &hsm_slots_[i];
      break;
    }
  }
  if (slot == nullptr) {
    return;
  }
  FW_ASSERT(slot->adapter() != nullptr && slot->model() != nullptr);
  if (!slot->model()->AcceptTimerEvt(evt)) {
    return;
  }
  slot->adapter()->DispatchMicroStep(evt);
  slot->model()->DispatchInternals(*slot->adapter());
}

void Active::RegisterHsm(IScxmlAdapter* adapter, Model* model) {
  FW_ASSERT(adapter != nullptr && model != nullptr);
  FW_ASSERT(model->container() == this);
  Hsmn const hsmn = model->hsmn();
  FW_ASSERT(hsmn != kHsmnUndef);
  FW_ASSERT(hsm_slot_count_ < kMaxHsmPerActive);
  for (uint8_t i = 0; i < hsm_slot_count_; ++i) {
    FW_ASSERT(hsm_slots_[i].hsmn() != hsmn);
  }
  hsm_slots_[hsm_slot_count_] = HsmSlot(hsmn, adapter, model);
  ++hsm_slot_count_;
}

void Active::OnStart() {
  std::printf("** fw::Active (%s): thread running **\n", name_);
}

}  // namespace fw