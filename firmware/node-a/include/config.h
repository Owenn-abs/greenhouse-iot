#pragma once

// 1 simulates Zone 1 soil and allows one automatic pump run per boot.
// Both builds use real water readings and drive the pump and fan pins.
#ifndef GH_DEMO_MODE
#define GH_DEMO_MODE 1
#endif
#if GH_DEMO_MODE != 0 && GH_DEMO_MODE != 1
#error "GH_DEMO_MODE must be 0 or 1"
#endif

// ESP32 GPIO numbers shared by MKE-K01 and Yolo UNO.
#define GH_PIN_TRIG 6
#define GH_PIN_ECHO 7

#define GH_PIN_SDA 11
#define GH_PIN_SCL 12

#define GH_PIN_RS485_TX 17
#define GH_PIN_RS485_RX 18

#define GH_PIN_SOIL 4
#define GH_PIN_PUMP 9
#define GH_PIN_FAN 10

// BH1750 on I2C and SHT40-58 on Modbus RTU.
#define GH_LIGHT_ADDRESS 0x23
#define GH_PROBE_BAUD 4800
#define GH_PROBE_ADDRESS 1

// Distances from the ultrasonic sensor to the water surface.
#define GH_FULL_CM 5.0f
#define GH_EMPTY_CM 50.0f
#define GH_REFILL_CM 35.0f       // Refill reminder only.
#define GH_MIN_WATER_PCT 20.0f   // Stop irrigation below this level.

// Zone 1 soil sensor. Set both calibration points to -1 to disable conversion.
#define GH_SOIL_CONNECTED 1
#define GH_DRY_ADC 2800
#define GH_WET_ADC 2000
#define GH_SOIL_WET_MIN_ADC 1900 // Report 100% from here through GH_WET_ADC.
#define GH_SOIL_AIR_ADC 3500     // Treat readings at or above this value as air.
