/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * OS timer port for fw::Timer. Implemented under framework/threadx/ or linux/.
 * Portable code must not include ThreadX or POSIX headers.
 ******************************************************************************/

#ifndef FW_OS_TIMER_H
#define FW_OS_TIMER_H

#include "fw_os_types.h"

#include <cstdint>

namespace fw {

class Timer;

namespace os {

/**
 * @brief Creates the port timer object in caller-owned TimerControl.
 * @param control Handle to fw::Timer's embedded timer_control_ (or equivalent).
 * @param owner Passed back to OnTimerExpiration when the timer fires.
 * @return True when the port object is created.
 */
bool TimerCreate(TimerHandle control, uintptr_t owner);

/**
 * @brief Destroys the port timer object.
 * @param control Handle used by TimerCreate.
 */
void TimerDelete(TimerHandle control);

/**
 * @brief Arms or rearms expiration (disarms first at the port layer).
 * @param control Handle used by TimerCreate.
 * @param initial_ticks Ticks until the next expiration.
 * @param reschedule_ticks Periodic re-arm interval, or zero for one-shot.
 * @return True when change and activate succeed.
 */
bool TimerArm(TimerHandle control, uint32_t initial_ticks, uint32_t reschedule_ticks);

/**
 * @brief Disarms the port timer without destroying it.
 * @param control Handle used by TimerCreate.
 */
void TimerDisarm(TimerHandle control);

// Port expiry entry. Forwards into Timer::OnExpire.
void OnTimerExpiration(uintptr_t timer_self);

}  // namespace os
}  // namespace fw

#endif  // FW_OS_TIMER_H