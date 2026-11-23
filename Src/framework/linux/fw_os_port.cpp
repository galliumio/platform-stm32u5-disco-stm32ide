/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Host Linux port for fw_os_port.h (pthread). Not in U5 build.
 * Untested. Maintained to mirror framework/threadx for future host builds.
 ******************************************************************************/

#include "fw_os_port.h"

#include "fw_assert.h"
#include "fw_evt.h"

#include <atomic>
#include <cstdio>
#include <deque>
#include <mutex>
#include <new>
#include <pthread.h>
#include <chrono>
#include <condition_variable>
#include <thread>

namespace fw {
namespace os {

namespace {

constexpr size_t kHostMinStackBytes = 512U;

std::atomic<bool> g_scheduler_running{false};
pthread_mutex_t g_kernel_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t g_kernel_cond = PTHREAD_COND_INITIALIZER;

// Blocks workers until Fw::Start releases scheduler.
void WaitForScheduler() {
  while (!g_scheduler_running.load(std::memory_order_acquire)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
}

void* ActiveThreadEntry(void* arg) {
  auto* params = static_cast<ActiveParams*>(arg);
  WaitForScheduler();
  FW_ASSERT(params != nullptr && params->entry_ != nullptr &&
            params->active_ != nullptr);
  params->entry_(params->active_);
  return nullptr;
}

void* WorkerThreadEntry(void* arg) {
  auto* params = static_cast<ThreadParams*>(arg);
  WaitForScheduler();
  FW_ASSERT(params != nullptr && params->entry_ != nullptr);
  params->entry_(params->arg_);
  return nullptr;
}

/**
 * @brief Initializes pthread attributes with optional caller stack.
 * @param stack Stack base or null to use pthread defaults.
 * @param stack_size Stack size in bytes.
 * @param attr Attribute object to initialize.
 * @return attr pointer for chaining into pThreadCreate.
 */
pthread_attr_t* MakePthreadAttr(uint8_t* stack, uint32_t stack_size, pthread_attr_t* attr) {
  pthread_attr_init(attr);
  if (stack != nullptr && stack_size >= kHostMinStackBytes) {
    pthread_attr_setstack(attr, stack, stack_size);
  }
  return attr;
}

/**
 * @brief Clears QueueControl after failed create or after failed ActiveStart.
 * @param queue Embedded queue control from QueueCreate.
 */
void QueueReset(QueueHandle queue) {
  FW_ASSERT(queue != nullptr);
  if (queue->created_) {
    delete queue->impl_;
    queue->impl_ = nullptr;
  }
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
  active->thread_ = pthread_t{};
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
  control->thread_ = pthread_t{};
  control->stack_ = nullptr;
  control->stack_size_ = 0;
  control->params_ = ThreadParams{};
  control->ThreadCreated_ = false;
}

}  // namespace

bool KernelInitialize() {
  g_scheduler_running.store(false, std::memory_order_release);
  return true;
}

bool KernelStart() {
  g_scheduler_running.store(true, std::memory_order_release);
  pthread_mutex_lock(&g_kernel_mutex);
  pthread_cond_wait(&g_kernel_cond, &g_kernel_mutex);
  pthread_mutex_unlock(&g_kernel_mutex);
  return true;
}

void ThreadSleep(uint32_t ticks) {
  if (ticks == 0) {
    return;
  }
  const uint32_t ms = (ticks * 1000U) / kOsTicksPerSec;
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void CritEntry(CritStat* saved) {
  FW_ASSERT(saved != nullptr);
  *saved = 0;
}

void CritExit(CritStat saved) {
  (void)saved;
}

struct QueueImpl {
  std::deque<uintptr_t> msgs_{};
  std::mutex mutex_{};
  std::condition_variable cv_{};
  uint16_t depth_{0};
};

bool ThreadStart(ThreadHandle control, ThreadParams const& params) {
  FW_ASSERT(control != nullptr);
  FW_ASSERT(params.entry_ != nullptr);
  FW_ASSERT(!control->ThreadCreated_);

  const uint32_t stack_size = static_cast<uint32_t>(params.stack_.size());
  if (params.stack_.data() == nullptr || stack_size < kHostMinStackBytes ||
      stack_size > kMaxFreeThreadStackBytes) {
    std::printf("fw::os: ThreadStart stack size %lu (min %zu max %lu)\n",
                static_cast<unsigned long>(stack_size), kHostMinStackBytes,
                static_cast<unsigned long>(kMaxFreeThreadStackBytes));
    return false;
  }

  control->params_ = params;
  control->stack_ = params.stack_.data();
  control->stack_size_ = stack_size;

  pthread_attr_t attr{};
  MakePthreadAttr(control->stack_, control->stack_size_, &attr);
  int const rc = pThreadCreate(&control->thread_, &attr, WorkerThreadEntry, &control->params_);
  pthread_attr_destroy(&attr);
  if (rc != 0) {
    std::printf("fw::os: pThreadCreate failed, rc=%d\n", rc);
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
    return false;
  }

  QueueImpl* impl = new (std::nothrow) QueueImpl{};
  if (impl == nullptr) {
    return false;
  }
  impl->depth_ = depth;
  control->impl_ = impl;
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
  if (params.stack_.data() == nullptr || stack_size < kHostMinStackBytes ||
      stack_size > kMaxStaticActiveStackBytes) {
    QueueReset(queue);
    return false;
  }

  control->params_ = params;
  control->stack_ = params.stack_.data();
  control->stack_size_ = stack_size;
  control->queue_ = queue;

  pthread_attr_t attr{};
  MakePthreadAttr(control->stack_, control->stack_size_, &attr);
  int const rc = pThreadCreate(&control->thread_, &attr, ActiveThreadEntry, &control->params_);
  pthread_attr_destroy(&attr);
  if (rc != 0) {
    std::printf("fw::os: pThreadCreate failed, rc=%d\n", rc);
    ActiveReset(control);
    return false;
  }

  control->ThreadCreated_ = true;
  return true;
}

/**
 * @brief Enqueues an event pointer with optional wait on queue depth.
 * @param queue Host queue implementation.
 * @param evt Event pointer to store.
 * @param front True to push at the head.
 * @param wait_ticks Port wait semantics shared with QueueSend.
 * @return True when the pointer was stored.
 */
static bool QueuePush(QueueHandle queue, Evt* evt, bool front, uint32_t wait_ticks) {
  FW_ASSERT(queue != nullptr && queue->created_ && queue->impl_ != nullptr);
  FW_ASSERT(evt != nullptr);
  QueueImpl* q = queue->impl_;
  std::unique_lock<std::mutex> lock(q->mutex_);
  auto ready = [&]() { return q->msgs_.size() < q->depth_; };
  if (wait_ticks == 0) {
    if (!ready()) {
      return false;
    }
  } else {
    if (wait_ticks == kWaitForever) {
      q->cv_.wait(lock, ready);
    } else {
      const auto timeout =
          std::chrono::milliseconds((wait_ticks * 1000U) / kOsTicksPerSec);
      if (!q->cv_.wait_for(lock, timeout, ready)) {
        return false;
      }
    }
  }
  if (front) {
    q->msgs_.push_front(reinterpret_cast<uintptr_t>(evt));
  } else {
    q->msgs_.push_back(reinterpret_cast<uintptr_t>(evt));
  }
  q->cv_.notify_one();
  return true;
}

bool QueueSend(QueueHandle queue, Evt* evt, uint32_t wait_ticks) {
  return QueuePush(queue, evt, false, wait_ticks);
}

bool QueueSendFront(QueueHandle queue, Evt* evt, uint32_t wait_ticks) {
  return QueuePush(queue, evt, true, wait_ticks);
}

bool QueueReceive(QueueHandle queue, Evt** evt, uint32_t wait_ticks) {
  FW_ASSERT(queue != nullptr && queue->created_ && queue->impl_ != nullptr);
  FW_ASSERT(evt != nullptr);
  QueueImpl* q = queue->impl_;
  std::unique_lock<std::mutex> lock(q->mutex_);
  auto ready = [&]() { return !q->msgs_.empty(); };
  if (wait_ticks == 0) {
    if (!ready()) {
      *evt = nullptr;
      return false;
    }
  } else if (wait_ticks == kWaitForever) {
    q->cv_.wait(lock, ready);
  } else {
    const auto timeout =
        std::chrono::milliseconds((wait_ticks * 1000U) / kOsTicksPerSec);
    if (!q->cv_.wait_for(lock, timeout, ready)) {
      *evt = nullptr;
      return false;
    }
  }
  uintptr_t msg = q->msgs_.front();
  q->msgs_.pop_front();
  q->cv_.notify_one();
  *evt = reinterpret_cast<Evt*>(msg);
  return true;
}

}  // namespace os
}  // namespace fw
