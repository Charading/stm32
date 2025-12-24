#ifndef __USBD_HID_KEYBOARD_H
#define __USBD_HID_KEYBOARD_H

#ifdef __cplusplus
extern "C" {
#endif

#include "usbd_def.h"

/* Interrupt IN endpoint address for HID keyboard */
#define HID_KEYBOARD_EPIN_ADDR  0x81U

/* Boot keyboard reports are 8 bytes: modifier, reserved, 6 keycodes */
#define HID_KEYBOARD_REPORT_SIZE 8U

extern USBD_ClassTypeDef USBD_HID_Keyboard;

uint8_t USBD_HID_Keyboard_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* __USBD_HID_KEYBOARD_H */
