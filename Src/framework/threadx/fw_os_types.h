/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * ThreadX placement control types. Selected via -I../Src/framework/threadx.
 ******************************************************************************/

#ifndef FW_OS_TYPES_H
#define FW_OS_TYPES_H

#include "fw_os_params.h"

#include "tx_api.h"

#include <cstdint>

namespace fw {
namespace os {

struct ActiveControl {
  TX_THREAD thread_{};
  uint8_t* stack_{nullptr};
  uint32_t stack_size_{0};
  QueueHandle queue_{nullptr};
  ActiveParams params_{};
  bool ThreadCreated_{false};
};

struct QueueControl {
  TX_QUEUE queue_{};
  QueueRingWord* storage_{nullptr};
  uint16_t depth_{0};
  bool created_{false};
};

struct ThreadControl {
  TX_THREAD thread_{};
  uint8_t* stack_{nullptr};
  uint32_t stack_size_{0};
  ThreadParams params_{};
  bool ThreadCreated_{false};
};

struct TimerControl {
  TX_TIMER timer_{};
};

}  // namespace os
}  // namespace fw

#endif  // FW_OS_TYPES_H