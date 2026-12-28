/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Power-of-two ring buffer for byte streams (UART/Console). Thread-safe via
 * fw::os critical sections.
 ******************************************************************************/

#ifndef FW_PIPE_H
#define FW_PIPE_H

#include "fw_assert.h"
#include "fw_macro.h"

namespace fw {

/**
 * @brief Power-of-two ring buffer with one sacrificed slot for empty vs full.
 * @tparam Type Element type stored in the ring (for example uint8_t).
 * @note Public mutators and counted queries use FW_CRIT unless the name ends in
 *       NoCrit.
 */
template <class Type>
class Pipe {
 public:
  /**
   * @brief Attaches caller-owned storage and capacity 2^order.
   * @param stor Backing array of at least 2^order elements.
   * @param order Log2 of capacity. Must be greater than 0 and less than 32.
   */
  Pipe(Type stor[], uint8_t order)
      : stor_(stor),
        mask_(BIT_MASK_OF_SIZE(order)),
        write_index_(0),
        read_index_(0),
        truncated_(false) {
    // mask_ + 1 arithmetic assumes order is less than 32.
    FW_ASSERT(stor != nullptr && (order > 0) && (order < 32));
  }
  virtual ~Pipe() {}

  Pipe(Pipe const&) = delete;
  Pipe& operator=(Pipe const&) = delete;

  /** @brief Clears indices and the truncated flag under a critical section. */
  void Reset() {
    FW_CRIT_ENTRY();
    write_index_ = 0;
    read_index_ = 0;
    truncated_ = false;
    FW_CRIT_EXIT();
  }

  /** @brief Returns whether the last rejected bulk Write set truncated_. */
  bool is_truncated() const { return truncated_; }

  /** @brief Returns the logical next-write index. */
  uint32_t write_index() const { return write_index_; }

  /** @brief Returns the logical next-read index. */
  uint32_t read_index() const { return read_index_; }

  /** @brief Returns the used element count under a critical section. */
  uint32_t UsedCount() const {
    FW_CRIT_ENTRY();
    uint32_t count = UsedCountNoCrit();
    FW_CRIT_EXIT();
    return count;
  }

  /** @brief Returns the used element count without a critical section. */
  uint32_t UsedCountNoCrit() const {
    return (write_index_ - read_index_) & mask_;
  }

  /** @brief Returns the largest contiguous run of used elements. */
  uint32_t UsedBlockCount() const {
    uint32_t count;
    FW_CRIT_ENTRY();
    count = UsedCountNoCrit();
    if ((read_index_ + count) > (mask_ + 1)) {
      count = mask_ + 1 - read_index_;
    }
    FW_CRIT_EXIT();
    return count;
  }

  /** @brief Returns the free element count under a critical section. */
  uint32_t AvailCount() const {
    FW_CRIT_ENTRY();
    uint32_t count = AvailCountNoCrit();
    FW_CRIT_EXIT();
    return count;
  }

  /**
   * @brief Returns the free element count without a critical section.
   * @note Empty when read_index equals write_index, so at most mask_ elements fit.
   */
  uint32_t AvailCountNoCrit() const {
    return (read_index_ - write_index_ - 1) & mask_;
  }

  /** @brief Returns the largest contiguous run of free elements. */
  uint32_t AvailBlockCount() const {
    uint32_t count;
    FW_CRIT_ENTRY();
    count = AvailCountNoCrit();
    if ((write_index_ + count) > (mask_ + 1)) {
      count = mask_ + 1 - write_index_;
    }
    FW_CRIT_EXIT();
    return count;
  }

  /**
   * @brief Returns the forward distance from b to a in index space.
   * @param a End index (for example DMA position).
   * @param b Start index (for example write_index).
   * @note UartIn (L4 port): dma_rx_count = Diff(BufSize() - dma_remain, write_index()). Keep
   *       circular RX plus half and full DMA_RECV as on L4. No extra wrap logic in the commit
   *       path. A lap-edge sample with dma_remain == 0 and write_index() == 0 yields Diff 0.
   *       Half commits before full normally avoid that idle-at-wrap case.
   */
  uint32_t Diff(uint32_t a, uint32_t b) const { return (a - b) & mask_; }

  /**
   * @brief Returns the physical address of the element at a logical index.
   * @param index Logical ring index (masked into storage).
   */
  uint32_t Addr(uint32_t index) const {
    return reinterpret_cast<uint32_t>(&stor_[index & mask_]);
  }

  /** @brief Returns a reference to the element at a logical index. */
  Type& Ref(uint32_t index) { return stor_[index & mask_]; }

  /** @brief Returns the physical address at write_index. */
  uint32_t WriteAddr() { return Addr(write_index_); }

  /** @brief Returns a reference at write_index. */
  Type& WriteRef() { return Ref(write_index_); }

  /** @brief Returns the physical address at read_index. */
  uint32_t ReadAddr() { return Addr(read_index_); }

  /** @brief Returns a reference at read_index. */
  Type& ReadRef() { return Ref(read_index_); }

