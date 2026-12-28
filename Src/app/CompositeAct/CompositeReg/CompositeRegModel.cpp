/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "CompositeRegModel.h"

#include "fw_active.h"
#include "CompositeReg.h"

CompositeRegModel::CompositeRegModel(fw::Hsmn hsmn, fw::Active* container)
    : Model(hsmn, container), test_timer_(CompositeReg::evt::TestTimer, this) {}
