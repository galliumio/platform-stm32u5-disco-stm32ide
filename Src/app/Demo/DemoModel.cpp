/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "DemoModel.h"

#include "Demo.h"

DemoModel::DemoModel(fw::Hsmn hsmn, fw::Active* container, fw::Hsmn peer_hsmn, bool kickoff_ping)
    : Model(hsmn, container),
      ping_pause_timer_(Demo::evt::PingPauseTimer, this),
      peer_hsmn_(peer_hsmn),
      kickoff_ping_(kickoff_ping) {}
