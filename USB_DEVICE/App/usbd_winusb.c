/**
  ******************************************************************************
  * @file    usbd_winusb.c
  * @author  User
  * @brief   This file provides the WinUSB Bulk class driver functions.
  *
  *          ===================================================================
  *                                WinUSB Bulk Class Description
  *          ===================================================================
  *           This module implements a vendor-specific USB class (0xFF) with
  *           two Bulk endpoints, designed for CMSIS-DAP v2 debugger transport.
  *
  *           Key features:
  *             - Configuration descriptor: class 0xFF, subclass 0x00, proto 0x00
  *             - 2 x Bulk endpoints (IN + OUT, 64 bytes FS / 512 bytes HS)
  *             - Microsoft OS 1.0 descriptors for driver-less WinUSB on Win 10/11
  *             - No HID or other standard class descriptors
  *
  * @note     In HS mode and when the DMA is used, all variables and data structures
  *           dealing with the DMA during the transaction process should be 32-bit
  *           aligned.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "usbd_winusb.h"
#include "usbd_ctlreq.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */

/** @defgroup USBD_WINUSB
  * @brief WinUSB Bulk class module
  * @{
  */

/** @defgroup USBD_WINUSB_Private_TypesDefinitions
  * @{
  */
/**
  * @}
  */

/** @defgroup USBD_WINUSB_Private_Defines
  * @{
  */
/**
  * @}
  */

/** @defgroup USBD_WINUSB_Private_Macros
  * @{
  */
/**
  * @}
  */

/** @defgroup USBD_WINUSB_Private_FunctionPrototypes
  * @{
  */

static uint8_t  USBD_WINUSB_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t  USBD_WINUSB_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t  USBD_WINUSB_Setup(USBD_HandleTypeDef *pdev,
                                  USBD_SetupReqTypedef *req);
static uint8_t  USBD_WINUSB_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum);
static uint8_t  USBD_WINUSB_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);

#ifndef USE_USBD_COMPOSITE
static uint8_t *USBD_WINUSB_GetFSCfgDesc(uint16_t *length);
static uint8_t *USBD_WINUSB_GetHSCfgDesc(uint16_t *length);
static uint8_t *USBD_WINUSB_GetOtherSpeedCfgDesc(uint16_t *length);
static uint8_t *USBD_WINUSB_GetDeviceQualifierDesc(uint16_t *length);
#endif /* USE_USBD_COMPOSITE */

/**
  * @}
  */

/** @defgroup USBD_WINUSB_Private_Variables
  * @{
  */

USBD_ClassTypeDef USBD_WINUSB =
{
  USBD_WINUSB_Init,
  USBD_WINUSB_DeInit,
  USBD_WINUSB_Setup,
  NULL,               /* EP0_TxSent       */
  NULL,               /* EP0_RxReady      */
  USBD_WINUSB_DataIn, /* DataIn           */
  USBD_WINUSB_DataOut,/* DataOut          */
  NULL,               /* SOF              */
  NULL,
  NULL,
#ifndef USE_USBD_COMPOSITE
  USBD_WINUSB_GetHSCfgDesc,
  USBD_WINUSB_GetFSCfgDesc,
  USBD_WINUSB_GetOtherSpeedCfgDesc,
  USBD_WINUSB_GetDeviceQualifierDesc,
#endif /* USE_USBD_COMPOSITE */
};

/* ========================================================================== */
/*  Configuration Descriptor (Full Speed / High Speed)                        */
/* ========================================================================== */
/*
 * Layout — 32 bytes total:
 *   [0..8]    Configuration descriptor (9 bytes)
 *   [9..17]   Interface descriptor     (9 bytes) — Class 0xFF, 2 endpoints
 *   [18..24]  OUT endpoint, Bulk       (7 bytes)
 *   [25..31]  IN  endpoint, Bulk       (7 bytes)
 */
