/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Outstanding request sequence records for SendReq and CheckCfm.
 ******************************************************************************/

#ifndef FW_SEQREC_H
#define FW_SEQREC_H

#include "fw_assert.h"
#include "fw_def.h"
#include "fw_map.h"

#include <cstddef>

namespace fw {

// Caller provides any critical section required for Save / Match.
// Records outgoing sequence numbers on req/ind for cfm/rsp matching.
template <class Key, size_t N>
class SeqRec {
 public:
  explicit SeqRec(Key unused_key)
      : map_(map_storage_, N, KeyValue<Key, Sequence>(unused_key, 0)) {}

  void Reset() { map_.Reset(); }

  void Save(Key key, Sequence seq, bool reset) {
    FW_ASSERT(key != map_.GetUnusedKey());
    if (reset) {
      Reset();
    }
    map_.Save(KeyValue<Key, Sequence>(key, seq));
  }

  bool Match(Key key, Sequence seq_to_match) {
    if (key == map_.GetUnusedKey()) {
      return false;
    }
    KeyValue<Key, Sequence>* const kv = map_.GetByKey(key);
    if (kv == nullptr) {
      return false;
    }
    if (kv->value() != seq_to_match) {
      return false;
    }
    *kv = KeyValue<Key, Sequence>(map_.GetUnusedKey(), 0);
    return true;
  }

  void Clear(Key key) { map_.ClearByKey(key); }

  bool IsCleared(Key key) {
    FW_ASSERT(key != map_.GetUnusedKey());
    return map_.GetByKey(key) == nullptr;
  }

  bool IsAllCleared() const { return map_.IsAllCleared(); }

 private:
  KeyValue<Key, Sequence> map_storage_[N]{};
  Map<Key, Sequence> map_;
};

using EvtSeqRec = SeqRec<Hsmn, 16>;

}  // namespace fw

#endif  // FW_SEQREC_H