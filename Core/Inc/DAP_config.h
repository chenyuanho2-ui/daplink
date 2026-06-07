/*
 * Copyright (c) 2013-2021 ARM Limited. All rights reserved.
 * SPDX-License-Identifier: Apache-2.0
 *
 * Project:      CMSIS-DAP Configuration
 * Title:        DAP_config.h CMSIS-DAP Configuration File (for STM32H750XBH6)
 *---------------------------------------------------------------------------*/

#ifndef __DAP_CONFIG_H__
#define __DAP_CONFIG_H__

#include "main.h"                              // STM32H750 HAL header
#include "cmsis_compiler.h"

//******************************************************************************
//  Processor Clock of the Debug Unit
//  Adjust to match SystemCoreClock (set in SystemClock_Config).
//******************************************************************************
#define CPU_CLOCK               SystemCoreClock  ///< CPU clock in Hz (from HAL)

#define IO_PORT_WRITE_CYCLES    2U              ///< I/O Cycles: 2=default

//******************************************************************************
//  Debug Port capabilities
//******************************************************************************
#define DAP_SWD                 1               ///< SWD Mode: 1 = available
#define DAP_JTAG                0               ///< JTAG Mode: 0 = not available (SWD only)
#define DAP_JTAG_DEV_CNT        0U              ///< No JTAG devices
#define DAP_DEFAULT_PORT        1U              ///< Default: 1 = SWD
#define DAP_DEFAULT_SWJ_CLOCK   1000000U        ///< Default SWJ clock (1 MHz)

//******************************************************************************
//  Packet size — Full-Speed Bulk = 64 bytes
//******************************************************************************
#define DAP_PACKET_SIZE         64U             ///< USB Bulk FS packet size
#define DAP_PACKET_COUNT        4U              ///< Number of packet buffers

//******************************************************************************
//  SWO / UART features (disable if not needed)
//******************************************************************************
#define SWO_UART                0               ///< SWO UART: not used
#define SWO_UART_DRIVER         0
#define SWO_UART_MAX_BAUDRATE   0
#define SWO_MANCHESTER          0
#define SWO_BUFFER_SIZE         4096U
#define SWO_STREAM              0
#define TIMESTAMP_CLOCK         0               ///< 0 = timestamps disabled
#define DAP_UART                0               ///< DAP UART: not used
#define DAP_UART_DRIVER         0
#define DAP_UART_RX_BUFFER_SIZE 1024U
#define DAP_UART_TX_BUFFER_SIZE 1024U
#define DAP_UART_USB_COM_PORT   0

//******************************************************************************
//  Target device info (for fixed-target boards)
//******************************************************************************
#define TARGET_FIXED            0
#define TARGET_DEVICE_VENDOR    ""
#define TARGET_DEVICE_NAME      ""
#define TARGET_BOARD_VENDOR     ""
#define TARGET_BOARD_NAME       ""

#if TARGET_FIXED != 0
#include <string.h>
static const char TargetDeviceVendor [] = TARGET_DEVICE_VENDOR;
static const char TargetDeviceName   [] = TARGET_DEVICE_NAME;
static const char TargetBoardVendor  [] = TARGET_BOARD_VENDOR;
static const char TargetBoardName    [] = TARGET_BOARD_NAME;
#endif

//******************************************************************************
//  Identity strings — customize these!
//******************************************************************************
__STATIC_INLINE uint8_t DAP_GetVendorString (char *str) {
  (void)str; return (0U);
}

__STATIC_INLINE uint8_t DAP_GetProductString (char *str) {
  (void)str; return (0U);
}

__STATIC_INLINE uint8_t DAP_GetSerNumString (char *str) {
  (void)str; return (0U);
}

__STATIC_INLINE uint8_t DAP_GetTargetDeviceVendorString (char *str) {
#if TARGET_FIXED != 0
  uint8_t len; strcpy(str, TargetDeviceVendor);
  len = (uint8_t)(strlen(TargetDeviceVendor) + 1U); return (len);
#else
  (void)str; return (0U);
#endif
}

