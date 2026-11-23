/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "SimpleActModel.h"

#include "fw_active.h"
#include "SimpleAct.h"

SimpleActModel::SimpleActModel(fw::Hsmn hsmn, fw::Active* container)
    : Model(hsmn, container), test_timer_(SimpleAct::evt::TestTimer, this) {}
