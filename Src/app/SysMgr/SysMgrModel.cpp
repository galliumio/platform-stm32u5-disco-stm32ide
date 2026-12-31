/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "SysMgrModel.h"

#include "fw_active.h"
#include "SysMgr.h"

SysMgrModel::SysMgrModel(fw::Hsmn hsmn, fw::Active* container)
    : Model(hsmn, container),
      state_timer_(SysMgr::evt::StateTimer, this),
      idle_cnt_timer_(SysMgr::evt::IdleCntTimer, this) {}
