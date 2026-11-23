/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_TIMER_H
#define FW_TIMER_H

#include "fw_def.h"
#include "fw_os_timer.h"

#include <cstddef>
#include <cstdint>

namespace fw {

class Evt;
class Model;

// Timer-band countdown. Start() bumps generation (seq).
class Timer {
 public:
  enum class Type { Once, Periodic };

  /**
   * @brief Constructs a timer that is not registered on a Model.
   * @param hsmn Target for posted timer events.
   * @param type Timer-band event id.
   */
  Timer(Hsmn hsmn, uint16_t type);

  /**
   * @brief Constructs a statechart timer and registers it on the Model.
   * @param type Timer-band event type for this object.
   * @param model Owning statechart Model. hsmn comes from model->hsmn().
   */
  Timer(uint16_t type, Model* model);

  Timer(Timer const&) = delete;
  Timer& operator=(Timer const&) = delete;
  ~Timer();

  /**
   * @brief Arms or rearms the OS timer and advances generation.
   * @param timeout_ms Wall duration in milliseconds.
   * @param type Once or periodic at the port layer.
   */
  void Start(uint32_t timeout_ms, Type type = Type::Once);

  /**
   * @brief Stops then starts with a new timeout.
   * @param timeout_ms Wall duration in milliseconds.
   * @param type Once or periodic at the port layer.
   */
  void Restart(uint32_t timeout_ms, Type type = Type::Once);

  // Cancels the OS timer (no post).
  void Stop();

  Hsmn hsmn() const { return hsmn_; }
  uint16_t type() const { return type_; }
  Sequence seq() const { return seq_; }

  /**
   * @brief Reports whether evt matches this timer type and generation.
   * @param evt Timer-band evt posted to the owning active.
   */
  bool IsCurrent(Evt const* evt) const;

  friend void os::OnTimerExpiration(std::uintptr_t timer_self);

 private:
  void OnExpire();
  uint32_t MsToTicks(uint32_t timeout_ms) const;
  os::TimerHandle TimerHandle();

  Hsmn hsmn_;
  uint16_t type_;
  Model* model_{nullptr};
  Sequence seq_{0};
  bool created_{false};

  alignas(8) os::TimerControl timer_control_{};
};

}  // namespace fw

#endif  // FW_TIMER_H