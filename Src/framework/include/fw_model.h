/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * scxmlcc user_model shell (defer, raise, curr_evt, post).
 * Timer events must not Defer() or Raise(). See fw_timer.h.
 ******************************************************************************/

#ifndef FW_MODEL_H
#define FW_MODEL_H

#include "fw_def.h"
#include "fw_seqrec.h"

#include <cstdint>

namespace fw {

class Active;
class Evt;
class ErrorEvt;
class IScxmlAdapter;
class Timer;

// Per-statechart messaging and dispatch context for one HSMN.
class Model {
 public:
  static constexpr uint16_t kDeferQueueDepth = 16;
  static constexpr uint16_t kInternalQueueDepth = 64;
  static constexpr uint16_t kMaxRegisteredTimers = 16;

  Model(Model const&) = delete;
  Model& operator=(Model const&) = delete;

  /**
   * @brief Binds this statechart Model to a container Active and HSMN.
   * @param hsmn Local dispatch key for this statechart (main or region).
   * @param container Queue-owning Active that runs Dispatch for this model.
   */
  Model(Hsmn hsmn, Active* container);

  Hsmn hsmn() const { return hsmn_; }
  Active* container() const { return container_; }
  char const* name() const;
  Evt const* curr_evt() const { return curr_evt_; }
  void set_curr_evt(Evt* evt) { curr_evt_ = evt; }

  /**
   * @brief Incoming dispatch event (non-null).
   * @note Call only from transition_actions::run. Not for enter/exit.
   *       FW_ASSERT if curr_evt_ is null (e.g. Init() initial transitions).
   */
  Evt const& e() const;

  /**
   * @brief Defers curr_evt_ until Recall().
   * @note Asserts when curr_evt_ is a timer or internal event.
   */
  void Defer();

  // Re-enqueues deferred events at queue head.
  void Recall();

  /**
   * @brief Queues an internal evt for DispatchInternals.
   * @param evt Dynamic event. Routing is set to this model's hsmn().
   */
  void Raise(Evt* evt);

  /**
   * @brief Drains the internal ring through the adapter until empty.
   * @param adapter Statechart adapter bound to this model.
   */
  void DispatchInternals(IScxmlAdapter& adapter);

  Sequence GenSeq() { return ++next_seq_; }

  /**
   * @brief Posts evt via Fw::Post using routing on evt.
   * @param evt from() is set to hsmn() when still undefined.
   */
  void Send(Evt* evt);

  /**
   * @brief Posts evt with a new seq and explicit to HSMN.
   * @param evt Allocated request or indication.
   * @param to Peer HSMN.
   */
  void Send(Evt* evt, Hsmn to);

  /**
   * @brief Posts evt with fixed to and seq.
   * @param evt Confirmation or routed message.
   * @param to Destination HSMN.
   * @param seq Correlation sequence.
   */
  void Send(Evt* evt, Hsmn to, Sequence seq);

  /**
   * @brief Sends a request and records outstanding seq for CheckCfm.
   * @param evt Request event.
   * @param to Peer HSMN.
   * @param reset When true, clears prior outstanding entries before Save.
   */
  void SendReq(Evt* evt, Hsmn to, bool reset);

  /** @brief Same as SendReq (indication with outstanding seq). */
  void SendInd(Evt* evt, Hsmn to, bool reset) { SendReq(evt, to, reset); }

  /**
   * @brief Standard handling of a confirmation or response event.
   * @param cfm Incoming confirmation or response.
   * @param all_received Set true when all expected cfm/rsp have been received (evt_seq_
   *        empty), including when already empty at start.
   * @return True on match success, sequence mismatch (ignored), or empty evt_seq_ at start;
   *         false when a match reports a non-success error.
   */
  bool CheckCfm(ErrorEvt const& cfm, bool& all_received);

  /** @brief Same as CheckCfm (response to SendInd). */
  bool CheckRsp(ErrorEvt const& rsp, bool& all_received) {
    return CheckCfm(rsp, all_received);
  }

  // Forwards to Fw::Post.
  void Post(Evt* evt);

  /**
   * @brief Sends cfm with routing copied from req.
   * @param cfm Outbound confirmation. Marked dynamic before post.
   * @param req Incoming request to confirm.
   */
  void SendCfm(Evt* cfm, Evt const& req);

  /**
   * @brief Sends a confirmation and clears a saved static request.
   * @param cfm Outbound confirmation.
   * @param saved_req Saved static request to confirm. Cleared after send.
   */
  void SendCfm(Evt* cfm, Evt& saved_req);

  /** @brief Same as SendCfm (incoming indication). */
  void SendRsp(Evt* rsp, Evt const& ind) { SendCfm(rsp, ind); }

  /** @brief Same as SendCfm (saved indication). */
  void SendRsp(Evt* rsp, Evt& saved_ind) { SendCfm(rsp, saved_ind); }

  /**
   * @brief Passes non-timer events and filters stale timer events before dispatch.
   * @param evt Incoming event for this dispatch step.
   * @return False when a timer event is not current for a registered Timer.
   */
  bool AcceptTimerEvt(Evt* evt) const;

 protected:
  // Local dispatch key for this statechart (main or region).
  Hsmn hsmn_{kHsmnUndef};
  // Queue-owning Active that runs Dispatch for this statechart.
  Active* container_{nullptr};
  // Event under statechart dispatch, set for each DispatchMicroStep.
  Evt* curr_evt_{nullptr};
  // True while DispatchInternals processes internal events.
  bool processing_internal_{false};
  Sequence next_seq_{0};
  // Outstanding SendReq sequences for CheckCfm.
  EvtSeqRec evt_seq_{kHsmnUndef};

  Evt* defer_stack_[kDeferQueueDepth]{};
  uint16_t defer_count_{0};

  Evt* internal_ring_[kInternalQueueDepth]{};
  uint16_t internal_head_{0};
  uint16_t internal_tail_{0};
  uint16_t internal_count_{0};

  // Statechart timers consulted by AcceptTimerEvt.
  Timer const* registered_timers_[kMaxRegisteredTimers]{};
  uint16_t registered_timer_count_{0};

  void RegisterTimer(Timer const* timer);
  void UnregisterTimer(Timer const* timer);

  friend class Timer;
};

}  // namespace fw

#endif  // FW_MODEL_H