/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Temporary harness: posts SysMgr Start/Stop only; does not receive Cfms.
 * Sleep times are hardcoded for bring-up (not Req::kTimeoutMs). A test active
 * will drive this later.
 ******************************************************************************/

#include "test_thread.h"

#include "app_hsmn.h"
#include "fw.h"
#include "fw_os_port.h"
#include "fw_span.h"
#include "SysMgrInterface.h"

#include <array>
#include <cstdio>

using namespace fw;

namespace {

constexpr uint32_t kTestWaitMs = app::SysMgrStartReq::kTimeoutMs;
constexpr uint32_t kBootDelayMs = 200U;
constexpr uint32_t kWaitAfterStartMs = 2U * kTestWaitMs;
constexpr uint32_t kSecondStopGapMs = 1000U;
constexpr uint32_t kWaitAfterSecondStopMs =
    (kTestWaitMs > kSecondStopGapMs ? (kTestWaitMs - kSecondStopGapMs) : 0U) + kTestWaitMs;

alignas(8) std::array<uint8_t, 2048U> g_test_thread_stack{};
alignas(8) os::ThreadControl g_test_thread_control{};

void PostStartReq() {
  std::printf("** test thread: post SysMgrStartReq **\n");
  Fw::Send(new app::SysMgrStartReq(), app::kSysMgr);
}

void PostStopReq() {
  std::printf("** test thread: post SysMgrStopReq **\n");
  Fw::Send(new app::SysMgrStopReq(), app::kSysMgr);
}

void TestThreadEntry(void* /*arg*/) {
  os::ThreadSleepMs(kBootDelayMs);

  for (;;) {
    PostStartReq();
    os::ThreadSleepMs(kWaitAfterStartMs);
    PostStopReq();
    os::ThreadSleepMs(kSecondStopGapMs);
    PostStopReq();
    os::ThreadSleepMs(kWaitAfterSecondStopMs);
  }
}

}  // namespace

bool TestThreadStart() {
  os::ThreadHandle const thread = &g_test_thread_control;

  os::ThreadParams tp{};
  tp.name_ = "test thread";
  tp.stack_ = MakeSpan(g_test_thread_stack);
  tp.fw_priority_ = app::kPrioTestThread;
  tp.entry_ = &TestThreadEntry;
  tp.arg_ = nullptr;

  if (!os::ThreadStart(thread, tp)) {
    std::printf("TestThreadStart: ThreadStart failed\n");
    return false;
  }
  return true;
}
