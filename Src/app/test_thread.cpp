/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Temporary harness loop for SimpleAct start/stop and defer/recall.
 ******************************************************************************/

#include "test_thread.h"

#include "SimpleAct.h"
#include "SimpleActInterface.h"
#include "app_hsmn.h"
#include "fw.h"
#include "fw_os_port.h"
#include "fw_evt_pool.h"
#include "fw_span.h"

#include <array>
#include <cstdio>

namespace {

constexpr uint32_t kTestWaitMs = SimpleAct::kTestTimerMs;
constexpr uint32_t kWaitAfterStartMs = 2 * kTestWaitMs;
constexpr uint32_t kSecondStopGapMs = 1000U;
constexpr uint32_t kWaitAfterSecondStopMs =
    (kTestWaitMs - kSecondStopGapMs) + kTestWaitMs;

alignas(8) std::array<uint8_t, 2048U> g_test_thread_stack{};
alignas(8) fw::os::ThreadControl g_test_thread_control{};

void PostReqToSimpleAct(fw::Evt* evt) {
  evt->set_to(app::kSimpleAct);
  fw::evt_pool::SetDynamic(evt);
  fw::Fw::Post(evt);
}

void PostStartReq() {
  std::printf("** test thread: post SimpleActStartReq **\n");
  PostReqToSimpleAct(new app::SimpleActStartReq());
}

void PostStopReq() {
  std::printf("** test thread: post SimpleActStopReq **\n");
  PostReqToSimpleAct(new app::SimpleActStopReq());
}

void TestThreadEntry(void* /*arg*/) {
  fw::os::ThreadSleepMs(kTestWaitMs);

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