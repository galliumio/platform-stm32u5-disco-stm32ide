/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Linux host placement control types. Selected via -I../Src/framework/linux.
 ******************************************************************************/

#ifndef FW_OS_TYPES_H
#define FW_OS_TYPES_H

#include "fw_os_params.h"

#include <pthread.h>

#include <cstdint>

namespace fw {
namespace os {

struct QueueImpl;

struct ActiveControl {
  pthread_t thread_{};
  uint8_t* stack_{nullptr};
  uint32_t stack_size_{0};
  QueueHandle queue_{nullptr};
  ActiveParams params_{};
  bool ThreadCreated_{false};
};

struct QueueControl {
  QueueImpl* impl_{nullptr};
  bool created_{false};
};

struct ThreadControl {
  pthread_t thread_{};
  uint8_t* stack_{nullptr};
  uint32_t stack_size_{0};
  ThreadParams params_{};
  bool ThreadCreated_{false};
};

// Placeholder until linux/fw_os_timer.cpp exists.
struct TimerControl {
  alignas(8) uint8_t reserved_[64];
};

}  // namespace os
}  // namespace fw

#endif  // FW_OS_TYPES_H