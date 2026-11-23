/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Fixed key-value pair for fw::Map.
 ******************************************************************************/

#ifndef FW_KV_H
#define FW_KV_H

#include "fw_assert.h"

namespace fw {

// Element type for fw::Map fixed-slot tables.
template <class Key, class Value>
class KeyValue final {
 public:
  KeyValue(Key k, Value v) : key_(k), value_(v) {}
  KeyValue() = default;

  Key const& key() const { return key_; }
  Value const& value() const { return value_; }
  void set_key(Key const& k) { key_ = k; }
  void set_value(Value const& v) { value_ = v; }

 private:
  Key key_{};
  Value value_{};
};

}  // namespace fw

#endif  // FW_KV_H