  /**
   * @brief Returns the address one past the last storage slot.
   * @note Do not read or write through this address.
   */
  uint32_t EndAddr() const {
    return reinterpret_cast<uint32_t>(&stor_[mask_ + 1]);
  }

  /** @brief Returns total physical slot count (2^order). */
  uint32_t BufSize() const { return mask_ + 1; }

  /**
   * @brief Advances write_index by count under a critical section.
   * @param count Element count to add.
   */
  void IncWriteIndex(uint32_t count) {
    FW_CRIT_ENTRY();
    IncIndex(write_index_, count);
    FW_CRIT_EXIT();
  }

  /**
   * @brief Advances read_index by count under a critical section.
   * @param count Element count to add.
   */
  void IncReadIndex(uint32_t count) {
    FW_CRIT_ENTRY();
    IncIndex(read_index_, count);
    FW_CRIT_EXIT();
  }

  /**
   * @brief Advances write_index without a critical section.
   * @param count Element count to add.
   * @note Caller must serialize with other writers and readers.
   */
  void IncWriteIndexNoCrit(uint32_t count) { IncIndex(write_index_, count); }

  /**
   * @brief Advances read_index without a critical section.
   * @param count Element count to add.
   * @note Caller must serialize with other writers and readers.
   */
  void IncReadIndexNoCrit(uint32_t count) { IncIndex(read_index_, count); }

  /**
   * @brief Writes up to count elements from src under a critical section.
   * @param src Source elements. Must not be null.
   * @param count Requested element count.
   * @param status When non-null, set true if the pipe was empty before a successful
   *               write.
   * @return Element count written, or zero if the full request does not fit.
   */
  uint32_t Write(Type const* src, uint32_t count, bool* status = nullptr) {
    FW_CRIT_ENTRY();
    count = WriteNoCrit(src, count, status);
    FW_CRIT_EXIT();
    return count;
  }

  /**
   * @brief Writes up to count elements without a critical section.
   * @param src Source elements. Must not be null.
   * @param count Requested element count.
   * @param status When non-null, set true if the pipe was empty before a successful
   *               write.
   * @return Element count written, or zero if the full request does not fit.
   * @note On overflow sets truncated_ and writes nothing.
   */
  uint32_t WriteNoCrit(Type const* src, uint32_t count, bool* status = nullptr) {
    FW_ASSERT(src != nullptr);
    bool was_empty = IsEmpty();
    if (count > AvailCountNoCrit()) {
      truncated_ = true;
      count = 0;
    } else {
      truncated_ = false;
      if ((write_index_ + count) <= (mask_ + 1)) {
        WriteBlock(src, count);
      } else {
        uint32_t partial = mask_ + 1 - write_index_;
        WriteBlock(src, partial);
        WriteBlock(src + partial, count - partial);
      }
    }
    if (status != nullptr) {
      *status = (count != 0) && was_empty;
    }
    return count;
  }

  /**
   * @brief Writes one element without a critical section.
   * @return False when no space remains (truncated_ is unchanged).
   */
  bool WriteNoCrit(Type const& s) {
    if (AvailCountNoCrit() == 0) {
      return false;
    }
    stor_[write_index_] = s;
    IncIndex(write_index_, 1);
    return true;
  }

  /**
   * @brief Reads up to count elements into dest under a critical section.
   * @param dest Destination buffer. Must not be null.
   * @param count Requested element count (clamped to used count).
   * @param status When non-null, set true if this read emptied the pipe.
   * @return Actual element count read.
   */
  uint32_t Read(Type* dest, uint32_t count, bool* status = nullptr) {
    FW_CRIT_ENTRY();
    count = ReadNoCrit(dest, count, status);
    FW_CRIT_EXIT();
    return count;
  }

  /**
   * @brief Reads up to count elements without a critical section.
   * @param dest Destination buffer. Must not be null.
   * @param count Requested element count (clamped to used count).
   * @param status When non-null, set true if this read emptied the pipe.
   * @return Actual element count read.
   */
  uint32_t ReadNoCrit(Type* dest, uint32_t count, bool* status = nullptr) {
    FW_ASSERT(dest != nullptr);
    uint32_t used = UsedCountNoCrit();
    count = LESS(count, used);
    if ((read_index_ + count) <= (mask_ + 1)) {
      ReadBlock(dest, count);
    } else {
      uint32_t partial = mask_ + 1 - read_index_;
      ReadBlock(dest, partial);
      ReadBlock(dest + partial, count - partial);
    }
    if (status != nullptr) {
      *status = (count != 0) && IsEmpty();
    }
    return count;
  }

  /**
   * @brief Reads one element without a critical section.
   * @return False when the pipe is empty.
   */
  bool ReadNoCrit(Type& d) {
    if (IsEmpty()) {
      return false;
    }
    d = stor_[read_index_];
    IncIndex(read_index_, 1);
    return true;
  }

