// HAL file for LEDs neopixels for our specific project
#include <stdio.h> // For printf
#include <stdlib.h> // For rand() and srand()
#include <time.h>   // For time()
#include <neopixel.h>
#include <NeoPixel_Hal.h>

// ALlow communciation to LED service
#include "ES_Configure.h"
#include "ES_Framework.h"
//#include "LEDServiceFSM.h"

#define MAX_LEDS 8

// logic for timers
int greencolor = 0;
int redcolor = 0;
int bluecolor = 0;

// Call always to initalize
void neopixel_HAL_init(void) {
    neopixel_init();
    neopixel_clear();
    neopixel_show();
    
    // Seed the random number
    //srand(_CP0_GET_COUNT());
}

// call when wanted to egenrate random number
int random_infile(int min, int max) {
    //set max and min between 0 and 255
    int min_val = min;
    int max_val = max;
    int random_number = (rand() % (max_val - min_val + 1)) + min_val;
    // return the randomly generated number
    return random_number;
}


// Call wehn wanting to generate random colors
void SetColor(void) {
    // generate randome value for green red and blue
    greencolor = random_infile(0, 255);
    redcolor = random_infile(0,255);
    bluecolor = random_infile(0,255);
}

// blocking code -> testing
// Call before any input has been detected, in idle state
void PreGameLeds(void) {
    // Set our g,r,b to random color
    SetColor();
    
    // loop through once and change all leds to same random colour
    for (int i = 0; i < MAX_LEDS; i++ ) {
        neopixel_clear();
        neopixel_SetPixel(i, greencolor, redcolor, bluecolor);
        neopixel_show();
        // mydelay(50000000);
    }
}

// pregame LED set function:
void PreGameLeds_Step(void) {
    SetColor();
   
    static int i = 0;
    
    neopixel_clear();
    neopixel_SetPixel(i, greencolor, redcolor, bluecolor);
    neopixel_show();
    if (i < MAX_LEDS) {
        i++;
    } else {
        i = 0;
    }
}

// Helpers to Set LEDs to same color
void SetAllToRed(void) {
    // Clear previous chain
    neopixel_clear();
    // Loop through once and set everything to yellow
    for (int i = 0; i < MAX_LEDS; i++) {
        neopixel_SetPixel(i, 0, 255, 0);
    }
    // Once everythig set then show
    neopixel_show();
    neopixel_clear();
}

void SetAllToGreen(void) {
    // Clear previous chain
    neopixel_clear();
    // Loop through once and set everything to yellow
    for (int i = 0; i < MAX_LEDS; i++) {
        neopixel_SetPixel(i, 255, 0, 0);
    }
    // Once everythig set then show
    neopixel_show();
    neopixel_clear();
}

void SetAllToYellow(void) {
    // Clear previous chain
    neopixel_clear();
    // Loop through once and set everything to yellow
    for (int i = 0; i < MAX_LEDS; i++) {
        neopixel_SetPixel(i, 255, 255, 0);
    }
    // Once everythig set then show
    neopixel_show();
    neopixel_clear();
}

// Call when in game (calling two random plugs)
void InGameLeds(int a, int b) {
    neopixel_clear();
    neopixel_SetPixel(a, 0, 0, 255);
    neopixel_SetPixel(b, 0, 0, 255);
    neopixel_show();
}
