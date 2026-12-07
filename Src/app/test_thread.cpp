/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Temporary harness: posts Start/Stop only; does not receive Cfms. Sleep times are
 * hardcoded for bring-up (not Req::kTimeoutMs). A test active will drive this later.
 ******************************************************************************/

#include "test_thread.h"

#include "app_config.h"
#include "app_hsmn.h"
#include "fw.h"
#include "fw_os_port.h"
#include "fw_evt_pool.h"
#include "fw_span.h"

#if APP_ENABLE_COMPOSITE_ACT
#include "CompositeAct.h"
#include "CompositeActInterface.h"
#elif APP_ENABLE_SIMPLE_ACT
#include "SimpleAct.h"
#include "SimpleActInterface.h"
#endif

#include <array>
#include <cstdio>

namespace {

#if APP_ENABLE_COMPOSITE_ACT
constexpr fw::Hsmn kTargetHsmn = app::kCompositeAct;
constexpr uint32_t kTestWaitMs = 1000U;
#elif APP_ENABLE_SIMPLE_ACT
constexpr fw::Hsmn kTargetHsmn = app::kSimpleAct;
constexpr uint32_t kTestWaitMs = SimpleAct::kTestTimerMs;
#else
#error test_thread requires APP_ENABLE_COMPOSITE_ACT or APP_ENABLE_SIMPLE_ACT
#endif

constexpr uint32_t kBootDelayMs = 200U;
constexpr uint32_t kWaitAfterStartMs = 2U * kTestWaitMs;
constexpr uint32_t kSecondStopGapMs = 1000U;
constexpr uint32_t kWaitAfterSecondStopMs =
    (kTestWaitMs > kSecondStopGapMs ? (kTestWaitMs - kSecondStopGapMs) : 0U) + kTestWaitMs;

alignas(8) std::array<uint8_t, 2048U> g_test_thread_stack{};
alignas(8) fw::os::ThreadControl g_test_thread_control{};

void PostReq(fw::Evt* evt) {
  evt->set_to(kTargetHsmn);
  fw::evt_pool::SetDynamic(evt);
  fw::Fw::Post(evt);
}

void PostStartReq() {
#if APP_ENABLE_COMPOSITE_ACT
  std::printf("** test thread: post CompositeActStartReq **\n");
  PostReq(new app::CompositeActStartReq());
#else
  std::printf("** test thread: post SimpleActStartReq **\n");
  PostReq(new app::SimpleActStartReq());
#endif
}

void PostStopReq() {
#if APP_ENABLE_COMPOSITE_ACT
  std::printf("** test thread: post CompositeActStopReq **\n");
  PostReq(new app::CompositeActStopReq());
#else
  std::printf("** test thread: post SimpleActStopReq **\n");
  PostReq(new app::SimpleActStopReq());
#endif
}

void TestThreadEntry(void* /*arg*/) {
  fw::os::ThreadSleepMs(kBootDelayMs);

  for (;;) {
    PostStartReq();
    fw::os::ThreadSleepMs(kWaitAfterStartMs);
    PostStopReq();
    fw::os::ThreadSleepMs(kSecondStopGapMs);
    PostStopReq();
    fw::os::ThreadSleepMs(kWaitAfterSecondStopMs);
  }
}

}  // namespace

bool TestThreadStart() {
  fw::os::ThreadHandle const thread = &g_test_thread_control;

  fw::os::ThreadParams tp{};
  tp.name_ = "test thread";
  tp.stack_ = fw::MakeSpan(g_test_thread_stack);
  tp.fw_priority_ = app::kPrioTestThread;
  tp.entry_ = &TestThreadEntry;
  tp.arg_ = nullptr;

  if (!fw::os::ThreadStart(thread, tp)) {
    std::printf("TestThreadStart: ThreadStart failed\n");
    return false;
  }
  return true;
}