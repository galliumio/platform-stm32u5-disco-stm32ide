/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_evt.h"

#include "fw_assert.h"
#include "fw_evt_pool.h"

#include <new>

namespace fw {

static_assert(sizeof(Evt) <= evt_pool::kPayloadBytes[static_cast<size_t>(pool::Tier::kSmall)],
              "Evt must fit small tier payload");
static_assert(sizeof(ErrorEvt) <= evt_pool::kPayloadBytes[static_cast<size_t>(pool::Tier::kSmall)],
              "ErrorEvt must fit small tier payload");

void* Evt::operator new(size_t size) {
  void* const mem = evt_pool::Alloc(size);
  FW_ASSERT(mem != nullptr);
  return mem;
}

void Evt::operator delete(void* ptr) {
  (void)ptr;
  FW_ASSERT(false);
}

void Evt::operator delete(void* ptr, size_t size) {
  (void)ptr;
  (void)size;
  FW_ASSERT(false);
}

}  // namespace fw