__ALIGN_BEGIN static uint8_t USBD_WINUSB_CfgDesc[USB_WINUSB_CONFIG_DESC_SIZ]
                                                  __ALIGN_END =
{
  /* ---------- Configuration Descriptor (9 bytes) ---------- */
  0x09,                                               /* bLength             */
  USB_DESC_TYPE_CONFIGURATION,                        /* bDescriptorType     */
  USB_WINUSB_CONFIG_DESC_SIZ,                         /* wTotalLength (low)  */
  0x00,                                               /* wTotalLength (high) */
  0x01,                                               /* bNumInterfaces      */
  0x01,                                               /* bConfigurationValue */
  0x00,                                               /* iConfiguration      */
#if (USBD_SELF_POWERED == 1U)
  0xE0,                                               /* bmAttributes: Self-powered */
#else
  0x80,                                               /* bmAttributes: Bus-powered  */
#endif /* USBD_SELF_POWERED */
  USBD_MAX_POWER,                                     /* bMaxPower           */

  /* ---------- Interface Descriptor (9 bytes) ---------- */
  0x09,                                               /* bLength             */
  USB_DESC_TYPE_INTERFACE,                            /* bDescriptorType     */
  0x00,                                               /* bInterfaceNumber    */
  0x00,                                               /* bAlternateSetting   */
  0x02,                                               /* bNumEndpoints: IN + OUT */
  0xFF,                                               /* bInterfaceClass: Vendor Specific */
  0x00,                                               /* bInterfaceSubClass  */
  0x00,                                               /* bInterfaceProtocol  */
  0x00,                                               /* iInterface          */

  /* ---------- Bulk OUT Endpoint (7 bytes) ---------- */
  0x07,                                               /* bLength             */
  USB_DESC_TYPE_ENDPOINT,                             /* bDescriptorType     */
  WINUSB_BULK_EPOUT_ADDR,                             /* bEndpointAddress (OUT, EP1) */
  USBD_EP_TYPE_BULK,                                  /* bmAttributes: Bulk  */
  LOBYTE(WINUSB_BULK_EPOUT_SIZE),                     /* wMaxPacketSize (low) */
  HIBYTE(WINUSB_BULK_EPOUT_SIZE),                     /* wMaxPacketSize (high)*/
  WINUSB_FS_BINTERVAL,                                /* bInterval: 0 (Bulk) */

  /* ---------- Bulk IN Endpoint (7 bytes) ---------- */
  0x07,                                               /* bLength             */
  USB_DESC_TYPE_ENDPOINT,                             /* bDescriptorType     */
  WINUSB_BULK_EPIN_ADDR,                              /* bEndpointAddress (IN, EP2) */
  USBD_EP_TYPE_BULK,                                  /* bmAttributes: Bulk  */
  LOBYTE(WINUSB_BULK_EPIN_SIZE),                      /* wMaxPacketSize (low) */
  HIBYTE(WINUSB_BULK_EPIN_SIZE),                      /* wMaxPacketSize (high)*/
  WINUSB_FS_BINTERVAL,                                /* bInterval: 0 (Bulk) */
};

/* ========================================================================== */
/*  Microsoft OS 1.0 String Descriptor (18 bytes)                             */
/* ========================================================================== */
/*
 * When the host sends GET_DESCRIPTOR for string index 0xEE, the device
 * returns this descriptor.  It advertises "MSFT100" as the Microsoft OS
 * string and tells the host to use bMS_VendorCode (0x21) for further
 * Microsoft OS feature descriptor requests.
 *
 * Layout:
 *   [0]     bLength          = 18
 *   [1]     bDescriptorType  = 0x03 (STRING)
 *   [2..15] qwSignature      = "MSFT100" as UTF-16LE (7 wide chars)
 *   [16]    bMS_VendorCode   = 0x21
 *   [17]    bPad             = 0x00
 */
__ALIGN_BEGIN const uint8_t USBD_WINUSB_MSOSStringDesc[USB_WINUSB_MS_OS_STRING_DESC_SIZ]
                                                        __ALIGN_END =
{
  0x12,                       /* bLength             */
  0x03,                       /* bDescriptorType (STRING) */
  'M', 0x00,                  /* "MSFT100"… */
  'S', 0x00,
  'F', 0x00,
  'T', 0x00,
  '1', 0x00,
  '0', 0x00,
  '0', 0x00,
  USBD_WINUSB_MS_OS_VENDOR_CODE,  /* bMS_VendorCode  */
  0x00,                       /* bPad                */
};

