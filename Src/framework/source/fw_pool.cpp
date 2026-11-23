/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_pool.h"

#include "fw_assert.h"
#include "fw_os_pool.h"

namespace fw {
namespace pool {

namespace {

alignas(4) uint8_t s_storage_small[detail::StorageBytes<
    kBlockCount[static_cast<size_t>(Tier::kSmall)], BlockBytes(Tier::kSmall)>()];
alignas(4) uint8_t s_storage_medium[detail::StorageBytes<
    kBlockCount[static_cast<size_t>(Tier::kMedium)], BlockBytes(Tier::kMedium)>()];
alignas(4) uint8_t s_storage_large[detail::StorageBytes<
    kBlockCount[static_cast<size_t>(Tier::kLarge)], BlockBytes(Tier::kLarge)>()];
alignas(4) uint8_t s_storage_xlarge[detail::StorageBytes<
    kBlockCount[static_cast<size_t>(Tier::kXLarge)], BlockBytes(Tier::kXLarge)>()];

os::BlockPoolId s_os_pool_id{os::kInvalidBlockPoolId};

os::BlockPoolDesc BuildOsPoolDesc() {
  static os::BlockTierDesc const tiers[static_cast<size_t>(Tier::kCount)] = {
      {kBlockCount[static_cast<size_t>(Tier::kSmall)], BlockBytes(Tier::kSmall),
       s_storage_small, sizeof(s_storage_small), "fw_pool_s"},
      {kBlockCount[static_cast<size_t>(Tier::kMedium)], BlockBytes(Tier::kMedium),
       s_storage_medium, sizeof(s_storage_medium), "fw_pool_m"},
      {kBlockCount[static_cast<size_t>(Tier::kLarge)], BlockBytes(Tier::kLarge),
       s_storage_large, sizeof(s_storage_large), "fw_pool_l"},
      {kBlockCount[static_cast<size_t>(Tier::kXLarge)], BlockBytes(Tier::kXLarge),
       s_storage_xlarge, sizeof(s_storage_xlarge), "fw_pool_x"},
  };
  os::BlockPoolDesc desc{};
  desc.tier_count = static_cast<size_t>(Tier::kCount);
  desc.tiers = tiers;
  return desc;
}

}  // namespace

namespace detail {

namespace {

Tier TierForPayload(size_t payload_bytes, size_t const* tier_payload_bytes) {
  FW_ASSERT(tier_payload_bytes != nullptr);
  for (size_t i = 0; i < static_cast<size_t>(Tier::kCount); ++i) {
    if (payload_bytes <= tier_payload_bytes[i]) {
      return static_cast<Tier>(i);
    }
  }
  FW_ASSERT(false);
  return Tier::kSmall;
}

}  // namespace

void* AllocPayload(os::BlockPoolId pool_id, size_t payload_bytes, size_t const* tier_payload_bytes) {
  FW_ASSERT(payload_bytes > 0U);
  Tier const tier = TierForPayload(payload_bytes, tier_payload_bytes);
  size_t block_bytes{0};
  void* const block = os::AllocBlock(pool_id, static_cast<uint8_t>(tier), &block_bytes);
  FW_ASSERT(block != nullptr);
  FW_ASSERT(block_bytes >= sizeof(BlockHdr) + payload_bytes);
  auto* const hdr = static_cast<BlockHdr*>(block);
  HdrInit(hdr, tier);
  return static_cast<uint8_t*>(block) + sizeof(BlockHdr);
}

}  // namespace detail

bool Init() {
  if (s_os_pool_id != os::kInvalidBlockPoolId) {
    return true;
  }
  os::BlockPoolDesc const desc = BuildOsPoolDesc();
  return os::CreateBlockPool(desc, &s_os_pool_id);
}

void* Alloc(size_t payload_bytes) {
  return detail::AllocPayload(s_os_pool_id, payload_bytes, kPayloadBytes);
}

void FreePayload(void* payload) {
  FW_ASSERT(payload != nullptr);
  void* const block = static_cast<void*>(HdrFromPayload(payload));
  os::ReleaseBlock(block);
}

}  // namespace pool
}  // namespace fw