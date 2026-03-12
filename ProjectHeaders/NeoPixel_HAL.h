#ifndef NeoPixel_HAL_H
#define NeoPixel_HAL_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

#include <xc.h>

void neopixel_HAL_init(void);
int random_infile(int min, int max);
void SetColor(void);
void PreGameLeds(void);
void PreGameLeds_Step(void);
void SetAllToRed(void);
void SetAllToGreen(void);
void SetAllToYellow(void);
void InGameLeds(int a, int b);
void WrongInput(void);


#endif /* ServTemplate_H */