/* ========================================================================== */
/*  Extended Compat ID OS Feature Descriptor (40 bytes)                       */
/* ========================================================================== */
/*
 * Returned when the host sends a vendor request with:
 *   bmRequest = 0xC0, bRequest = 0x21, wIndex = 0x04
 *
 * This tells Windows to bind the WinUSB driver to interface 0.
 *
 * Layout — 40 bytes (1 function):
 *   [0..3]   dwLength           = 40 (0x28)
 *   [4..5]   bcdVersion         = 0x0100 (version 1.0)
 *   [6..7]   wIndex             = 0x0004 (Extended Compat ID)
 *   [8]      bCount             = 1 (one function section)
 *   [9..15]  Reserved           = 0
 *   [16..39] Function section 0 (24 bytes):
 *              [16]  bFirstInterfaceNumber = 0
 *              [17]  Reserved1            = 1
 *              [18..25] compatibleID      = "WINUSB\0\0\0"
 *              [26..33] subCompatibleID   = 0
 *              [34..39] Reserved2         = 0
 */
__ALIGN_BEGIN static const uint8_t USBD_WINUSB_CompatIDDesc[USB_WINUSB_COMPAT_ID_DESC_SIZE]
                                                             __ALIGN_END =
{
  /* Header */
  USB_WINUSB_COMPAT_ID_DESC_SIZE,                     /* dwLength (low)      */
  0x00, 0x00, 0x00,                                   /* dwLength (high)     */
  0x00, 0x01,                                         /* bcdVersion = 1.0    */
  0x04, 0x00,                                         /* wIndex = 0x0004     */
  0x01,                                               /* bCount = 1          */
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,          /* Reserved (7 bytes)  */

  /* Function 0 — interface 0 */
  0x00,                                               /* bFirstInterfaceNumber = 0  */
  0x01,                                               /* Reserved1 = 1 (enabled)    */
  'W', 'I', 'N', 'U', 'S', 'B', 0x00, 0x00,          /* compatibleID = "WINUSB"    */
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    /* subCompatibleID            */
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00,                /* Reserved2 (6 bytes)        */
};

/* ========================================================================== */
/*  Device Qualifier Descriptor                                               */
/* ========================================================================== */
/* For a FS-only device this is rarely used; we keep the standard response. */
__ALIGN_BEGIN static uint8_t USBD_WINUSB_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC]
                                                              __ALIGN_END =
{
  USB_LEN_DEV_QUALIFIER_DESC,
  USB_DESC_TYPE_DEVICE_QUALIFIER,
  0x00, 0x02,                                         /* bcdUSB = 2.00        */
  0xFF,                                               /* bDeviceClass (vendor)*/
  0x00,                                               /* bDeviceSubClass      */
  0x00,                                               /* bDeviceProtocol      */
  USB_MAX_EP0_SIZE,                                   /* bMaxPacketSize0      */
  0x01,                                               /* bNumConfigurations   */
  0x00,                                               /* bReserved            */
};

/* Endpoint addresses (used in Init/DeInit) */
static uint8_t WinUSB_BulkOutEp = WINUSB_BULK_EPOUT_ADDR;
static uint8_t WinUSB_BulkInEp  = WINUSB_BULK_EPIN_ADDR;

/* DataOut callback — set by USBD_WINUSB_RegisterDataOutCallback */
static WINUSB_DataOutCb_t DataOutUserCb = NULL;

/* Receive buffer tracking */
static uint8_t *DataOutBufPtr = NULL;

/**
  * @}
  */

/** @defgroup USBD_WINUSB_Private_Functions
  * @{
  */

/* ========================================================================== */
/*  USBD_WINUSB_Init                                                          */
/* ========================================================================== */
static uint8_t USBD_WINUSB_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  UNUSED(cfgidx);

  USBD_WINUSB_HandleTypeDef *hwin;

  hwin = (USBD_WINUSB_HandleTypeDef *)
         USBD_malloc(sizeof(USBD_WINUSB_HandleTypeDef));

  if (hwin == NULL)
  {
    pdev->pClassDataCmsit[pdev->classId] = NULL;
    return (uint8_t)USBD_EMEM;
  }

  pdev->pClassDataCmsit[pdev->classId] = (void *)hwin;
  pdev->pClassData = pdev->pClassDataCmsit[pdev->classId];

