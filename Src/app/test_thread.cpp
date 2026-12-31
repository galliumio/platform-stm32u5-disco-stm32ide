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
#include "fw_evt_pool.h"
#include "fw_span.h"
#include "SysMgrInterface.h"

#include <array>
#include <cstdio>

namespace {

constexpr fw::Hsmn kTargetHsmn = app::kSysMgr;
constexpr uint32_t kTestWaitMs = app::SysMgrStartReq::kTimeoutMs;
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
  std::printf("** test thread: post SysMgrStartReq **\n");
  PostReq(new app::SysMgrStartReq());
}

void PostStopReq() {
  std::printf("** test thread: post SysMgrStopReq **\n");
  PostReq(new app::SysMgrStopReq());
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
