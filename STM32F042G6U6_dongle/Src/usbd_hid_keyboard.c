#include "usbd_hid_keyboard.h"

#include "usbd_core.h"
#include "usbd_ctlreq.h"
#include "usbd_conf.h"

/* Descriptor sizes */
#define USB_HID_CONFIG_DESC_SIZ 34U

/* HID class-specific request codes */
#define HID_REQ_SET_PROTOCOL 0x0BU
#define HID_REQ_GET_PROTOCOL 0x03U
#define HID_REQ_SET_IDLE     0x0AU
#define HID_REQ_GET_IDLE     0x02U
#define HID_REQ_GET_REPORT   0x01U
#define HID_REQ_SET_REPORT   0x09U

/* HID descriptor types */
#define HID_DESCRIPTOR_TYPE      0x21U
#define HID_REPORT_DESC          0x22U

/* Standard requests */
#define USB_REQ_GET_DESCRIPTOR   0x06U

/* Endpoint polling interval (ms) */
#define HID_FS_BINTERVAL 0x0AU

typedef struct
{
  uint8_t protocol;
  uint8_t idle_state;
  uint8_t alt_setting;
  uint8_t tx_state;
} USBD_HID_Keyboard_HandleTypeDef;

static uint8_t USBD_HID_Keyboard_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_HID_Keyboard_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_HID_Keyboard_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);
static uint8_t USBD_HID_Keyboard_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum);
static uint8_t *USBD_HID_Keyboard_GetFSCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_Keyboard_GetHSCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_Keyboard_GetOtherSpeedCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_Keyboard_GetDeviceQualifierDesc(uint16_t *length);

/* Boot Keyboard Report Descriptor (8-byte report) */
static const uint8_t HID_Keyboard_ReportDesc[USBD_HID_REPORT_DESC_SIZE] =
{
  0x05, 0x01,       /* Usage Page (Generic Desktop) */
  0x09, 0x06,       /* Usage (Keyboard) */
  0xA1, 0x01,       /* Collection (Application) */
  0x05, 0x07,       /*   Usage Page (Keyboard) */
  0x19, 0xE0,       /*   Usage Minimum (LeftControl) */
  0x29, 0xE7,       /*   Usage Maximum (Right GUI) */
  0x15, 0x00,       /*   Logical Minimum (0) */
  0x25, 0x01,       /*   Logical Maximum (1) */
  0x75, 0x01,       /*   Report Size (1) */
  0x95, 0x08,       /*   Report Count (8) */
  0x81, 0x02,       /*   Input (Data, Variable, Absolute) - Modifier byte */
  0x95, 0x01,       /*   Report Count (1) */
  0x75, 0x08,       /*   Report Size (8) */
  0x81, 0x01,       /*   Input (Constant) - Reserved byte */
  0x95, 0x06,       /*   Report Count (6) */
  0x75, 0x08,       /*   Report Size (8) */
  0x15, 0x00,       /*   Logical Minimum (0) */
  0x25, 0x65,       /*   Logical Maximum (101) */
  0x05, 0x07,       /*   Usage Page (Keyboard) */
  0x19, 0x00,       /*   Usage Minimum (0) */
  0x29, 0x65,       /*   Usage Maximum (101) */
  0x81, 0x00,       /*   Input (Data, Array) - Key arrays (6 bytes) */
  0xC0              /* End Collection */
};

