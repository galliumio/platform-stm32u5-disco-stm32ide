/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * OS tiered block pools: create named pool sets, allocate/release raw blocks.
 * No event vs generic policy — fw_pool / fw_evt_pool own tier layout and headers.
 ******************************************************************************/

#ifndef FW_OS_POOL_H
#define FW_OS_POOL_H

#include <cstddef>
#include <cstdint>

namespace fw {
namespace os {

constexpr uint8_t kInvalidBlockPoolId = 0xFF;
using BlockPoolId = uint8_t;

struct BlockTierDesc {
  size_t block_count{0};
  size_t block_bytes{0};
  void* storage{nullptr};
  size_t storage_bytes{0};
  char const* name{nullptr};
};

struct BlockPoolDesc {
  size_t tier_count{0};
  BlockTierDesc const* tiers{nullptr};
};

/**
 * @brief Creates ThreadX block pools for each tier with block_count > 0.
 * @param desc Tier geometry and caller-owned backing storage per tier.
 * @param out_id Receives an id for AllocBlock and is unchanged on failure.
 * @return False when a non-empty tier cannot be created.
 */
bool CreateBlockPool(BlockPoolDesc const& desc, BlockPoolId* out_id);

/**
 * @brief Allocates one raw block from a tier.
 * @param pool_id Pool set id from CreateBlockPool.
 * @param tier Tier index within that set.
 * @param out_block_bytes Receives the full block size in bytes for this tier on success.
 * @return Pointer to the block base.
 */
void* AllocBlock(BlockPoolId pool_id, uint8_t tier, size_t* out_block_bytes);

/**
 * @brief Returns a block to its tier pool.
 * @param block_base Block base from AllocBlock, not a payload pointer.
 */
void ReleaseBlock(void* block_base);

}  // namespace os
}  // namespace fw

#endif  // FW_OS_POOL_H