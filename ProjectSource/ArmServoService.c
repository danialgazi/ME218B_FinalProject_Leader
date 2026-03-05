/****************************************************************************
 Module
   ArmServoService.c

 Revision
   1.0.1

 Description
   This is a file for implementing a servo speed control service under the
   Gen2 Events and Services Framework.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 01/16/12 09:58 jec      began conversion from TemplateServiceFSM.c
 03/03/26 23:03 DA       Creation of ArmServoService.c
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ArmServoService.h"
#include "Servo_HAL.h"
#include <stdlib.h> // <-- ADD THIS for abs()

/*----------------------------- Module Defines ----------------------------*/
#define DEADBAND_ANGLE 2   // [degrees] allowable error, to filter noise
#define SLOW_ZONE      10  // [degrees] dist from target angle before starting to slow down
#define MAX_SPEED      5  // [degrees/tick] = degrees per timeout (100 ms)
#define SLOW_SPEED     1   // speed to turn servo while in slow zone
#define SPEED_TIMER_PERIOD 60  // [ms], timer period

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/

/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;

static int16_t targetAngle = 0;
static int16_t currentAngle = 0;
static int16_t currentSpeed = 0;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitArmServoService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
 Notes

 Author
     J. Edward Carryer, 01/16/12, 10:00
****************************************************************************/
bool InitArmServoService(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  /********************************************
   in here you write your initialization code
   *******************************************/
  DB_printf("Arm Servo \r\n");
  servoInit();

  // post the initial transition event
  ThisEvent.EventType = ES_INIT;
  if (ES_PostToService(MyPriority, ThisEvent) == true)
  {
    return true;
  }
  else
  {
    return false;
  }
}

/****************************************************************************
 Function
     PostArmServoService

 Parameters
     EF_Event_t ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:25
****************************************************************************/
bool PostArmServoService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunArmServoService

 Parameters
   ES_Event_t : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes

 Author
   Dani Algazi, 3/04/26, 00:56
****************************************************************************/
ES_Event_t RunArmServoService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
  /********************************************
   in here you write your service code
   *******************************************/

  switch(ThisEvent.EventType) {
    case ES_NEW_SERVO_ANGLE_REQUESTED: 
    {
      targetAngle = ThisEvent.EventParam;
      ES_Timer_InitTimer(SERVO_SPEED_TIMER, SPEED_TIMER_PERIOD);
    }
    break;

    case ES_TIMEOUT:    // Speed timer expires
    {
      if (ThisEvent.EventParam == SERVO_SPEED_TIMER) {
        int16_t angleDiff = targetAngle - currentAngle;
        uint16_t absDiff = abs(angleDiff);
        int8_t dir = (angleDiff > 0) ? 1: -1;  // direction = 1 if diff > 0, -1 if diff < 0

        if (absDiff > SLOW_ZONE) {  // far from slow zone -> speed up
          currentSpeed += 1;
        } else {                    // within slow zone -> slow down
          // Stop if within deadband
          if (absDiff < DEADBAND_ANGLE) {
            currentSpeed = 0;
            break;       // exit early and don't restart timer
          } else {
            currentSpeed -= 1;
            if (currentSpeed < SLOW_SPEED) currentSpeed = SLOW_SPEED;
          }
        }
        // Cap speed to maximum and to never exceed error
        if (currentSpeed > MAX_SPEED) currentSpeed = MAX_SPEED;
        if (currentSpeed > absDiff) currentSpeed = absDiff;

        // Set the speed with sign
        currentAngle += dir * currentSpeed;

        // Tell the servo to move to the angle
        servoSetAngle(SERVO_ARM, currentAngle);  // speed up

        // Restart the timer
        ES_Timer_InitTimer(SERVO_SPEED_TIMER, SPEED_TIMER_PERIOD);
      }
      break;

      default:
        ;
    }
  }

  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

