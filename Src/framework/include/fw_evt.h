/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_EVT_H
#define FW_EVT_H

#include "fw_def.h"
#include "fw_error.h"
#include "fw_assert.h"

#include <cstddef>
#include <cstdint>

namespace fw {

class Evt;
class Model;

namespace evt_pool {
void SetDynamic(Evt* evt);
uint16_t RetainGet(Evt* evt);
void RetainInc(Evt* evt);
uint16_t RetainDec(Evt* evt);
}  // namespace evt_pool

// Posted message (static slot or pool).
class Evt {
 public:
  Evt() = default;
  Evt(uint16_t type, Hsmn to = kHsmnUndef, Hsmn from = kHsmnUndef, Sequence seq = 0)
      : type_(type), to_(to), from_(from), seq_(seq) {}

  // Allocates concrete event types from the pool.
  void* operator new(size_t size);
  // Frees pool storage when dynamic and retain is zero.
  static void operator delete(void* ptr);
  static void operator delete(void* ptr, size_t size);

  // Clears a static copy (asserts if dynamic).
  void Clear() {
    FW_ASSERT(!IsDynamic());
    type_ = 0;
    to_ = kHsmnUndef;
    from_ = kHsmnUndef;
    seq_ = 0;
    flags_ = 0;
  }

  virtual ~Evt() = default;

  Evt(Evt const&) = delete;
  Evt(Evt&&) = delete;
  Evt& operator=(Evt&&) = delete;

  Evt& operator=(Evt const& src) {
    type_ = src.type_;
    to_ = src.to_;
    from_ = src.from();
    seq_ = src.seq();
    return *this;
  }

  uint16_t type() const { return type_; }
  void set_type(uint16_t type) { type_ = type; }

  Hsmn to() const { return to_; }
  void set_to(Hsmn to) { to_ = to; }

  Hsmn from() const { return from_; }
  void set_from(Hsmn from) { from_ = from; }

  Sequence seq() const { return seq_; }
  void set_seq(Sequence seq) { seq_ = seq; }

  bool in_use() const { return type_ != 0; }
  bool IsDynamic() const { return (flags_ & kFlagDynamic) != 0; }

 private:
  static constexpr uint8_t kFlagDynamic = 1U;

  void MarkDynamic() { flags_ = static_cast<uint8_t>(flags_ | kFlagDynamic); }

  uint16_t retain() const { return retain_; }
  void set_retain(uint16_t retain) { retain_ = retain; }

  uint16_t type_{0};
  Hsmn to_{kHsmnUndef};
  Hsmn from_{kHsmnUndef};
  Sequence seq_{0};
  uint8_t flags_{0};
  uint16_t retain_{0};

  friend class Fw;
  friend class Model;
  friend void evt_pool::SetDynamic(Evt* evt);
  friend uint16_t evt_pool::RetainGet(Evt* evt);
  friend void evt_pool::RetainInc(Evt* evt);
  friend uint16_t evt_pool::RetainDec(Evt* evt);
};

#define ERROR_EVT_CAST(e_) static_cast<fw::ErrorEvt const&>(e_)

// Carries fw::Error, origin HSMN, and reason on Cfms and failures.
class ErrorEvt : public Evt {
 public:
  ErrorEvt(uint16_t type, Hsmn to = kHsmnUndef, Hsmn from = kHsmnUndef, Sequence seq = 0,
           Error error = kErrorSuccess, Hsmn origin = kHsmnUndef, Reason reason = 0)
      : Evt(type, to, from, seq), error_(error), origin_(origin), reason_(reason) {}

  ErrorEvt(uint16_t type, Error err, Hsmn origin_hsmn = kHsmnUndef, Reason err_reason = 0)
      : Evt(type), error_(err), origin_(origin_hsmn), reason_(err_reason) {}

  ErrorEvt(ErrorEvt const&) = delete;
  ErrorEvt(ErrorEvt&&) = delete;
  ErrorEvt& operator=(ErrorEvt&&) = delete;

  ErrorEvt& operator=(ErrorEvt const& src) {
    Evt::operator=(src);
    error_ = src.error();
    origin_ = src.origin();
    reason_ = src.reason();
    return *this;
  }

  // Clears a static copy (asserts if dynamic).
  void Clear() {
    Evt::Clear();
    error_ = kErrorSuccess;
    origin_ = kHsmnUndef;
    reason_ = 0;
  }

  Error error() const { return error_; }
  void set_error(Error error) { error_ = error; }

  Hsmn origin() const { return origin_; }
  void set_origin(Hsmn origin) { origin_ = origin; }

  Reason reason() const { return reason_; }
  void set_reason(Reason reason) { reason_ = reason; }

 private:
  Error error_{kErrorSuccess};
  Hsmn origin_{kHsmnUndef};
  Reason reason_{0};
};

}  // namespace fw

#endif  // FW_EVT_H