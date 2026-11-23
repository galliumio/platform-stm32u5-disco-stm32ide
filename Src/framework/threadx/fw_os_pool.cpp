/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_os_pool.h"

#include "fw_assert.h"

#include "tx_api.h"

#include <cstdio>

namespace fw {
namespace os {

namespace {

constexpr size_t kMaxBlockPools = 4;
constexpr size_t kMaxTiersPerPool = 8;

struct BlockPoolSet {
  bool ready{false};
  size_t tier_count{0};
  size_t tier_block_bytes[kMaxTiersPerPool]{};
  TX_BLOCK_POOL tiers[kMaxTiersPerPool]{};
};

BlockPoolSet s_pools[kMaxBlockPools]{};
size_t s_pool_count{0};

void LogTxFail(char const* where, UINT status) {
  std::printf("fw::os: %s failed, tx status=0x%x\n", where, static_cast<unsigned>(status));
}

}  // namespace

bool CreateBlockPool(BlockPoolDesc const& desc, BlockPoolId* out_id) {
  FW_ASSERT(out_id != nullptr);
  FW_ASSERT(desc.tiers != nullptr);
  FW_ASSERT(desc.tier_count > 0 && desc.tier_count <= kMaxTiersPerPool);
  FW_ASSERT(s_pool_count < kMaxBlockPools);

  BlockPoolId const id = static_cast<BlockPoolId>(s_pool_count);
  BlockPoolSet& set = s_pools[id];

  FW_ASSERT(!set.ready);

  for (size_t i = 0; i < desc.tier_count; ++i) {
    BlockTierDesc const& tier = desc.tiers[i];
    set.tier_block_bytes[i] = tier.block_count > 0 ? tier.block_bytes : 0U;

    if (tier.block_count == 0) {
      continue;
    }

    FW_ASSERT(tier.block_bytes > 0);
    FW_ASSERT(tier.storage != nullptr && tier.storage_bytes >= tier.block_count * tier.block_bytes);
    FW_ASSERT(tier.name != nullptr);

    UINT const status = tx_block_pool_create(
        &set.tiers[i], const_cast<char*>(tier.name), static_cast<ULONG>(tier.block_bytes),
        tier.storage, static_cast<ULONG>(tier.storage_bytes));
    if (status != TX_SUCCESS) {
      LogTxFail(tier.name, status);
      return false;
    }
  }

  set.tier_count = desc.tier_count;
  set.ready = true;
  *out_id = id;
  ++s_pool_count;
  return true;
}

void* AllocBlock(BlockPoolId pool_id, uint8_t tier, size_t* out_block_bytes) {
  FW_ASSERT(out_block_bytes != nullptr);
  FW_ASSERT(pool_id < s_pool_count);
  BlockPoolSet& set = s_pools[pool_id];
  FW_ASSERT(set.ready);
  FW_ASSERT(static_cast<size_t>(tier) < set.tier_count);
  FW_ASSERT(set.tier_block_bytes[tier] > 0);

  void* block = nullptr;
  UINT const status = tx_block_allocate(&set.tiers[tier], &block, TX_NO_WAIT);
  FW_ASSERT(status == TX_SUCCESS && block != nullptr);
  *out_block_bytes = set.tier_block_bytes[tier];
  return block;
}

void ReleaseBlock(void* block_base) {
  FW_ASSERT(block_base != nullptr);
  UINT const status = tx_block_release(block_base);
  FW_ASSERT(status == TX_SUCCESS);
}

}  // namespace os
}  // namespace fw