#ifndef NEOPIXEL_MODULE_H
#define NEOPIXEL_MODULE_H

#include <stdint.h>

// Initialization - Call this once at the start of main()
void neopixel_init(void);

// Simple one-line color functions
void SetAllToGreen(void);
void SetAllToBlue(void);
void SetAllOff(void);

// Advanced functions (if needed)
void neopixel_SetPixel(int i, uint8_t g, uint8_t r, uint8_t b);
void neopixel_show(void);
void neopixel_clear(void);

#endif