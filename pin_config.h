#pragma once
// T3CAN-P4-PROMAX custom PCB using the Waveshare ESP32-P4-Module-32MB
// (SKU 32604, ordinary non-U module). The module contains the ESP32-P4 and
// ESP32-C6; the Hosted/SDIO signals below are module-internal connections.
#define CAN_BODY_TX 20
#define CAN_BODY_RX 21
#define CAN_CHASSIS_TX 22
#define CAN_CHASSIS_RX 23
#define CAN_PARTY_TX 26
#define CAN_PARTY_RX 27
#define HOSTED_CLK 18
#define HOSTED_CMD 19
#define HOSTED_D0 14
#define HOSTED_D1 15
#define HOSTED_D2 16
#define HOSTED_D3 17
#define HOSTED_RESET 54
#ifndef P4CAN_HOSTED_C5
#define HOSTED_C6_BOOT 6
#endif
// V3.2-PRO onboard blue status LED (LED4, active-high via 1k resistor to GND)
#ifndef SYS_STATUS_LED_GPIO
#define SYS_STATUS_LED_GPIO 28
#endif
