/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Portable OS port parameter and handle types (no placement structs or sizes).
 ******************************************************************************/

#ifndef FW_OS_PARAMS_H
#define FW_OS_PARAMS_H

#include "fw_span.h"

#include <cstdint>

namespace fw {

class Active;

namespace os {

// Kernel tick rate for ms to tick conversion (ThreadSleep, queue waits, Timer).
// ThreadX builds must match TX_TIMER_TICKS_PER_SECOND in tx_user.h.
constexpr uint32_t kOsTicksPerSec = 100U;

using QueueRingWord = uint32_t;

using ActiveEntryFn = void (*)(Active* active);
using ThreadEntryFn = void (*)(void* arg);

struct ActiveParams {
  const char* name_;
  Span<uint8_t> stack_;
  uint8_t fw_priority_;
  ActiveEntryFn entry_;
  Active* active_;
};

struct ThreadParams {
  const char* name_;
  Span<uint8_t> stack_;
  uint8_t fw_priority_;
  ThreadEntryFn entry_;
  void* arg_;
};

struct QueueParams {
  const char* name_;
  Span<QueueRingWord> queue_mem_;
};

struct ActiveControl;
struct QueueControl;
struct ThreadControl;
struct TimerControl;

using ActiveHandle = ActiveControl*;
using QueueHandle = QueueControl*;
using ThreadHandle = ThreadControl*;
using TimerHandle = TimerControl*;

}  // namespace os
}  // namespace fw

#endif  // FW_OS_PARAMS_H