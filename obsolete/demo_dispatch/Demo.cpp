/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "Demo.h"

#include "demo_interface.h"
#include "fw.h"
#include "fw_evt_pool.h"
#include "main.h"

#include <cstdio>

Demo::Demo(char const* name, fw::Hsmn hsmn, uint8_t fw_priority, fw::Hsmn peer_hsmn,
           bool kickoff_ping)
    : Active(name, hsmn, fw_priority, fw::MakeSpan(stack_), fw::MakeSpan(queue_mem_)),
      peer_hsmn_(peer_hsmn),
      ping_pause_timer_(hsmn, app::PingPauseTimer),
      kickoff_ping_(kickoff_ping) {}

void Demo::SetPingLed() {
  // Board LEDs are active-low (RESET means lit).
  if (hsmn() == app::kDemo1) {
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
  } else {
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
  }
}

void Demo::ClearPingLed() {
  if (hsmn() == app::kDemo1) {
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
  } else {
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
  }
}

void Demo::PostPingReq() {
  const fw::Sequence seq = next_ping_seq_++;
  auto* const evt = new app::DemoPingReq(peer_hsmn_, hsmn(), seq);
  fw::evt_pool::SetDynamic(evt);
  std::printf("** %s: DemoPingReq to hsmn %u seq %u **\n", name_,
              static_cast<unsigned>(peer_hsmn_), static_cast<unsigned>(seq));
  fw::Fw::Post(evt);
  pending_ping_seq_ = seq;
}

void Demo::SendPingCfm(fw::Evt const* req) {
  auto* const cfm = new app::DemoPingCfm(req->from(), hsmn(), req->seq());
  fw::evt_pool::SetDynamic(cfm);
  std::printf("** %s: DemoPingCfm to hsmn %u seq %u **\n", name_,
              static_cast<unsigned>(req->from()), static_cast<unsigned>(req->seq()));
  fw::Fw::Post(cfm);
}

void Demo::OnStart() {
  std::printf("** %s: thread running (hsmn %u) **\n", name_, static_cast<unsigned>(hsmn()));
  if (kickoff_ping_) {
    PostPingReq();
  }
}

void Demo::Dispatch(fw::Evt* evt) {
  if (evt->type() == app::PingPauseTimer && evt->to() == hsmn()) {
    if (!ping_pause_timer_.IsCurrent(evt)) {
      std::printf("** %s: stale timer seq %u (current %u) **\n", name_,
                  static_cast<unsigned>(evt->seq()),
                  static_cast<unsigned>(ping_pause_timer_.seq()));
      return;
    }
    std::printf("** %s: ping pause timer (post return Req) **\n", name_);
    PostPingReq();
    return;
  }
  if (evt->type() == app::evt::DemoPingCfm && evt->to() == hsmn()) {
    if (evt->seq() != pending_ping_seq_) {
      std::printf("** %s: DemoPingCfm from hsmn %u seq %u (ignored, pending %u) **\n", name_,
                  static_cast<unsigned>(evt->from()), static_cast<unsigned>(evt->seq()),
                  static_cast<unsigned>(pending_ping_seq_));
      return;
    }
    pending_ping_seq_ = 0;
    std::printf("** %s: DemoPingCfm from hsmn %u seq %u (LED off) **\n", name_,
                static_cast<unsigned>(evt->from()), static_cast<unsigned>(evt->seq()));
    ClearPingLed();
    return;
  }
  if (evt->type() == app::evt::DemoPingReq && evt->to() == hsmn()) {
    std::printf("** %s: DemoPingReq from hsmn %u seq %u (LED on) **\n", name_,
                static_cast<unsigned>(evt->from()), static_cast<unsigned>(evt->seq()));
    SendPingCfm(evt);
    SetPingLed();
    ping_pause_timer_.Start(kPingPauseMs);
    return;
  }
  Active::Dispatch(evt);
}