#ifdef USE_USBD_COMPOSITE
  /* In composite mode the addresses are assigned by the builder */
  WinUSB_BulkOutEp = USBD_CoreGetEPAdd(pdev, USBD_EP_OUT, USBD_EP_TYPE_BULK,
                                       (uint8_t)pdev->classId);
  WinUSB_BulkInEp  = USBD_CoreGetEPAdd(pdev, USBD_EP_IN,  USBD_EP_TYPE_BULK,
                                       (uint8_t)pdev->classId);
#endif /* USE_USBD_COMPOSITE */

  /* Open Bulk OUT endpoint */
  (void)USBD_LL_OpenEP(pdev, WinUSB_BulkOutEp, USBD_EP_TYPE_BULK,
                       WINUSB_BULK_EPOUT_SIZE);
  pdev->ep_out[WinUSB_BulkOutEp & 0xFU].is_used = 1U;
  pdev->ep_out[WinUSB_BulkOutEp & 0xFU].bInterval = WINUSB_FS_BINTERVAL;

  /* Open Bulk IN endpoint */
  (void)USBD_LL_OpenEP(pdev, WinUSB_BulkInEp, USBD_EP_TYPE_BULK,
                       WINUSB_BULK_EPIN_SIZE);
  pdev->ep_in[WinUSB_BulkInEp & 0xFU].is_used = 1U;
  pdev->ep_in[WinUSB_BulkInEp & 0xFU].bInterval = WINUSB_FS_BINTERVAL;

  /* Note: The application must call USBD_WINUSB_ReceiveReport() after
   * USB configuration to prime the OUT endpoint for incoming data. */

  hwin->state = WINUSB_IDLE;
  hwin->AltSetting = 0U;

  return (uint8_t)USBD_OK;
}

/* ========================================================================== */
/*  USBD_WINUSB_DeInit                                                        */
/* ========================================================================== */
static uint8_t USBD_WINUSB_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  UNUSED(cfgidx);

#ifdef USE_USBD_COMPOSITE
  WinUSB_BulkOutEp = USBD_CoreGetEPAdd(pdev, USBD_EP_OUT, USBD_EP_TYPE_BULK,
                                       (uint8_t)pdev->classId);
  WinUSB_BulkInEp  = USBD_CoreGetEPAdd(pdev, USBD_EP_IN,  USBD_EP_TYPE_BULK,
                                       (uint8_t)pdev->classId);
#endif /* USE_USBD_COMPOSITE */

  /* Close Bulk OUT */
  (void)USBD_LL_CloseEP(pdev, WinUSB_BulkOutEp);
  pdev->ep_out[WinUSB_BulkOutEp & 0xFU].is_used = 0U;
  pdev->ep_out[WinUSB_BulkOutEp & 0xFU].bInterval = 0U;

  /* Close Bulk IN */
  (void)USBD_LL_CloseEP(pdev, WinUSB_BulkInEp);
  pdev->ep_in[WinUSB_BulkInEp & 0xFU].is_used = 0U;
  pdev->ep_in[WinUSB_BulkInEp & 0xFU].bInterval = 0U;

  /* Free memory */
  if (pdev->pClassDataCmsit[pdev->classId] != NULL)
  {
    (void)USBD_free(pdev->pClassDataCmsit[pdev->classId]);
    pdev->pClassDataCmsit[pdev->classId] = NULL;
  }

  return (uint8_t)USBD_OK;
}