__STATIC_INLINE uint8_t DAP_GetTargetDeviceNameString (char *str) {
#if TARGET_FIXED != 0
  uint8_t len; strcpy(str, TargetDeviceName);
  len = (uint8_t)(strlen(TargetDeviceName) + 1U); return (len);
#else
  (void)str; return (0U);
#endif
}

__STATIC_INLINE uint8_t DAP_GetTargetBoardVendorString (char *str) {
#if TARGET_FIXED != 0
  uint8_t len; strcpy(str, TargetBoardVendor);
  len = (uint8_t)(strlen(TargetBoardVendor) + 1U); return (len);
#else
  (void)str; return (0U);
#endif
}

__STATIC_INLINE uint8_t DAP_GetTargetBoardNameString (char *str) {
#if TARGET_FIXED != 0
  uint8_t len; strcpy(str, TargetBoardName);
  len = (uint8_t)(strlen(TargetBoardName) + 1U); return (len);
#else
  (void)str; return (0U);
#endif
}

__STATIC_INLINE uint8_t DAP_GetProductFirmwareVersionString (char *str) {
  (void)str; return (0U);
}

//******************************************************************************
//  DAP I/O Pin mappings — CUSTOMIZE THESE FOR YOUR BOARD!
//******************************************************************************
//
//  IMPORTANT: Change these to match your board's pin wiring.
//  The pin assignments below are EXAMPLES.
//
//  Default example mapping:
//    SWCLK  = PB13  (GPIOB, Pin 13)
//    SWDIO  = PB14  (GPIOB, Pin 14)
//    TDI    = PB15  (GPIOB, Pin 15)
//    TDO    = PB12  (GPIOB, Pin 12)
//    nTRST  = PD1   (GPIOD, Pin 1)
//    nRESET = PD3   (GPIOD, Pin 3)
//    SWO    = PB3   (GPIOB, Pin 3) — optional, not used when SWO_UART=0

// --- GPIO Port definitions ---
#define DAP_GPIO_PORT_SWCLK     GPIOD
#define DAP_GPIO_PIN_SWCLK      GPIO_PIN_11

#define DAP_GPIO_PORT_SWDIO     GPIOD
#define DAP_GPIO_PIN_SWDIO      GPIO_PIN_12

#define DAP_GPIO_PORT_TDI       GPIOD
#define DAP_GPIO_PIN_TDI        GPIO_PIN_11

#define DAP_GPIO_PORT_TDO       GPIOD
#define DAP_GPIO_PIN_TDO        GPIO_PIN_12

#define DAP_GPIO_PORT_nTRST     GPIOD
#define DAP_GPIO_PIN_nTRST      GPIO_PIN_13

#define DAP_GPIO_PORT_nRESET    GPIOD
#define DAP_GPIO_PIN_nRESET     GPIO_PIN_13

// --- Clock delay calibration ---
// Number of NOPs for one delay iteration in slow clock mode
#define DELAY_SLOW_CYCLES       3U
// Number of NOPs for fast clock generation (0..3)
#define DELAY_FAST_CYCLES       0U

// ============================================================================
//  PORT I/O functions — direct register access for maximum SWD speed
// ============================================================================

// --- SWCLK/TCK (PD11) ---
__STATIC_FORCEINLINE uint32_t PIN_SWCLK_TCK_IN (void) {
  return (GPIOD->IDR & GPIO_PIN_11) ? 1U : 0U;
}
__STATIC_FORCEINLINE void PIN_SWCLK_TCK_SET (void) {
  GPIOD->BSRR = GPIO_PIN_11;                       // Atomic set
}
__STATIC_FORCEINLINE void PIN_SWCLK_TCK_CLR (void) {
  GPIOD->BSRR = (uint32_t)(GPIO_PIN_11 << 16);     // Atomic reset via BSRH
}

