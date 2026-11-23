/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * OS port boundary for Gallium thin FW. Implemented only under
 * framework/threadx/ or framework/linux/. Portable code must not
 * include ThreadX or POSIX headers except via port selected fw_os_types.h.
 *
 * See fw_os_params.h and fw_os_types.h (port include path).
 ******************************************************************************/

#ifndef FW_OS_PORT_H
#define FW_OS_PORT_H

#include "fw_os_types.h"

#include <cstdint>

namespace fw {

class Evt;

namespace os {

constexpr uint32_t kMaxStaticActiveStackBytes = 8192U;
constexpr uint16_t kMaxStaticActiveQueueDepth = 256U;

constexpr uint32_t kMaxFreeThreadStackBytes = 4096U;

constexpr uint32_t kWaitForever = UINT32_MAX;

constexpr uint8_t kMaxFwPriority = 63U;

constexpr uint8_t kDefaultFwPriority = 40U;

/**
 * @brief Runs one time kernel setup for the port.
 * @return False when setup fails.
 */
bool KernelInitialize();

/**
 * @brief Transfers execution to the scheduler.
 * @return False when start fails.
 * @note On ThreadX a successful start does not return to the caller.
 */
bool KernelStart();

/**
 * @brief Yields the current thread for at least the given tick count.
 * @param ticks A zero tick count does nothing.
 */
void ThreadSleep(uint32_t ticks);

/**
 * @brief Yields the current thread for at least timeout_ms rounded up to ticks.
 * @param timeout_ms Zero does nothing.
 */
inline void ThreadSleepMs(uint32_t timeout_ms) {
  if (timeout_ms == 0U) {
    return;
  }
  ThreadSleep((timeout_ms * kOsTicksPerSec + 999U) / 1000U);
}

using CritStat = uint32_t;

/**
 * @brief Enters a port critical section and saves the previous interrupt state.
 * @param saved Output for CritExit.
 * @note saved must not be null.
 */
void CritEntry(CritStat* saved);

/**
 * @brief Restores interrupt state from a matching CritEntry.
 * @param saved Value returned by CritEntry.
 */
void CritExit(CritStat saved);

/**
 * @brief Creates the port message queue in caller owned QueueControl.
 * @param control Embedded queue_control_ or equivalent.
 * @param params Name and static queue ring storage.
 * @return True when the port queue exists.
 * @note Double create on the same control triggers FW_ASSERT.
 */
bool QueueCreate(QueueHandle control, QueueParams const& params);

/**
 * @brief Returns the queue bound to an Active after ActiveStart.
 * @param active Started active control.
 * @return Null before ActiveStart or when unbound.
 */
QueueHandle ActiveQueue(ActiveHandle active);

/**
 * @brief Stashes params, binds queue, and starts the Active thread.
 * @param control Embedded active_control_ or equivalent.
 * @param params Stack, entry, and fw::Active pointer for the thread entry.
 * @param queue Queue from QueueCreate on the same bring up attempt.
 * @return True when the thread is running.
 * @note On failure the port tears down partial bring up so Start may be retried.
 * @note Double start on the same control triggers FW_ASSERT.
 */
bool ActiveStart(ActiveHandle control, ActiveParams const& params, QueueHandle queue);

/**
 * @brief Validates params and starts a standalone worker thread.
 * @param control Caller owned ThreadControl.
 * @param params Stack, entry, and opaque arg passed to entry.
 * @return True when the thread is running.
 * @note After a failed thread create the control is reset for retry.
 * @note Stack or alignment failures return false and do not mutate the control.
 * @note A null entry_ triggers FW_ASSERT.
 * @note Double start on the same control triggers FW_ASSERT.
 */
bool ThreadStart(ThreadHandle control, ThreadParams const& params);

/**
 * @brief Enqueues an event pointer at the tail of the queue.
 * @param queue Created queue handle.
 * @param evt Posted event. Must not be null.
 * @param wait_ticks Use zero for no wait, kWaitForever, or a tick limit.
 * @return False when full or the port send fails.
 */
bool QueueSend(QueueHandle queue, Evt* evt, uint32_t wait_ticks);

/**
 * @brief Enqueues an event pointer at the head for deferred recall.
 * @param queue Created queue handle.
 * @param evt Event to insert before older entries. Must not be null.
 * @param wait_ticks Use zero for no wait, kWaitForever, or a tick limit.
 * @return False when full or the port send fails.
 */
bool QueueSendFront(QueueHandle queue, Evt* evt, uint32_t wait_ticks);

/**
 * @brief Dequeues the next event pointer.
 * @param queue Created queue handle.
 * @param evt Receives the event or nullptr on timeout or failure.
 * @param wait_ticks Use zero for no wait, kWaitForever, or a tick limit.
 * @return True when an event was received.
 */
bool QueueReceive(QueueHandle queue, Evt** evt, uint32_t wait_ticks);

}  // namespace os
}  // namespace fw

#endif  // FW_OS_PORT_H