/* ========================================================================== */
/*  USBD_WINUSB_Setup                                                         */
/* ========================================================================== */
static uint8_t USBD_WINUSB_Setup(USBD_HandleTypeDef *pdev,
                                 USBD_SetupReqTypedef *req)
{
  USBD_WINUSB_HandleTypeDef *hwin;
  USBD_StatusTypeDef ret = USBD_OK;
  uint16_t len;
  uint16_t status_info = 0U;

  hwin = (USBD_WINUSB_HandleTypeDef *)pdev->pClassDataCmsit[pdev->classId];
  if (hwin == NULL)
  {
    return (uint8_t)USBD_FAIL;
  }

  switch (req->bmRequest & USB_REQ_TYPE_MASK)
  {
    /* ================================================================== */
    /*  Vendor requests — MS OS 1.0 Feature Descriptors                   */
    /* ================================================================== */
    case USB_REQ_TYPE_VENDOR:
    {
      /* The host asks for the Extended Compat ID (wIndex = 0x04)
       * or Extended Properties (wIndex = 0x05) using our vendor code.
       *
       *  bmRequestType = 0xC0  (D2H, Vendor, Device)
       *  bRequest      = bMS_VendorCode  (0x21)
       *  wValue        = 0x0000
       *  wIndex        = 0x0004  (Extended Compat ID)  or  0x0005  (Properties)
       *  wLength       = descriptor length
       */
      if (req->bRequest == USBD_WINUSB_MS_OS_VENDOR_CODE)
      {
        if ((req->wIndex == USBD_WINUSB_MS_OS_COMPAT_ID_INDEX) &&
            (req->wLength > 0U))
        {
          len = MIN(USB_WINUSB_COMPAT_ID_DESC_SIZE, req->wLength);
          (void)USBD_CtlSendData(pdev,
                                 (uint8_t *)USBD_WINUSB_CompatIDDesc, len);
        }
        else if (req->wIndex == USBD_WINUSB_MS_OS_EXT_PROP_INDEX)
        {
          /* Extended Properties (GUID) — optional for WinUSB.
           * Windows will also work without this.  Stall to indicate
           * "not provided". */
          USBD_CtlError(pdev, req);
          ret = USBD_FAIL;
        }
        else
        {
          USBD_CtlError(pdev, req);
          ret = USBD_FAIL;
        }
      }
      else
      {
        USBD_CtlError(pdev, req);
        ret = USBD_FAIL;
      }
      break;
    }

    /* ================================================================== */
    /*  Standard requests (GET_STATUS, SET_INTERFACE, CLEAR_FEATURE…)      */
    /* ================================================================== */
    case USB_REQ_TYPE_STANDARD:
    {
      switch (req->bRequest)
      {
        case USB_REQ_GET_STATUS:
          if (pdev->dev_state == USBD_STATE_CONFIGURED)
          {
            (void)USBD_CtlSendData(pdev, (uint8_t *)&status_info, 2U);
          }
          else
          {
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
          }
          break;

        case USB_REQ_GET_INTERFACE:
          if (pdev->dev_state == USBD_STATE_CONFIGURED)
          {
            (void)USBD_CtlSendData(pdev,
                                   (uint8_t *)&hwin->AltSetting, 1U);
          }
          else
          {
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
          }
          break;

        case USB_REQ_SET_INTERFACE:
          if (pdev->dev_state == USBD_STATE_CONFIGURED)
          {
            hwin->AltSetting = (uint8_t)(req->wValue);
          }
          else
          {
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
          }
          break;

        case USB_REQ_CLEAR_FEATURE:
          /* EP HALT clear is handled by the core; nothing extra needed. */
          break;

        default:
          USBD_CtlError(pdev, req);
          ret = USBD_FAIL;
          break;
      }
      break;
    }

    /* ================================================================== */
    /*  Class requests — none defined for a vendor-specific Bulk device    */
    /* ================================================================== */
    default:
      USBD_CtlError(pdev, req);
      ret = USBD_FAIL;
      break;
  }

  return (uint8_t)ret;
}

