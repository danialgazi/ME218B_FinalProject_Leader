#include <xc.h>
#include <stdint.h>
#include <stdlib.h>
#include "PIC32_SPI_HAL.h" // Keep this if it defines your SPISetup functions

#define MAX_LEDS 8
#define SPI_CHANNEL SPI1

// WS2812B Timing via SPI (Assuming ~3.3MHz SPI Clock)
#define WS0_NIBBLE 0b1000 
#define WS1_NIBBLE 0b1110

// Internal buffer for LED colors (8 LEDs * 3 colors)
static uint8_t leds_buffer[MAX_LEDS * 3];

// --- LOW LEVEL DRIVER ---

void neopixel_init(void) {
    // 1. Configure RB5 as Digital Output
    TRISBbits.TRISB5 = 0; 

    // 2. SPI Setup
    SPISetup_BasicConfig(SPI_SPI1);
    SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);
    
    // Map SDO1 to RB5
    SPISetup_MapSDOutput(SPI_SPI1, SPI_RPB5);
    
    SPISetup_SetBitTime(SPI_SPI1, 300); // Target ~3.3MHz for WS2812 timing
    SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_LO);
    SPISetup_SetActiveEdge(SPI_SPI1, SPI_FIRST_EDGE);
    SPISetup_SetXferWidth(SPI_SPI1, SPI_8BIT);
    SPISetEnhancedBuffer(SPI_SPI1, 0);
    SPISetup_EnableSPI(SPI_SPI1);
    
    // Start clear
    neopixel_clear();
}

static void spi_send(uint8_t b) {
    SPI1BUF = b;
    while (!SPI1STATbits.SPITBE); // Wait for transmit buffer empty
}

static void send_color_byte(uint8_t color) {
    // Encode 8-bit color into 4 SPI bytes (2 bits per nibble)
    for (int i = 7; i >= 1; i -= 2) {
        uint8_t hi = ((color >> i) & 0x01) ? WS1_NIBBLE : WS0_NIBBLE;
        uint8_t lo = ((color >> (i-1)) & 0x01) ? WS1_NIBBLE : WS0_NIBBLE;
        spi_send((hi << 4) | lo);
    }
}

void neopixel_show(void) {
    for (int i = 0; i < MAX_LEDS; i++) {
        send_color_byte(leds_buffer[i*3 + 0]); // G
        send_color_byte(leds_buffer[i*3 + 1]); // R
        send_color_byte(leds_buffer[i*3 + 2]); // B
    }
    // Latch/Reset pulse (>50us)
    for (int i = 0; i < 20; i++) spi_send(0x00);
}

void neopixel_clear(void) {
    for(int i=0; i < MAX_LEDS * 3; i++) leds_buffer[i] = 0;
    neopixel_show();
}

void neopixel_SetPixel(int i, uint8_t g, uint8_t r, uint8_t b) {
    if (i < 0 || i >= MAX_LEDS) return;
    leds_buffer[i*3] = g;
    leds_buffer[i*3 + 1] = r;
    leds_buffer[i*3 + 2] = b;
}

// --- HIGH LEVEL API FOR YOUR OTHER CODE ---
//
//void SetAllToGreen(void) {
//    for (int i = 0; i < MAX_LEDS; i++) {
//        neopixel_SetPixel(i, 255, 0, 0); // (G, R, B)
//    }
//    neopixel_show();
//}
//
//void SetAllToBlue(void) {
//    for (int i = 0; i < MAX_LEDS; i++) {
//        neopixel_SetPixel(i, 0, 0, 255); // (G, R, B)
//    }
//    neopixel_show();
//}
//
//void SetAllOff(void) {
//    neopixel_clear();
//}