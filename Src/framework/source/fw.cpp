/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw.h"

#include "fw_active.h"
#include "fw_assert.h"
#include "fw_evt.h"
#include "fw_os_port.h"
#include "fw_evt_pool.h"

#include <cstdio>

namespace fw {

namespace {

Active* g_active_by_hsmn[kMaxHsmCount]{};

}  // namespace

bool Fw::Init() {
  if (!pool::Init() || !evt_pool::Init()) {
    return false;
  }
  return os::KernelInitialize();
}

bool Fw::Start() {
  return os::KernelStart();
}

void Fw::Add(Hsmn hsmn, Active* active) {
  FW_ASSERT(hsmn != kHsmnUndef && hsmn < kMaxHsmCount && active != nullptr);
  FW_ASSERT(g_active_by_hsmn[hsmn] == nullptr);
  g_active_by_hsmn[hsmn] = active;
}

Active* Fw::GetActive(Hsmn hsmn) {
  if (hsmn == kHsmnUndef || hsmn >= kMaxHsmCount) {
    return nullptr;
  }
  return g_active_by_hsmn[hsmn];
}

void Fw::Send(Evt* evt) {
  FW_ASSERT(evt != nullptr);
  evt_pool::SetDynamic(evt);
  Post(evt);
}

void Fw::Send(Evt* evt, Hsmn to) {
  FW_ASSERT(evt != nullptr);
  evt->set_to(to);
  Send(evt);
}

void Fw::Post(Evt* evt) {
  FW_ASSERT(evt != nullptr);
  Active* const dest = GetActive(evt->to());
  if (dest == nullptr) {
    // Gc when evt->to() has no Fw::Add entry.
    Gc(evt);
    return;
  }
  if (!dest->Enqueue(evt)) {
    // Queue depth mis-sized.
    FW_ASSERT(false);
  }
}

void Fw::Gc(Evt* evt) {
  if (evt == nullptr || !evt->IsDynamic()) {
    return;
  }
  if (evt_pool::RetainDec(evt) != 0) {
    return;
  }
  evt->~Evt();
  evt_pool::FreePayload(evt);
}

}  // namespace fw
