/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "CompositeActModel.h"

#include "fw_active.h"
#include "fw_region_array.h"
#include "CompositeAct.h"

CompositeActModel::CompositeActModel(fw::Hsmn hsmn, fw::Active* container)
    : Model(hsmn, container),
      state_timer_(CompositeAct::evt::StateTimer, this),
      regions_{fw::MakeRegionArray<CompositeReg, kRegionCount>(container)} {}