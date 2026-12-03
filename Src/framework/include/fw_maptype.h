/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_MAPTYPE_H
#define FW_MAPTYPE_H

#include "fw_def.h"
#include "fw_kv.h"
#include "fw_map.h"

namespace fw {

class Region;

using HsmnReg = KeyValue<Hsmn, Region*>;
using HsmnRegMap = Map<Hsmn, Region*>;

}  // namespace fw

#endif  // FW_MAPTYPE_H