// --- SWDIO/TMS (PD12) ---
__STATIC_FORCEINLINE uint32_t PIN_SWDIO_TMS_IN (void) {
  return (GPIOD->IDR & GPIO_PIN_12) ? 1U : 0U;
}
__STATIC_FORCEINLINE void PIN_SWDIO_TMS_SET (void) {
  GPIOD->BSRR = GPIO_PIN_12;
}
__STATIC_FORCEINLINE void PIN_SWDIO_TMS_CLR (void) {
  GPIOD->BSRR = (uint32_t)(GPIO_PIN_12 << 16);
}
/* SWDIO input (read) — used in SWD mode only */
__STATIC_FORCEINLINE uint32_t PIN_SWDIO_IN (void) {
  return (GPIOD->IDR & GPIO_PIN_12) ? 1U : 0U;
}
/* SWDIO output (write) — used in SWD mode only */
__STATIC_FORCEINLINE void PIN_SWDIO_OUT (uint32_t bit) {
  GPIOD->BSRR = (uint32_t)(GPIO_PIN_12 << 16) | (bit ? GPIO_PIN_12 : 0U);
}
/* SWDIO direction — use branch-free ODR method for speed */
__STATIC_FORCEINLINE void PIN_SWDIO_OUT_ENABLE (void) {
  GPIOD->MODER = (GPIOD->MODER & ~0x03000000UL) | 0x01000000UL;
}
__STATIC_FORCEINLINE void PIN_SWDIO_OUT_DISABLE (void) {
  GPIOD->MODER &= ~0x03000000UL;
}

// --- TDI (PD11 — not used in SWD mode) ---
__STATIC_FORCEINLINE uint32_t PIN_TDI_IN (void) { return 0U; }
__STATIC_FORCEINLINE void     PIN_TDI_OUT (uint32_t bit) { (void)bit; }

// --- TDO (PD12 — not used in SWD mode) ---
__STATIC_FORCEINLINE uint32_t PIN_TDO_IN (void) { return 0U; }

// --- nTRST (PD13 — not used in SWD mode) ---
__STATIC_FORCEINLINE uint32_t PIN_nTRST_IN   (void) { return 1U; }
__STATIC_FORCEINLINE void     PIN_nTRST_OUT  (uint32_t bit) { (void)bit; }

// --- nRESET (PD13) ---
__STATIC_FORCEINLINE uint32_t PIN_nRESET_IN (void) {
  return (GPIOD->IDR & GPIO_PIN_13) ? 1U : 0U;
}
__STATIC_FORCEINLINE void PIN_nRESET_OUT (uint32_t bit) {
  GPIOD->BSRR = (uint32_t)(GPIO_PIN_13 << 16) | (bit ? GPIO_PIN_13 : 0U);
}

// ============================================================================
//  PORT initialization
// ============================================================================
__STATIC_INLINE void PORT_JTAG_SETUP (void) {
  GPIO_InitTypeDef gpio = {0};
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  // SWCLK, SWDIO/TMS, TDI — Output, push-pull, high speed
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Pin = DAP_GPIO_PIN_SWCLK;
  HAL_GPIO_Init(DAP_GPIO_PORT_SWCLK, &gpio);
  gpio.Pin = DAP_GPIO_PIN_SWDIO;
  HAL_GPIO_Init(DAP_GPIO_PORT_SWDIO, &gpio);
  gpio.Pin = DAP_GPIO_PIN_TDI;
  HAL_GPIO_Init(DAP_GPIO_PORT_TDI, &gpio);
  // TDO — Input
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_PULLUP;
  gpio.Pin = DAP_GPIO_PIN_TDO;
  HAL_GPIO_Init(DAP_GPIO_PORT_TDO, &gpio);
  // nTRST, nRESET — Open-drain output
  gpio.Mode = GPIO_MODE_OUTPUT_OD;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Pin = DAP_GPIO_PIN_nTRST;
  HAL_GPIO_Init(DAP_GPIO_PORT_nTRST, &gpio);
  gpio.Pin = DAP_GPIO_PIN_nRESET;
  HAL_GPIO_Init(DAP_GPIO_PORT_nRESET, &gpio);
  // Set default high
  HAL_GPIO_WritePin(DAP_GPIO_PORT_SWCLK, DAP_GPIO_PIN_SWCLK, GPIO_PIN_SET);
  HAL_GPIO_WritePin(DAP_GPIO_PORT_SWDIO, DAP_GPIO_PIN_SWDIO, GPIO_PIN_SET);
  HAL_GPIO_WritePin(DAP_GPIO_PORT_TDI,   DAP_GPIO_PIN_TDI,   GPIO_PIN_SET);
  HAL_GPIO_WritePin(DAP_GPIO_PORT_nTRST, DAP_GPIO_PIN_nTRST,  GPIO_PIN_SET);
  HAL_GPIO_WritePin(DAP_GPIO_PORT_nRESET,DAP_GPIO_PIN_nRESET, GPIO_PIN_SET);
}

