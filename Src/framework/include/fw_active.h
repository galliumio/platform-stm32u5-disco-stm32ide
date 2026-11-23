/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_ACTIVE_H
#define FW_ACTIVE_H

#include "fw_def.h"
#include "fw_os_port.h"

#include <cstddef>
#include <cstdint>

namespace fw {

class Evt;
class IScxmlAdapter;
class Model;

// One slot per statechart instance on this Active thread.
class HsmSlot {
 public:
  HsmSlot() = default;

  HsmSlot(Hsmn hsmn, IScxmlAdapter* adapter, Model* model)
      : hsmn_(hsmn), adapter_(adapter), model_(model) {}

  Hsmn hsmn() const { return hsmn_; }
  IScxmlAdapter* adapter() const { return adapter_; }
  Model* model() const { return model_; }

 private:
  // Dispatches when evt->to() matches hsmn_.
  Hsmn hsmn_{kHsmnUndef};
  // Adapter to scxml machine to run its Init and DispatchMicroStep.
  IScxmlAdapter* adapter_{nullptr};
  // Statechart Model whose container() is this Active.
  Model* model_{nullptr};
};

// Resident active (thread, queue, local HSM demux).
class Active {
 public:
  static constexpr uint16_t kDefaultQueueDepth = 64;
  static constexpr uint32_t kDefaultStackBytes = 4096;
  // Max statechart slots on this thread (main plus region).
  static constexpr uint8_t kMaxHsmPerActive = 8;

  Active(Active const&) = delete;
  Active& operator=(Active const&) = delete;

  Hsmn hsmn() const { return hsmn_; }

  /**
   * @brief Enqueues at the tail of this active's queue.
   * @param evt Posted event.
   * @return False when full (non-blocking).
   */
  bool Enqueue(Evt* evt);

  /**
   * @brief Enqueues at the head for deferred recall.
   * @param evt Inserted before older queue entries.
   * @return False when full.
   */
  bool EnqueueFront(Evt* evt);

 protected:
  Active(char const* name, Hsmn hsmn, uint8_t fw_priority, Span<uint8_t> stack,
         Span<os::QueueRingWord> queue_mem);

  /**
   * @brief Creates the port queue, starts the thread, and registers Fw::Add.
   * @return False when create or start fails.
   */
  bool Start();

  // Runs the thread loop (receives, dispatches, GC).
  void Run();

  // Runs on the Active thread after OS start. Default logs only.
  virtual void OnStart();

  /**
   * @brief Dispatches evt to the statechart slot matching evt->to().
   * @param evt Incoming event for dispatch.
   */
  virtual void Dispatch(Evt* evt);

  /**
   * @brief Registers one statechart slot for demux on this Active thread.
   * @param adapter scxmlcc bridge for the statechart being registered.
   * @param model Model of the statechart being registered.
   * @note Called before Start(), once per statechart (main or region).
   */
  void RegisterHsm(IScxmlAdapter* adapter, Model* model);

  char const* name_;

 private:
  static void Entry(Active* self);

  // HSMN for this Active thread (evt->to() for Fw::Post).
  Hsmn hsmn_;
  uint8_t fw_priority_;
  Span<uint8_t> stack_;
  Span<os::QueueRingWord> queue_mem_;
  alignas(8) os::ActiveControl active_control_{};
  alignas(8) os::QueueControl queue_control_{};
  bool active_started_{false};

  // Statecharts on this thread (keyed by model->hsmn()).
  HsmSlot hsm_slots_[kMaxHsmPerActive]{};
  uint8_t hsm_slot_count_{0};

  os::ActiveHandle ActiveHandle();
  os::QueueHandle QueueHandle();
};

}  // namespace fw

#endif  // FW_ACTIVE_H