/* ========================================================================== */
/*  USBD_WINUSB_SendReport — Send data on Bulk IN endpoint                   */
/* ========================================================================== */
#ifdef USE_USBD_COMPOSITE
uint8_t USBD_WINUSB_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                               uint16_t len, uint8_t ClassId)
#else
uint8_t USBD_WINUSB_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                               uint16_t len)
#endif /* USE_USBD_COMPOSITE */
{
#ifdef USE_USBD_COMPOSITE
  UNUSED(ClassId);
#endif /* USE_USBD_COMPOSITE */
  USBD_WINUSB_HandleTypeDef *hwin;

  hwin = (USBD_WINUSB_HandleTypeDef *)pdev->pClassDataCmsit[pdev->classId];
  if (hwin == NULL)
  {
    return (uint8_t)USBD_FAIL;
  }

  if (pdev->dev_state == USBD_STATE_CONFIGURED)
  {
    if (hwin->state == WINUSB_IDLE)
    {
      hwin->state = WINUSB_BUSY;
      (void)USBD_LL_Transmit(pdev, WinUSB_BulkInEp, report, len);
    }
  }

  return (uint8_t)USBD_OK;
}

/* ========================================================================== */
/*  USBD_WINUSB_ReceiveReport — Prepare to receive data on Bulk OUT endpoint  */
/* ========================================================================== */
#ifdef USE_USBD_COMPOSITE
uint8_t USBD_WINUSB_ReceiveReport(USBD_HandleTypeDef *pdev, uint8_t *buffer,
                                  uint16_t len, uint8_t ClassId)
#else
uint8_t USBD_WINUSB_ReceiveReport(USBD_HandleTypeDef *pdev, uint8_t *buffer,
                                  uint16_t len)
#endif /* USE_USBD_COMPOSITE */
{
#ifdef USE_USBD_COMPOSITE
  UNUSED(ClassId);
#endif /* USE_USBD_COMPOSITE */

  if (pdev->dev_state == USBD_STATE_CONFIGURED)
  {
    DataOutBufPtr = buffer;
    (void)USBD_LL_PrepareReceive(pdev, WinUSB_BulkOutEp, buffer, len);
  }

  return (uint8_t)USBD_OK;
}

/* ========================================================================== */
/*  USBD_WINUSB_RegisterDataOutCallback                                       */
/* ========================================================================== */
void USBD_WINUSB_RegisterDataOutCallback(WINUSB_DataOutCb_t cb) {
  DataOutUserCb = cb;
}

/* ========================================================================== */
/*  USBD_WINUSB_DataIn — Bulk IN transfer complete callback                  */
/* ========================================================================== */
static uint8_t USBD_WINUSB_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  UNUSED(epnum);

  /* Return to idle so the next SendReport can proceed */
  ((USBD_WINUSB_HandleTypeDef *)pdev->pClassDataCmsit[pdev->classId])->state
    = WINUSB_IDLE;

  return (uint8_t)USBD_OK;
}

/* ========================================================================== */
/*  USBD_WINUSB_DataOut — Bulk OUT data received callback                    */
/* ========================================================================== */
static uint8_t USBD_WINUSB_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  UNUSED(epnum);
  uint32_t rx_len;

  /* Get received data size */
  rx_len = USBD_LL_GetRxDataSize(pdev, WinUSB_BulkOutEp);

  /* Call the user callback if registered */
  if (DataOutUserCb != NULL)
  {
    DataOutUserCb(DataOutBufPtr, rx_len);
  }
  else
  {
    /* No callback — re-arm with empty buffer to avoid hangs */
    (void)USBD_LL_PrepareReceive(pdev, WinUSB_BulkOutEp, NULL, 0U);
  }

  return (uint8_t)USBD_OK;
}

/* ========================================================================== */
/*  Configuration Descriptor accessors                                        */
/* ========================================================================== */

#ifndef USE_USBD_COMPOSITE

static uint8_t *USBD_WINUSB_GetFSCfgDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_WINUSB_CfgDesc);
  return USBD_WINUSB_CfgDesc;
}

static uint8_t *USBD_WINUSB_GetHSCfgDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_WINUSB_CfgDesc);
  return USBD_WINUSB_CfgDesc;
}

static uint8_t *USBD_WINUSB_GetOtherSpeedCfgDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_WINUSB_CfgDesc);
  return USBD_WINUSB_CfgDesc;
}

static uint8_t *USBD_WINUSB_GetDeviceQualifierDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_WINUSB_DeviceQualifierDesc);
  return USBD_WINUSB_DeviceQualifierDesc;
}

#endif /* USE_USBD_COMPOSITE */

/**
  * @}
  */

/**
  * @}
  */

/**
  * @}
  */