  /**
   * @brief Invokes op on each contiguous span from a logical start index.
   * @param op Receives byte address and byte length per span.
   * @param start_index Logical ring index where the span begins (masked into storage).
   * @param count Element count from start_index (not bytes).
   * @note UartOut TX (D-cache clean before DMA):
   *       `fifo.CacheOp(UartOut::CleanCache, fifo.read_index(), len);`
   *       UartIn RX (invalidate after DMA commit, before IncWriteIndex):
   *       `fifo.CacheOpNoCrit(UartIn::CleanInvalidateCache, fifo.write_index(),
   *       dma_rx_count);`
   *       H743 UartIn still omits write_index until fixed (gallium-uart-rx-dcache.md).
   */
  void CacheOp(void (*op)(uint32_t addr, uint32_t len), uint32_t start_index,
               uint32_t count) {
    FW_CRIT_ENTRY();
    CacheOpNoCrit(op, start_index, count);
    FW_CRIT_EXIT();
  }

  /**
   * @brief Same as CacheOp without a critical section.
   * @param op Receives byte address and byte length per span.
   * @param start_index Logical ring index where the span begins (masked into storage).
   * @param count Element count from start_index (not bytes).
   * @note See CacheOp for UartOut and UartIn call examples. Use from UartIn DMA_RECV only
   *       when write_index is updated only in that path.
   */
  void CacheOpNoCrit(void (*op)(uint32_t addr, uint32_t len), uint32_t start_index,
                     uint32_t count) {
    start_index &= mask_;
    if ((start_index + count) <= (mask_ + 1)) {
      op(Addr(start_index), count * sizeof(Type));
    } else {
      uint32_t partial = mask_ + 1 - start_index;
      op(Addr(start_index), partial * sizeof(Type));
      op(Addr(0), (count - partial) * sizeof(Type));
    }
  }

  /**
   * @brief Removes the element at index by shifting under a critical section.
   * @param index Logical index in the used range.
   */
  void Delete(uint32_t index) {
    FW_CRIT_ENTRY();
    DeleteNoCrit(index);
    FW_CRIT_EXIT();
  }

  /**
   * @brief Removes the element at index by shifting without a critical section.
   * @param index Logical index in the used range.
   * @note May move the slot at write_index for scratch-then-commit callers.
   */
  void DeleteNoCrit(uint32_t index) {
    uint32_t offset = Diff(index, read_index_);
    uint32_t used = UsedCountNoCrit();
    FW_ASSERT(offset < used);
    uint32_t next_index = index;
    if (offset <= (used >> 1)) {
      for (uint32_t i = offset; i > 0; i--) {
        DecIndex(next_index, 1);
        stor_[index] = stor_[next_index];
        index = next_index;
      }
      IncIndex(read_index_, 1);
    } else {
      for (uint32_t i = offset; i < used; i++) {
        IncIndex(next_index, 1);
        stor_[index] = stor_[next_index];
        index = next_index;
      }
      DecIndex(write_index_, 1);
    }
  }

  /**
   * @brief Finds the first used entry equal to e.
   * @param e Value to compare with operator==.
   * @param index When non-null, receives the logical index on success.
   * @return True when a match exists.
   * @note Not synchronized. Call only when concurrent mutation is excluded.
   */
  bool Find(Type const& e, uint32_t* index = nullptr) {
    uint32_t curr_index = read_index_;
    while (curr_index != write_index_) {
      if (stor_[curr_index] == e) {
        if (index != nullptr) {
          *index = curr_index;
        }
        return true;
      }
      IncIndex(curr_index, 1);
    }
    return false;
  }

 protected:
  /**
   * @brief Copies into storage at write_index and advances write_index.
   * @param src Source span. Must not be null.
   * @param count May be zero. Must fit in one segment at write_index.
   */
  void WriteBlock(Type const* src, uint32_t count) {
    FW_ASSERT(src != nullptr && ((write_index_ + count) <= (mask_ + 1)));
    for (uint32_t i = 0; i < count; i++) {
      stor_[write_index_ + i] = src[i];
    }
    IncIndex(write_index_, count);
  }

  /**
   * @brief Copies from read_index into dest and advances read_index.
   * @param dest Destination span. Must not be null.
   * @param count May be zero. Must fit in one segment at read_index.
   */
  void ReadBlock(Type* dest, uint32_t count) {
    FW_ASSERT(dest != nullptr && ((read_index_ + count) <= (mask_ + 1)));
    for (uint32_t i = 0; i < count; i++) {
      dest[i] = stor_[read_index_ + i];
    }
    IncIndex(read_index_, count);
  }

  /** @brief Advances index by count with wrap at BufSize. */
  void IncIndex(uint32_t& index, uint32_t count) {
    index = (index + count) & mask_;
  }

  /** @brief Moves index backward by count with wrap at BufSize. */
  void DecIndex(uint32_t& index, uint32_t count) {
    index = (index - count) & mask_;
  }

  /** @brief Reports whether read_index equals write_index. */
  bool IsEmpty() const { return read_index_ == write_index_; }

  Type* stor_;
  uint32_t mask_;
  uint32_t write_index_;
  uint32_t read_index_;
  bool truncated_;
};

/** @brief Pipe<uint8_t> alias for UART and Console byte streams. */
using Fifo = Pipe<uint8_t>;

}  // namespace fw

#endif  // FW_PIPE_H