/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * ThreadX port for fw_os_timer.h.
 ******************************************************************************/

#include "fw_os_timer.h"

#include "fw_assert.h"

#include "tx_api.h"

#include <cstdio>

namespace fw {
namespace os {

namespace {

void TxTimerExpiration(ULONG self) {
  OnTimerExpiration(static_cast<uintptr_t>(self));
}

}  // namespace

bool TimerCreate(TimerHandle control, uintptr_t owner) {
  FW_ASSERT(control != nullptr);

  UINT const status = tx_timer_create(
      &control->timer_, const_cast<char*>("fw_timer"), &TxTimerExpiration,
      static_cast<ULONG>(owner), 1U, 0U, TX_NO_ACTIVATE);
  if (status != TX_SUCCESS) {
    std::printf("fw::os::TimerCreate failed 0x%x\n",
                static_cast<unsigned>(status));
    return false;
  }
  return true;
}

void TimerDelete(TimerHandle control) {
  FW_ASSERT(control != nullptr);
  tx_timer_deactivate(&control->timer_);
  tx_timer_delete(&control->timer_);
}

bool TimerArm(TimerHandle control, uint32_t initial_ticks, uint32_t reschedule_ticks) {
  FW_ASSERT(control != nullptr);
  tx_timer_deactivate(&control->timer_);

  ULONG const ticks = static_cast<ULONG>(initial_ticks);
  ULONG const reschedule = static_cast<ULONG>(reschedule_ticks);
  UINT const status = tx_timer_change(&control->timer_, ticks, reschedule);
  if (status != TX_SUCCESS) {
    std::printf("fw::os::TimerArm tx_timer_change failed 0x%x\n",
                static_cast<unsigned>(status));
    return false;
  }
  UINT const act = tx_timer_activate(&control->timer_);
  if (act != TX_SUCCESS) {
    std::printf("fw::os::TimerArm tx_timer_activate failed 0x%x\n",
                static_cast<unsigned>(act));
    return false;
  }
  return true;
}

void TimerDisarm(TimerHandle control) {
  FW_ASSERT(control != nullptr);
  tx_timer_deactivate(&control->timer_);
}

}  // namespace os
}  // namespace fw