__STATIC_INLINE void PORT_SWD_SETUP (void) {
  GPIO_InitTypeDef gpio = {0};
  /* GPIOD clock is already enabled by MX_GPIO_Init */
  // SWCLK (PD11) — Output
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Pin = DAP_GPIO_PIN_SWCLK;
  HAL_GPIO_Init(DAP_GPIO_PORT_SWCLK, &gpio);
  // SWDIO (PD12) — Output (switched to input via PIN_SWDIO_OUT_DISABLE during transfers)
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pin = DAP_GPIO_PIN_SWDIO;
  HAL_GPIO_Init(DAP_GPIO_PORT_SWDIO, &gpio);
  // nRESET (PD13) — Open-drain output
  gpio.Mode = GPIO_MODE_OUTPUT_OD;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Pin = DAP_GPIO_PIN_nRESET;
  HAL_GPIO_Init(DAP_GPIO_PORT_nRESET, &gpio);
  // Set default high
  HAL_GPIO_WritePin(DAP_GPIO_PORT_SWCLK, DAP_GPIO_PIN_SWCLK, GPIO_PIN_SET);
  HAL_GPIO_WritePin(DAP_GPIO_PORT_SWDIO, DAP_GPIO_PIN_SWDIO, GPIO_PIN_SET);
  HAL_GPIO_WritePin(DAP_GPIO_PORT_nRESET,DAP_GPIO_PIN_nRESET, GPIO_PIN_SET);
}

__STATIC_INLINE void PORT_OFF (void) {
  GPIO_InitTypeDef gpio = {0};
  // Set all SWD pins to High-Z (analog mode)
  gpio.Mode = GPIO_MODE_ANALOG;
  gpio.Pull = GPIO_NOPULL;
  gpio.Pin = DAP_GPIO_PIN_SWCLK | DAP_GPIO_PIN_SWDIO;
  HAL_GPIO_Init(GPIOD, &gpio);
  gpio.Pin = DAP_GPIO_PIN_nRESET;
  HAL_GPIO_Init(GPIOD, &gpio);
}

// ============================================================================
//  Timestamp — using DWT cycle counter
//  Always defined even when TIMESTAMP_CLOCK==0, because DAP.c uses it
//  unconditionally in timestamp transfer requests.
// ============================================================================
__STATIC_INLINE uint32_t TIMESTAMP_GET (void) {
#if (TIMESTAMP_CLOCK != 0)
  return (DWT->CYCCNT);
#else
  return 0U;
#endif
}

// ============================================================================
//  LEDs — stub (implement if your board has status LEDs)
// ============================================================================
__STATIC_INLINE void LED_CONNECTED_OUT (uint32_t bit) { (void)bit; }
__STATIC_INLINE void LED_RUNNING_OUT    (uint32_t bit) { (void)bit; }

// ============================================================================
//  DAP_SETUP — called once at startup
// ============================================================================
__STATIC_INLINE void DAP_SETUP (void) {
  // Enable DWT cycle counter for timing
#if (TIMESTAMP_CLOCK != 0)
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
#endif
}

__STATIC_INLINE uint8_t RESET_TARGET (void) {
  return (0U);   // No special reset sequence needed
}

#endif /* __DAP_CONFIG_H__ */
