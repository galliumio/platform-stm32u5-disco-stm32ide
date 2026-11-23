/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_assert.h"

#include <stdio.h>

extern "C" void fw_on_assert(char const* file, int line) {
  printf("FW ASSERT %s:%d\n", file, line);
  for (;;) {
  }
}
