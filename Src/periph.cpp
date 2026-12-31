/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "periph.h"

#include "fw_os_port.h"
#include "main.h"

namespace {

volatile uint32_t g_idle_cnt = 0;

}  // namespace

extern "C" void IdleCntInc() {
  g_idle_cnt = g_idle_cnt + 1U;
}

uint32_t GetIdleCnt() {
  fw::os::CritStat crit{};
  fw::os::CritEntry(&crit);
  uint32_t const cnt = g_idle_cnt;
  g_idle_cnt = 0;
  fw::os::CritExit(crit);
  return cnt;
}

namespace app {

namespace {

// Discovery LED1 (PH.7) and LED2 (PH.6), active low, idle high.
void SetupDiscoveryLeds() {
  GPIO_InitTypeDef gpio_init{};
  __HAL_RCC_GPIOH_CLK_ENABLE();
  HAL_GPIO_WritePin(GPIOH, LED2_Pin | LED1_Pin, GPIO_PIN_SET);
  gpio_init.Pin = LED2_Pin | LED1_Pin;
  gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
  gpio_init.Pull = GPIO_NOPULL;
  gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOH, &gpio_init);
}

}  // namespace

// Shared peripheral and pin budget (extend when new drivers land).
//
// USART1 (ST-LINK VCP) — PA.9 TX, PA.10 RX (pins in HAL_UART_MspInit).
//   TX GPDMA1 channel 6, GPDMA1_REQUEST_USART1_TX (UartAct wires this).
//   RX GPDMA1 channel 7, GPDMA1_REQUEST_USART1_RX (UartAct wires this).
//
// LED1 — PH.7
// LED2 — PH.6
void Periph::SetupNormal() {
  __HAL_RCC_GPDMA1_CLK_ENABLE();
  SetupDiscoveryLeds();
}

void Periph::SetupLowPower() {
  // TBD.
}

void Periph::Reset() {
  HAL_GPIO_WritePin(GPIOH, LED2_Pin | LED1_Pin, GPIO_PIN_SET);
  __HAL_RCC_GPDMA1_CLK_DISABLE();
}

}  // namespace app