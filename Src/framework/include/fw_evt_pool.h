/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Event block pools (separate port instances). Retain counts live on Evt.
 ******************************************************************************/

#ifndef FW_EVT_POOL_H
#define FW_EVT_POOL_H

#include "fw_pool.h"

#include <cstddef>
#include <cstdint>

namespace fw {

class Evt;

namespace evt_pool {

constexpr size_t kPayloadBytes[static_cast<size_t>(pool::Tier::kCount)] = {
    32, 64, 256, 2048,
};

constexpr size_t kBlockCount[static_cast<size_t>(pool::Tier::kCount)] = {
    32, 8, 8, 2,
};

constexpr size_t BlockBytes(pool::Tier tier) {
  return sizeof(pool::BlockHdr) + kPayloadBytes[static_cast<size_t>(tier)];
}

bool Init();

void* Alloc(size_t payload_bytes);
void FreePayload(void* payload);

void SetDynamic(Evt* evt);

uint16_t RetainGet(Evt* evt);
void RetainInc(Evt* evt);
uint16_t RetainDec(Evt* evt);

}  // namespace evt_pool
}  // namespace fw

#endif  // FW_EVT_POOL_H