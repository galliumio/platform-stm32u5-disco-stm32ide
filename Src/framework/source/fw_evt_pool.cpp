/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_evt_pool.h"

#include "fw_assert.h"
#include "fw_evt.h"
#include "fw_os_pool.h"

namespace fw {
namespace evt_pool {

namespace {

alignas(4) uint8_t s_storage_small[pool::detail::StorageBytes<
    kBlockCount[static_cast<size_t>(pool::Tier::kSmall)], evt_pool::BlockBytes(pool::Tier::kSmall)>()];
alignas(4) uint8_t s_storage_medium[pool::detail::StorageBytes<
    kBlockCount[static_cast<size_t>(pool::Tier::kMedium)], evt_pool::BlockBytes(pool::Tier::kMedium)>()];
alignas(4) uint8_t s_storage_large[pool::detail::StorageBytes<
    kBlockCount[static_cast<size_t>(pool::Tier::kLarge)], evt_pool::BlockBytes(pool::Tier::kLarge)>()];
alignas(4) uint8_t s_storage_xlarge[pool::detail::StorageBytes<
    kBlockCount[static_cast<size_t>(pool::Tier::kXLarge)], evt_pool::BlockBytes(pool::Tier::kXLarge)>()];

os::BlockPoolId s_os_pool_id{os::kInvalidBlockPoolId};

os::BlockPoolDesc BuildOsPoolDesc() {
  static os::BlockTierDesc const tiers[static_cast<size_t>(pool::Tier::kCount)] = {
      {kBlockCount[static_cast<size_t>(pool::Tier::kSmall)], evt_pool::BlockBytes(pool::Tier::kSmall),
       s_storage_small, sizeof(s_storage_small), "fw_evt_s"},
      {kBlockCount[static_cast<size_t>(pool::Tier::kMedium)], evt_pool::BlockBytes(pool::Tier::kMedium),
       s_storage_medium, sizeof(s_storage_medium), "fw_evt_m"},
      {kBlockCount[static_cast<size_t>(pool::Tier::kLarge)], evt_pool::BlockBytes(pool::Tier::kLarge),
       s_storage_large, sizeof(s_storage_large), "fw_evt_l"},
      {kBlockCount[static_cast<size_t>(pool::Tier::kXLarge)], evt_pool::BlockBytes(pool::Tier::kXLarge),
       s_storage_xlarge, sizeof(s_storage_xlarge), "fw_evt_x"},
  };
  os::BlockPoolDesc desc{};
  desc.tier_count = static_cast<size_t>(pool::Tier::kCount);
  desc.tiers = tiers;
  return desc;
}

}  // namespace

bool Init() {
  if (s_os_pool_id != os::kInvalidBlockPoolId) {
    return true;
  }
  os::BlockPoolDesc const desc = BuildOsPoolDesc();
  return os::CreateBlockPool(desc, &s_os_pool_id);
}

void* Alloc(size_t payload_bytes) {
  return pool::detail::AllocPayload(s_os_pool_id, payload_bytes, kPayloadBytes);
}

void FreePayload(void* payload) {
  FW_ASSERT(payload != nullptr);
  auto* const evt = static_cast<Evt*>(payload);
  FW_ASSERT(evt->IsDynamic());
  void* const block = static_cast<void*>(pool::HdrFromPayload(payload));
  os::ReleaseBlock(block);
}

void SetDynamic(Evt* evt) {
  FW_ASSERT(evt != nullptr && !evt->IsDynamic());
  evt->MarkDynamic();
  evt->set_retain(1);
}

uint16_t RetainGet(Evt* evt) {
  FW_ASSERT(evt != nullptr && evt->IsDynamic());
  return evt->retain();
}

void RetainInc(Evt* evt) {
  FW_ASSERT(evt != nullptr && evt->IsDynamic());
  evt->set_retain(static_cast<uint16_t>(evt->retain() + 1U));
}

uint16_t RetainDec(Evt* evt) {
  FW_ASSERT(evt != nullptr && evt->IsDynamic());
  FW_ASSERT(evt->retain() > 0);
  uint16_t const next = static_cast<uint16_t>(evt->retain() - 1U);
  evt->set_retain(next);
  return next;
}

}  // namespace evt_pool
}  // namespace fw