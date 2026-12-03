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
      queue_mem_(queue_mem),
      hsmn_reg_map_(hsmn_reg_stor_, kMaxHsmPerActive, HsmnReg(kHsmnUndef, nullptr)) {}

os::ActiveControl& Active::active_control() {
  return active_control_;
}

os::QueueControl& Active::queue_control() {
  return queue_control_;
}

bool Active::Enqueue(Evt* evt) {
  FW_ASSERT(active_started_ && evt != nullptr);
  return os::QueueSend(&queue_control(), evt, 0);
}

bool Active::EnqueueFront(Evt* evt) {
  FW_ASSERT(active_started_ && evt != nullptr);
  return os::QueueSendFront(&queue_control(), evt, 0);
}

bool Active::Start() {
  FW_ASSERT(!active_started_);

  os::QueueParams qp{name_, queue_mem_};
  if (!os::QueueCreate(&queue_control(), qp)) {
    std::printf("fw::Active(%s): QueueCreate failed\n", name_);
    return false;
  }

  os::ActiveParams ap{};
  ap.name_ = name_;
  ap.stack_ = stack_;
  ap.fw_priority_ = fw_priority_;
  ap.entry_ = &Active::Entry;
  ap.active_ = this;

  if (!os::ActiveStart(&active_control(), ap, &queue_control())) {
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
  os::QueueHandle const bound_queue = os::ActiveQueue(&active_control());
  FW_ASSERT(bound_queue != nullptr && bound_queue == &queue_control());

  OnStart();

  // Child regions are not on this active until the main chart runs.
  FW_ASSERT(m_main_reg_.adapter() != nullptr);
  FW_ASSERT(!m_main_reg_.initialized());
  m_main_reg_.InitHsm();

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
  HsmnReg* const entry = hsmn_reg_map_.GetByKey(evt->to());
  if (entry == nullptr) {
    return;
  }
  FW_ASSERT(entry->value() != nullptr);
  entry->value()->Dispatch(evt);
}

void Active::RegisterHsm(IScxmlAdapter* adapter, Model* model) {
  FW_ASSERT(adapter != nullptr && model != nullptr);
  FW_ASSERT(model->container() == this);
  FW_ASSERT(!active_started_);
  Hsmn const hsmn = model->hsmn();
  FW_ASSERT(hsmn != kHsmnUndef);
  FW_ASSERT(hsmn == hsmn_);
  m_main_reg_.Attach(adapter, model);
  SaveRegion(hsmn, &m_main_reg_);
}

void Active::Add(Region* reg) {
  FW_ASSERT(reg != nullptr);
  FW_ASSERT(active_started_);
  FW_ASSERT(reg != &m_main_reg_);
  Model* const model = reg->model();
  IScxmlAdapter* const adapter = reg->adapter();
  FW_ASSERT(model != nullptr && adapter != nullptr);
  FW_ASSERT(model->container() == this);
  Hsmn const hsmn = model->hsmn();
  FW_ASSERT(hsmn != kHsmnUndef);
  SaveRegion(hsmn, reg);
  Fw::Add(hsmn, this);
  reg->InitHsm();
}

void Active::SaveRegion(Hsmn hsmn, Region* reg) {
  FW_ASSERT(reg != nullptr);
  FW_ASSERT(hsmn_reg_map_.GetByKey(hsmn) == nullptr);
  hsmn_reg_map_.Save(HsmnReg(hsmn, reg));
}

void Active::OnStart() {
  std::printf("** fw::Active (%s): thread running **\n", name_);
}

}  // namespace fw