/* FS Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_HID_Keyboard_CfgFSDesc[USB_HID_CONFIG_DESC_SIZ] __ALIGN_END =
{
  /* Configuration Descriptor */
  0x09,                         /* bLength */
  USB_DESC_TYPE_CONFIGURATION,   /* bDescriptorType */
  LOBYTE(USB_HID_CONFIG_DESC_SIZ),
  HIBYTE(USB_HID_CONFIG_DESC_SIZ),
  0x01,                         /* bNumInterfaces */
  0x01,                         /* bConfigurationValue */
  0x00,                         /* iConfiguration */
  0xA0,                         /* bmAttributes: Bus powered, Remote Wakeup */
  0x32,                         /* bMaxPower: 100mA */

  /* Interface Descriptor */
  0x09,                         /* bLength */
  USB_DESC_TYPE_INTERFACE,       /* bDescriptorType */
  0x00,                         /* bInterfaceNumber */
  0x00,                         /* bAlternateSetting */
  0x01,                         /* bNumEndpoints */
  0x03,                         /* bInterfaceClass: HID */
  0x01,                         /* bInterfaceSubClass: Boot */
  0x01,                         /* bInterfaceProtocol: Keyboard */
  0x00,                         /* iInterface */

  /* HID Descriptor */
  0x09,                         /* bLength */
  HID_DESCRIPTOR_TYPE,           /* bDescriptorType: HID */
  0x11, 0x01,                   /* bcdHID: 1.11 */
  0x00,                         /* bCountryCode */
  0x01,                         /* bNumDescriptors */
  HID_REPORT_DESC,              /* bDescriptorType */
  LOBYTE(USBD_HID_REPORT_DESC_SIZE),
  HIBYTE(USBD_HID_REPORT_DESC_SIZE),

  /* Endpoint Descriptor (Interrupt IN) */
  0x07,                         /* bLength */
  USB_DESC_TYPE_ENDPOINT,        /* bDescriptorType */
  HID_KEYBOARD_EPIN_ADDR,        /* bEndpointAddress */
  0x03,                         /* bmAttributes: Interrupt */
  0x08, 0x00,                   /* wMaxPacketSize: 8 bytes */
  0x0A                          /* bInterval: 10ms */
};

/* Device Qualifier (not used for FS-only, but required by core API) */
__ALIGN_BEGIN static uint8_t USBD_HID_Keyboard_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC] __ALIGN_END =
{
  USB_LEN_DEV_QUALIFIER_DESC,
  USB_DESC_TYPE_DEVICE_QUALIFIER,
  0x00, 0x02,
  0x00,
  0x00,
  0x00,
  USB_MAX_EP0_SIZE,
  0x01,
  0x00,
};

USBD_ClassTypeDef USBD_HID_Keyboard =
{
  USBD_HID_Keyboard_Init,
  USBD_HID_Keyboard_DeInit,
  USBD_HID_Keyboard_Setup,
  NULL,                 /* EP0_TxSent */
  NULL,                 /* EP0_RxReady */
  USBD_HID_Keyboard_DataIn,
  NULL,                 /* DataOut */
  NULL,                 /* SOF */
  NULL,                 /* IsoINIncomplete */
  NULL,                 /* IsoOUTIncomplete */
  USBD_HID_Keyboard_GetHSCfgDesc,
  USBD_HID_Keyboard_GetFSCfgDesc,
  USBD_HID_Keyboard_GetOtherSpeedCfgDesc,
  USBD_HID_Keyboard_GetDeviceQualifierDesc,
};

static uint8_t USBD_HID_Keyboard_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  (void)cfgidx;

  /* Allocate class data */
  USBD_HID_Keyboard_HandleTypeDef *hhid = (USBD_HID_Keyboard_HandleTypeDef *)USBD_malloc(sizeof(USBD_HID_Keyboard_HandleTypeDef));
  if (hhid == NULL)
  {
    return (uint8_t)USBD_FAIL;
  }
  USBD_memset(hhid, 0, sizeof(USBD_HID_Keyboard_HandleTypeDef));
  pdev->pClassData = hhid;

  /* Open IN endpoint */
  (void)USBD_LL_OpenEP(pdev, HID_KEYBOARD_EPIN_ADDR, USBD_EP_TYPE_INTR, HID_KEYBOARD_REPORT_SIZE);

  /* Prime state */
  hhid->protocol = 1U;
  hhid->idle_state = 0U;
  hhid->alt_setting = 0U;
  hhid->tx_state = 0U;

  return (uint8_t)USBD_OK;
}

static uint8_t USBD_HID_Keyboard_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  (void)cfgidx;

  (void)USBD_LL_CloseEP(pdev, HID_KEYBOARD_EPIN_ADDR);

  if (pdev->pClassData != NULL)
  {
    USBD_free(pdev->pClassData);
    pdev->pClassData = NULL;
  }

  return (uint8_t)USBD_OK;
}

