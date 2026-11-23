/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Fixed size key value map with a sentinel unused key.
 ******************************************************************************/

#ifndef FW_MAP_H
#define FW_MAP_H

#include "fw_assert.h"
#include "fw_kv.h"

#include <cstdint>

namespace fw {

// Fixed-capacity map in caller storage. Key must support equality.
template <class Key, class Value>
class Map {
 public:
  /**
   * @brief Binds map storage and clears every slot to the unused pair.
   * @param kv Slot array with count elements.
   * @param count Slot count.
   * @param unused_kv Sentinel marking free slots.
   */
  Map(KeyValue<Key, Value> kv[], uint32_t count, KeyValue<Key, Value> const& unused_kv)
      : kv_(kv), count_(count), unused_kv_(unused_kv) {
    Reset();
  }

  Map() = default;

  /**
   * @brief Binds storage after default construction.
   * @param kv Slot array with count elements.
   * @param count Slot count.
   * @param unused_kv Sentinel marking free slots.
   */
  void Init(KeyValue<Key, Value> kv[], uint32_t count, KeyValue<Key, Value> const& unused_kv) {
    FW_ASSERT(kv_ == nullptr && count_ == 0);
    kv_ = kv;
    count_ = count;
    unused_kv_ = unused_kv;
    Reset();
  }

  // Resets all slots to unused.
  void Reset() {
    FW_ASSERT(kv_ != nullptr && count_ != 0);
    for (uint32_t i = 0; i < count_; ++i) {
      kv_[i] = unused_kv_;
    }
  }

  /**
   * @brief Finds a slot by key.
   * @param k Key to match.
   * @return Slot pointer or null when missing.
   */
  KeyValue<Key, Value>* GetByKey(Key const& k) {
    FW_ASSERT(kv_ != nullptr && count_ != 0);
    for (uint32_t i = 0; i < count_; ++i) {
      if (kv_[i].key() == k) {
        return &kv_[i];
      }
    }
    return nullptr;
  }

  /**
   * @brief Marks a key slot unused when present.
   * @param k Key to clear.
   * @return True when a slot was cleared.
   */
  bool ClearByKey(Key const& k) {
    KeyValue<Key, Value>* const kv = GetByKey(k);
    if (kv == nullptr) {
      return false;
    }
    *kv = unused_kv_;
    return true;
  }

  /**
   * @brief Occupies the first free slot with kv.
   * @param kv Entry to store.
   * @note Asserts when no free slot remains.
   */
  void Save(KeyValue<Key, Value> const& kv) {
    KeyValue<Key, Value>* const slot = GetByKey(unused_kv_.key());
    FW_ASSERT(slot != nullptr);
    *slot = kv;
  }

  Key const& GetUnusedKey() const { return unused_kv_.key(); }

  uint32_t GetUnusedCount() const {
    FW_ASSERT(kv_ != nullptr && count_ != 0);
    uint32_t n = 0;
    for (uint32_t i = 0; i < count_; ++i) {
      if (kv_[i].key() == unused_kv_.key()) {
        ++n;
      }
    }
    return n;
  }

  uint32_t GetUsedCount() const { return count_ - GetUnusedCount(); }

  bool IsAllCleared() const { return GetUsedCount() == 0; }

 private:
  KeyValue<Key, Value>* kv_{nullptr};
  uint32_t count_{0};
  KeyValue<Key, Value> unused_kv_{};

  Map(Map const&) = delete;
  Map& operator=(Map const&) = delete;
};

}  // namespace fw

#endif  // FW_MAP_H