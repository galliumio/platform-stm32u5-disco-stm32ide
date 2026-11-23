/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * ThreadX port for fw_os_port.h (app-owned stack and queue spans).
 ******************************************************************************/

#include "fw_os_port.h"

#include "fw_assert.h"

#include "tx_api.h"

extern "C" {
#include "tx_initialize.h"
}

#include <cstdio>

namespace fw {
namespace os {

namespace {

static_assert(kMaxStaticActiveStackBytes >= TX_MINIMUM_STACK,
              "kMaxStaticActiveStackBytes must meet TX_MINIMUM_STACK");
static_assert(sizeof(ULONG) == sizeof(QueueRingWord), "QueueRingWord must match ThreadX ULONG");
static_assert(TX_TIMER_TICKS_PER_SECOND == kOsTicksPerSec,
              "kOsTicksPerSec must match TX_TIMER_TICKS_PER_SECOND");

/**
 * @brief Maps framework wait constants to ThreadX queue wait options.
 * @param wait_ticks Zero, kWaitForever, or a tick limit.
 * @return ThreadX ULONG wait argument.
 */
ULONG ToTxWait(uint32_t wait_ticks) {
  if (wait_ticks == 0) {
    return TX_NO_WAIT;
  }
  if (wait_ticks == kWaitForever) {
    return TX_WAIT_FOREVER;
  }
  return static_cast<ULONG>(wait_ticks);
}

/**
 * @brief Clamps Gallium priority into the ThreadX priority range.
 * @param fw_priority Gallium priority where zero is highest.
 * @return ThreadX priority passed to tx_thread_create.
 */
UINT ToTxPriority(uint8_t fw_priority) {
  if (fw_priority >= TX_MAX_PRIORITIES) {
    return TX_MAX_PRIORITIES - 1U;
  }
  return static_cast<UINT>(fw_priority);
}

// ThreadX entry for fw::Active.
void ActiveThreadEntry(ULONG arg) {
  auto* params = reinterpret_cast<ActiveParams*>(arg);
  FW_ASSERT(params != nullptr && params->entry_ != nullptr && params->active_ != nullptr);
  params->entry_(params->active_);
}

// ThreadX entry for free-standing worker.
void WorkerThreadEntry(ULONG arg) {
  auto* params = reinterpret_cast<ThreadParams*>(arg);
  FW_ASSERT(params != nullptr && params->entry_ != nullptr);
  params->entry_(params->arg_);
}

// Logs ThreadX API failure during bring-up.
void LogTxFail(char const* where, UINT status) {
  std::printf("fw::os: %s failed, tx status=0x%x\n", where, static_cast<unsigned>(status));
}

/**
 * @brief Clears QueueControl after failed create or after failed ActiveStart.
 * @param queue Embedded queue control from QueueCreate.
 */
void QueueReset(QueueHandle queue) {
  FW_ASSERT(queue != nullptr);
  if (queue->created_) {
    UINT status = tx_queue_delete(&queue->queue_);
    if (status != TX_SUCCESS) {
      LogTxFail("tx_queue_delete", status);
    }
  }
  queue->queue_ = TX_QUEUE{};
  queue->storage_ = nullptr;
  queue->depth_ = 0;
  queue->created_ = false;
}

/**
 * @brief Clears ActiveControl after failed thread create before ThreadCreated_ is set.
 * @param active Embedded active control.
 * @note Resets bound queue via queue_ when set. Does not terminate a running thread.
 */
void ActiveReset(ActiveHandle active) {
  FW_ASSERT(active != nullptr);
  FW_ASSERT(!active->ThreadCreated_);
  if (active->queue_ != nullptr) {
    QueueReset(active->queue_);
  }
  active->thread_ = TX_THREAD{};
  active->stack_ = nullptr;
  active->stack_size_ = 0;
  active->queue_ = nullptr;
  active->params_ = ActiveParams{};
  active->ThreadCreated_ = false;
}

/**
 * @brief Clears ThreadControl after failed ThreadStart.
 * @param control Embedded worker control.
 * @note Thread was not started. Retry ThreadStart on the same control is safe.
 */
void ThreadReset(ThreadHandle control) {
  FW_ASSERT(control != nullptr);
  FW_ASSERT(!control->ThreadCreated_);
  control->thread_ = TX_THREAD{};
  control->stack_ = nullptr;
  control->stack_size_ = 0;
  control->params_ = ThreadParams{};
  control->ThreadCreated_ = false;
}

}  // namespace

bool KernelInitialize() {
  _tx_initialize_kernel_setup();
  return true;
}

bool KernelStart() {
  tx_kernel_enter();
  return false;
}

void ThreadSleep(uint32_t ticks) {
  if (ticks == 0) {
    return;
  }
  UINT status = tx_thread_sleep(static_cast<ULONG>(ticks));
  FW_ASSERT(status == TX_SUCCESS);
}

// IRQ mask enter/exit (ThreadX TX_DISABLE semantics).
// Nested CritEntry/CritExit pairs are allowed.
void CritEntry(CritStat* saved) {
  FW_ASSERT(saved != nullptr);
#ifdef TX_DISABLE_INLINE
  *saved = _tx_thread_interrupt_disable();
#else
  *saved = __disable_interrupts();
#endif
}

void CritExit(CritStat saved) {
#ifdef TX_DISABLE_INLINE
  _tx_thread_interrupt_restore(static_cast<UINT>(saved));
#else
  __restore_interrupt(static_cast<UINT>(saved));
#endif
}

bool ThreadStart(ThreadHandle control, ThreadParams const& params) {
  FW_ASSERT(control != nullptr);
  FW_ASSERT(params.entry_ != nullptr);
  FW_ASSERT(!control->ThreadCreated_);

  const uint32_t stack_size = static_cast<uint32_t>(params.stack_.size());
  if (params.stack_.data() == nullptr || stack_size < TX_MINIMUM_STACK ||
      stack_size > kMaxFreeThreadStackBytes) {
    std::printf("fw::os: ThreadStart stack size %lu (min %u max %lu)\n",
                static_cast<unsigned long>(stack_size), static_cast<unsigned>(TX_MINIMUM_STACK),
                static_cast<unsigned long>(kMaxFreeThreadStackBytes));
    return false;
  }

  if ((stack_size & 7U) != 0U) {
    std::printf("fw::os: ThreadStart stack size %lu must be 8-byte aligned\n",
                static_cast<unsigned long>(stack_size));
    return false;
  }

  control->params_ = params;
  control->stack_ = params.stack_.data();
  control->stack_size_ = stack_size;

  UINT priority = ToTxPriority(params.fw_priority_);

  UINT status = tx_thread_create(
      &control->thread_, const_cast<char*>(params.name_), WorkerThreadEntry,
      reinterpret_cast<ULONG>(&control->params_), control->stack_, control->stack_size_, priority,
      priority, TX_NO_TIME_SLICE, TX_AUTO_START);
  if (status != TX_SUCCESS) {
    LogTxFail("tx_thread_create", status);
    ThreadReset(control);
    return false;
  }

  control->ThreadCreated_ = true;
  return true;
}

bool QueueCreate(QueueHandle control, QueueParams const& params) {
  FW_ASSERT(control != nullptr);
  FW_ASSERT(!control->created_);

  const uint16_t depth = static_cast<uint16_t>(params.queue_mem_.size());
  if (params.queue_mem_.data() == nullptr || depth == 0 ||
      depth > kMaxStaticActiveQueueDepth) {
    std::printf("fw::os: QueueCreate bad depth %u (max %u)\n", depth,
                static_cast<unsigned>(kMaxStaticActiveQueueDepth));
    return false;
  }

  UINT status = tx_queue_create(&control->queue_, const_cast<char*>(params.name_), TX_1_ULONG,
                                params.queue_mem_.data(),
                                static_cast<ULONG>(depth * sizeof(ULONG)));
  if (status != TX_SUCCESS) {
    LogTxFail("tx_queue_create", status);
    QueueReset(control);
    return false;
  }

  control->storage_ = params.queue_mem_.data();
  control->depth_ = depth;
  control->created_ = true;
  return true;
}

QueueHandle ActiveQueue(ActiveHandle active) {
  FW_ASSERT(active != nullptr);
  return active->queue_;
}

bool ActiveStart(ActiveHandle control, ActiveParams const& params, QueueHandle queue) {
  FW_ASSERT(control != nullptr && queue != nullptr);
  FW_ASSERT(queue->created_);
  FW_ASSERT(!control->ThreadCreated_);

  const uint32_t stack_size = static_cast<uint32_t>(params.stack_.size());
  if (params.stack_.data() == nullptr || stack_size < TX_MINIMUM_STACK ||
      stack_size > kMaxStaticActiveStackBytes) {
    std::printf("fw::os: ActiveStart stack size %lu (min %u max %lu)\n",
                static_cast<unsigned long>(stack_size), static_cast<unsigned>(TX_MINIMUM_STACK),
                static_cast<unsigned long>(kMaxStaticActiveStackBytes));
    QueueReset(queue);
    return false;
  }

  if ((stack_size & 7U) != 0U) {
    std::printf("fw::os: ActiveStart stack size %lu must be 8-byte aligned\n",
                static_cast<unsigned long>(stack_size));
    QueueReset(queue);
    return false;
  }

  control->params_ = params;
  control->stack_ = params.stack_.data();
  control->stack_size_ = stack_size;
  control->queue_ = queue;

  UINT priority = ToTxPriority(params.fw_priority_);

  UINT status = tx_thread_create(
      &control->thread_, const_cast<char*>(params.name_), ActiveThreadEntry,
      reinterpret_cast<ULONG>(&control->params_), control->stack_, control->stack_size_, priority,
      priority, TX_NO_TIME_SLICE, TX_AUTO_START);
  if (status != TX_SUCCESS) {
    LogTxFail("tx_thread_create", status);
    ActiveReset(control);
    return false;
  }

  control->ThreadCreated_ = true;
  return true;
}

bool QueueSend(QueueHandle queue, Evt* evt, uint32_t wait_ticks) {
  FW_ASSERT(queue != nullptr && queue->created_);
  FW_ASSERT(evt != nullptr);
  ULONG msg = static_cast<ULONG>(reinterpret_cast<uintptr_t>(evt));
  return tx_queue_send(&queue->queue_, &msg, ToTxWait(wait_ticks)) == TX_SUCCESS;
}

bool QueueSendFront(QueueHandle queue, Evt* evt, uint32_t wait_ticks) {
  FW_ASSERT(queue != nullptr && queue->created_);
  FW_ASSERT(evt != nullptr);
  ULONG msg = static_cast<ULONG>(reinterpret_cast<uintptr_t>(evt));
  return tx_queue_front_send(&queue->queue_, &msg, ToTxWait(wait_ticks)) == TX_SUCCESS;
}

bool QueueReceive(QueueHandle queue, Evt** evt, uint32_t wait_ticks) {
  FW_ASSERT(queue != nullptr && queue->created_);
  FW_ASSERT(evt != nullptr);
  ULONG msg = 0;
  UINT status = tx_queue_receive(&queue->queue_, &msg, ToTxWait(wait_ticks));
  if (status == TX_SUCCESS) {
    *evt = reinterpret_cast<Evt*>(static_cast<uintptr_t>(msg));
    return true;
  }
  *evt = nullptr;
  return false;
}

}  // namespace os
}  // namespace fw
