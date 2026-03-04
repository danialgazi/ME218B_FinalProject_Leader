/****************************************************************************

  Header file for Arm Servo Service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef ServArmServo_H
#define ServArmServo_H

#include "ES_Types.h"

// Public Function Prototypes

bool InitArmServoService(uint8_t Priority);
bool PostArmServoService(ES_Event_t ThisEvent);
ES_Event_t RunArmServoService(ES_Event_t ThisEvent);

#endif /* ServArmServo_H */

