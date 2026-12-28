/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef PERIPH_H
#define PERIPH_H

// Shared board peripherals (LED GPIO, GPDMA clocks, DMA channel budget notes).
// Setup and Reset must run from one context (main today, System active later).
namespace app {

class Periph {
 public:
  static void SetupNormal();
  static void SetupLowPower();
  static void Reset();
};

}  // namespace app

#endif  // PERIPH_H