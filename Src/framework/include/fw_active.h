/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_ACTIVE_H
#define FW_ACTIVE_H

#include "fw_def.h"
#include "fw_map.h"
#include "fw_maptype.h"
#include "fw_os_port.h"
#include "fw_region.h"

#include <cstddef>
#include <cstdint>

namespace fw {

class Evt;
class IScxmlAdapter;
class Model;

// Resident active (thread, queue, local HSM demux).
class Active {
 public:
  static constexpr uint16_t kDefaultQueueDepth = 64;
  static constexpr uint32_t kDefaultStackBytes = 4096;
  // Max entries in the per-active HSMN map (main plus child regions).
  static constexpr uint8_t kMaxHsmPerActive = 8;

  Active(Active const&) = delete;
  Active& operator=(Active const&) = delete;

  Hsmn hsmn() const { return hsmn_; }
  char const* name() const { return name_; }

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

  /**
   * @brief Registers a child region in the HSMN map and initializes its statechart.
   * @param reg Child region after Region::Init() on this active thread.
   */
  void Add(Region* reg);

  /**
   * @brief Creates the port queue, starts the thread, and registers Fw::Add.
   * @return False when create or start fails.
   */
  bool Start();

 protected:
  Active(char const* name, Hsmn hsmn, uint8_t fw_priority, Span<uint8_t> stack,
         Span<os::QueueRingWord> queue_mem);

  // Runs the thread loop (receives, dispatches, GC).
  void Run();

  // Runs on the Active thread after OS start. Default logs only.
  virtual void OnStart();

  /**
   * @brief Dispatches evt to the Region registered for evt->to().
   * @param evt Incoming event for dispatch.
   */
  virtual void Dispatch(Evt* evt);

  /**
   * @brief Registers the main statechart on this Active thread.
   * @param adapter scxmlcc bridge for the main statechart.
   * @param model Model for the main statechart.
   * @note Call before Start(). Main InitHsm runs at the top of Run() on this thread.
   *     Child regions use Region::Init and Add, which call InitHsm when the main chart adds them.
   */
  void RegisterHsm(IScxmlAdapter* adapter, Model* model);

  char const* name_;

 private:
  static void Entry(Active* self);

  void SaveRegion(Hsmn hsmn, Region* reg);

  // HSMN for this Active thread (evt->to() for Fw::Post).
  Hsmn hsmn_;
  uint8_t fw_priority_;
  Span<uint8_t> stack_;
  Span<os::QueueRingWord> queue_mem_;
  alignas(8) os::ActiveControl active_control_{};
  alignas(8) os::QueueControl queue_control_{};
  bool active_started_{false};

  Region m_main_reg_;  // Main statechart, bound by RegisterHsm.
  HsmnReg hsmn_reg_stor_[kMaxHsmPerActive];
  HsmnRegMap hsmn_reg_map_;

  os::ActiveControl& active_control();
  os::QueueControl& queue_control();
};

}  // namespace fw

#endif  // FW_ACTIVE_H