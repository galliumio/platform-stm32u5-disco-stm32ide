/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_H
#define FW_H

#include "fw_def.h"

namespace fw {

class Active;
class Evt;

// Global pool/kernel bring-up, HSMN routing, and dynamic event GC.
class Fw {
 public:
  /**
   * @brief Initializes the event pool and OS port.
   * @return False when pool or kernel setup fails.
   */
  static bool Init();

  /**
   * @brief Starts the scheduler when the port provides one.
   * @return False when start fails.
   */
  static bool Start();

  /**
   * @brief Registers which Active receives Fw::Post for an HSMN.
   * @param hsmn Destination key.
   * @param active Resident active that owns the queue for this HSMN.
   * @note hsmn must be unique until replaced.
   */
  static void Add(Hsmn hsmn, Active* active);

  /**
   * @brief Enqueues evt on the Active registered for evt->to().
   * @param evt Requires valid to() when routing applies.
   */
  static void Post(Evt* evt);

  /**
   * @brief Marks evt dynamic and posts using routing already on evt.
   * @param evt Heap-allocated event. Marked dynamic before post.
   * @note For threads outside Model (e.g. main). Does not set from() or seq().
   *       evt->to() must be set before Send.
   */
  static void Send(Evt* evt);

  /**
   * @brief Sets evt->to(), marks dynamic, and posts.
   * @param evt Heap-allocated event. Marked dynamic before post.
   * @param to Destination HSMN.
   * @note For threads outside Model. Does not set from() or seq().
   */
  static void Send(Evt* evt, Hsmn to);

  /**
   * @brief Releases a dynamic event when its retain count reaches zero.
   * @param evt May be null. Ignores static storage.
   */
  static void Gc(Evt* evt);

  /**
   * @brief Looks up the resident Active for an HSMN.
   * @param hsmn Routing key.
   * @return Null when unregistered or out of range.
   */
  static Active* GetActive(Hsmn hsmn);
};

}  // namespace fw

#endif  // FW_H