static uint8_t USBD_HID_Keyboard_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
  USBD_HID_Keyboard_HandleTypeDef *hhid = (USBD_HID_Keyboard_HandleTypeDef *)pdev->pClassData;
  uint16_t len = 0U;
  uint8_t *pbuf = NULL;
  static uint8_t report_buf[HID_KEYBOARD_REPORT_SIZE];

  switch (req->bmRequest & USB_REQ_TYPE_MASK)
  {
    case USB_REQ_TYPE_CLASS:
      switch (req->bRequest)
      {
        case HID_REQ_GET_REPORT:
          len = MIN(req->wLength, (uint16_t)sizeof(report_buf));
          (void)USBD_CtlSendData(pdev, report_buf, len);
          break;

        case HID_REQ_SET_REPORT:
          len = MIN(req->wLength, (uint16_t)sizeof(report_buf));
          (void)USBD_CtlPrepareRx(pdev, report_buf, len);
          break;

        case HID_REQ_SET_PROTOCOL:
          hhid->protocol = (uint8_t)(req->wValue);
          break;

        case HID_REQ_GET_PROTOCOL:
          (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->protocol, 1U);
          break;

        case HID_REQ_SET_IDLE:
          hhid->idle_state = (uint8_t)(req->wValue >> 8);
          break;

        case HID_REQ_GET_IDLE:
          (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->idle_state, 1U);
          break;

        default:
          return (uint8_t)USBD_FAIL;
      }
      break;

    case USB_REQ_TYPE_STANDARD:
      switch (req->bRequest)
      {
        case USB_REQ_GET_DESCRIPTOR:
          if ((req->wValue >> 8) == HID_REPORT_DESC)
          {
            len = MIN(USBD_HID_REPORT_DESC_SIZE, req->wLength);
            pbuf = (uint8_t *)HID_Keyboard_ReportDesc;
          }
          else if ((req->wValue >> 8) == HID_DESCRIPTOR_TYPE)
          {
            /* HID descriptor is located at offset 18 in config descriptor */
            len = MIN(9U, req->wLength);
            pbuf = USBD_HID_Keyboard_CfgFSDesc + 18U;
          }
          else
          {
            /* Not handled */
            return (uint8_t)USBD_FAIL;
          }

          (void)USBD_CtlSendData(pdev, pbuf, len);
          break;

        case USB_REQ_GET_INTERFACE:
          (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->alt_setting, 1U);
          break;

        case USB_REQ_SET_INTERFACE:
          hhid->alt_setting = (uint8_t)(req->wValue);
          break;

        default:
          return (uint8_t)USBD_FAIL;
      }
      break;

    default:
      return (uint8_t)USBD_FAIL;
  }

  return (uint8_t)USBD_OK;
}

static uint8_t USBD_HID_Keyboard_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  (void)epnum;

  USBD_HID_Keyboard_HandleTypeDef *hhid = (USBD_HID_Keyboard_HandleTypeDef *)pdev->pClassData;
  if (hhid != NULL)
  {
    hhid->tx_state = 0U;
  }

  return (uint8_t)USBD_OK;
}

uint8_t USBD_HID_Keyboard_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report, uint16_t len)
{
  if (pdev->dev_state != USBD_STATE_CONFIGURED)
  {
    return (uint8_t)USBD_FAIL;
  }

  USBD_HID_Keyboard_HandleTypeDef *hhid = (USBD_HID_Keyboard_HandleTypeDef *)pdev->pClassData;
  if (hhid == NULL)
  {
    return (uint8_t)USBD_FAIL;
  }

  if (hhid->tx_state != 0U)
  {
    return (uint8_t)USBD_BUSY;
  }

  hhid->tx_state = 1U;
  return (uint8_t)USBD_LL_Transmit(pdev, HID_KEYBOARD_EPIN_ADDR, report, len);
}

static uint8_t *USBD_HID_Keyboard_GetFSCfgDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_HID_Keyboard_CfgFSDesc);
  return USBD_HID_Keyboard_CfgFSDesc;
}

static uint8_t *USBD_HID_Keyboard_GetHSCfgDesc(uint16_t *length)
{
  return USBD_HID_Keyboard_GetFSCfgDesc(length);
}

static uint8_t *USBD_HID_Keyboard_GetOtherSpeedCfgDesc(uint16_t *length)
{
  return USBD_HID_Keyboard_GetFSCfgDesc(length);
}

static uint8_t *USBD_HID_Keyboard_GetDeviceQualifierDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_HID_Keyboard_DeviceQualifierDesc);
  return USBD_HID_Keyboard_DeviceQualifierDesc;
}
