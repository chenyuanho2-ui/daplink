/**
  ******************************************************************************
  * @file    usbd_winusb.h
  * @author  User (modified from ST usbd_hid.h)
  * @brief   Header for usbd_winusb.c — WinUSB Bulk device class driver.
  *
  *          Implements a vendor-specific (0xFF) USB class with two Bulk
  *          endpoints, compliant with the CMSIS-DAP v2 transport layer.
  *          Includes Microsoft OS 1.0 descriptors for driver-less WinUSB
  *          enumeration on Windows 10/11.
  ******************************************************************************
  */

#ifndef __USBD_WINUSB_H
#define __USBD_WINUSB_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "usbd_ioreq.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */

/** @defgroup USBD_WINUSB
  * @{
  */

/** @defgroup USBD_WINUSB_Exported_Defines
  * @{
  */

/* ========================================================================== */
/*  Endpoint addresses                                                        */
/* ========================================================================== */
#ifndef WINUSB_BULK_EPOUT_ADDR
#define WINUSB_BULK_EPOUT_ADDR                    0x01U   /* EP1 OUT: Host → Device */
#endif /* WINUSB_BULK_EPOUT_ADDR */

#ifndef WINUSB_BULK_EPIN_ADDR
#define WINUSB_BULK_EPIN_ADDR                     0x82U   /* EP2 IN:  Device → Host  */
#endif /* WINUSB_BULK_EPIN_ADDR */

/* Max packet sizes — Full Speed bulk = 64 bytes */
#ifndef WINUSB_BULK_EPOUT_SIZE
#define WINUSB_BULK_EPOUT_SIZE                    0x40U   /* 64 bytes */
#endif /* WINUSB_BULK_EPOUT_SIZE */

#ifndef WINUSB_BULK_EPIN_SIZE
#define WINUSB_BULK_EPIN_SIZE                     0x40U   /* 64 bytes */
#endif /* WINUSB_BULK_EPIN_SIZE */

/* ========================================================================== */
/*  Descriptor sizes                                                          */
/* ========================================================================== */
/* Configuration: 9 (config) + 9 (iface) + 7 (OUT EP) + 7 (IN EP) = 32 bytes */
#define USB_WINUSB_CONFIG_DESC_SIZ                32U

/* Microsoft OS 1.0 string descriptor: 18 bytes */
#define USB_WINUSB_MS_OS_STRING_DESC_SIZ          18U

/* Extended Compat ID OS Feature Descriptor: 40 bytes (1 function) */
#define USB_WINUSB_COMPAT_ID_DESC_SIZE            40U

/* ========================================================================== */
/*  Microsoft OS 1.0 descriptor constants                                     */
/* ========================================================================== */
#define USBD_WINUSB_MS_OS_STRING_INDEX            0xEEU   /* String index for "MSFT100"    */
#define USBD_WINUSB_MS_OS_VENDOR_CODE             0x21U   /* Custom vendor request code    */
#define USBD_WINUSB_MS_OS_COMPAT_ID_INDEX         0x04U   /* wIndex for Extended Compat ID */
#define USBD_WINUSB_MS_OS_EXT_PROP_INDEX          0x05U   /* wIndex for Extended Props     */

/* ========================================================================== */
/*  bInterval — always 0 for Bulk endpoints                                   */
/* ========================================================================== */
#define WINUSB_FS_BINTERVAL                       0x00U
#define WINUSB_HS_BINTERVAL                       0x00U

/**
  * @}
  */

/** @defgroup USBD_WINUSB_Exported_TypesDefinitions
  * @{
  */

typedef enum
{
  WINUSB_IDLE = 0,
  WINUSB_BUSY,
} USBD_WINUSB_StateTypeDef;

typedef struct
{
  uint32_t                 AltSetting;
  USBD_WINUSB_StateTypeDef state;
  /* Buffers for bulk transfers — user-provided buffers are used at runtime */
} USBD_WINUSB_HandleTypeDef;

/**
  * @}
  */

/** @defgroup USBD_WINUSB_Exported_Variables
  * @{
  */

extern USBD_ClassTypeDef USBD_WINUSB;
#define USBD_WINUSB_CLASS &USBD_WINUSB

/* Microsoft OS 1.0 string descriptor (extern, defined in usbd_winusb.c) */
extern const uint8_t USBD_WINUSB_MSOSStringDesc[USB_WINUSB_MS_OS_STRING_DESC_SIZ];

/**
  * @}
  */

/** @defgroup USBD_WINUSB_Exported_FunctionsPrototype
  * @{
  */

#ifdef USE_USBD_COMPOSITE
uint8_t USBD_WINUSB_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                               uint16_t len, uint8_t ClassId);
uint8_t USBD_WINUSB_ReceiveReport(USBD_HandleTypeDef *pdev, uint8_t *buffer,
                                  uint16_t len, uint8_t ClassId);
#else
uint8_t USBD_WINUSB_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                               uint16_t len);
uint8_t USBD_WINUSB_ReceiveReport(USBD_HandleTypeDef *pdev, uint8_t *buffer,
                                  uint16_t len);
#endif /* USE_USBD_COMPOSITE */

/* Callback type for received Bulk OUT data */
typedef void (*WINUSB_DataOutCb_t)(uint8_t *buf, uint32_t len);

/* Register a callback that fires when Bulk OUT data is received.
 * The callback should process the data and call USBD_WINUSB_SendReport /
 * USBD_WINUSB_ReceiveReport as needed. */
void USBD_WINUSB_RegisterDataOutCallback(WINUSB_DataOutCb_t cb);

/**
  * @}
  */

#ifdef __cplusplus
}
#endif

#endif /* __USBD_WINUSB_H */

/**
  * @}
  */

/**
  * @}
  */
