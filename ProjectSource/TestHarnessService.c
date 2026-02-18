/****************************************************************************
 Module
   TestHarnessService.c

 Revision
   1.0.1

 Description
   This is a Test Harness file for implementing a simple service under the
   Gen2 Events and Services Framework.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 01/16/12 09:58 jec      began conversion from TemplateFSM.c
 02/16/26 18:24 DA       Converted to TestHarnessService for ME218B project
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "TestHarnessService.h"
#include "dbprintf.h"
#include "Motor_HAL.h"

/*----------------------------- Module Defines ----------------------------*/

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/

/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitTestHarnessService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
 Notes

 Author
     Dani Algazi, 2/16/26, 11:51
****************************************************************************/
bool InitTestHarnessService(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  /********************************************
   in here you write your initialization code
   *******************************************/

  // Init the motors
  motorInit();
  
  // When doing testing, it is useful to announce just which program
  // is running.
  clrScrn();
  puts("\rStarting Test Harness for \r");
  DB_printf( "ME 218b Final Project \r\n");
  DB_printf( "compiled at %s on %s\n", __TIME__, __DATE__);
  DB_printf( "\n\r\n");
  DB_printf( "Press 'f' to drive forward at full speed \n\r");
  DB_printf( "Press 'h' to drive forward at half speed \n\r");
  DB_printf( "Press 'b' to drive backward at full speed \n\r");
  DB_printf( "Press 'v' to drive backward at half speed \n\r");
  DB_printf( "Press 'c' to drive clockwise \n\r");
  DB_printf( "Press 't' drive counter-clockwise \n\r");
  DB_printf( "Press 's' to stop motors \n\r");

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
     PostTestHarnessService

 Parameters
     EF_Event_t ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     Dani Algazi, 2/16/26, 11:51
****************************************************************************/
bool PostTestHarnessService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunTestHarnessService

 Parameters
   ES_Event_t : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes

 Author
   Dani Algazi, 2/16/26, 11:51
****************************************************************************/
ES_Event_t RunTestHarnessService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
  /********************************************
   in here you write your service code
   *******************************************/
  switch(ThisEvent.EventType)
  {
    case ES_NEW_KEY:
    {
      // -------- Drive Motor Tests ---------
      if (ThisEvent.EventParam == 'f') {           // FWD full speed
        motorSetSpeed(MOTOR_LEFT, 100);
        motorSetSpeed(MOTOR_RIGHT, 100);
        DB_printf("Drive forward @ full speed \n");
      } else if (ThisEvent.EventParam == 'h') {    // FWD half speed
        motorSetSpeed(MOTOR_LEFT, 50);
        motorSetSpeed(MOTOR_RIGHT, 50);
        DB_printf("Drive forward @ half speed \n");
      } else if (ThisEvent.EventParam == 'b') {    // Reverse full speed
        motorSetSpeed(MOTOR_LEFT, -100);
        motorSetSpeed(MOTOR_RIGHT, -100);
        DB_printf("Drive reverse @ full speed \n");
      } else if (ThisEvent.EventParam == 'v') {    // Reverse half speed
        motorSetSpeed(MOTOR_LEFT, -50);
        motorSetSpeed(MOTOR_RIGHT, -50);
        DB_printf("Drive reverse @ half speed \n");
      } else if (ThisEvent.EventParam == 'c') {    // Rotate clockwise
        motorSetSpeed(MOTOR_LEFT, 100);
        motorSetSpeed(MOTOR_RIGHT, -100);
        DB_printf("Rotate CW \n");
      } else if (ThisEvent.EventParam == 't') {    // Rotate counter-clockwise
        motorSetSpeed(MOTOR_LEFT, -100);
        motorSetSpeed(MOTOR_RIGHT, 100);
        DB_printf("Rotate CCW \n");
      } else if (ThisEvent.EventParam == 's') {    // Stop drive motors
        motorSetSpeed(MOTOR_LEFT, 0);
        motorSetSpeed(MOTOR_RIGHT, 0);
        DB_printf("Stop drive motors \n");
      }
    }
    break;

    default:
      ;
    break;
  }

  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

