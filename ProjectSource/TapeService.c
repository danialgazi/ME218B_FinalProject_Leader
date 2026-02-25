/****************************************************************************
 Module
   TapeService.c

 Revision
   1.0.1

 Description
   This is a template file for implementing flat state machines under the
   Gen2 Events and Services Framework.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 01/15/12 11:12 jec      revisions for Gen2 framework
 11/07/11 11:26 jec      made the queue static
 10/30/11 17:59 jec      fixed references to CurrentEvent in RunTemplateSM()
 10/23/11 18:20 jec      began conversion from SMTemplate.c (02/20/07 rev)
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "TapeService.h"
#include "dbprintf.h"
#include "MotorModule.h"
#include "Motor_HAL.h"

/*----------------------------- Module Defines ----------------------------*/
#define bias_up 105
#define bias_down 95
#define CLAMP(x, lo, hi)  (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))
/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine.They should be functions
   relevant to the behavior of this state machine
 */
static int8_t ApplyBias(int8_t speed, int16_t scalePercent);
void TapeEnable();
void TapeDisable();

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well.
// type of state variable should match htat of enum in header file
static TapeState_t CurrentState;

// with the introduction of Gen2, we need a module level Priority var as well
static uint8_t MyPriority;

static int8_t currentSpeed_left;
static int8_t currentSpeed_right;
static int8_t updatedSpeed_left;
static int8_t updatedSpeed_right;
static int16_t tempLeft;
static int16_t tempRight;
static bool EnableFlag = false;
/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitTapeService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, sets up the initial transition and does any
     other required initialization for this state machine
 Notes

 Author
     J. Edward Carryer, 10/23/11, 18:55
****************************************************************************/
bool InitTapeService(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  // put us into the Initial PseudoState
  CurrentState = InitTapeState;
  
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
     PostTapeService

 Parameters
     EF_Event_t ThisEvent , the event to post to the queue

 Returns
     boolean False if the Enqueue operation failed, True otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:25
****************************************************************************/
bool PostTapeService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunTapeService

 Parameters
   ES_Event_t : the event to process

 Returns
   ES_Event_t, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes
   uses nested switch/case to implement the machine.
 Author
   J. Edward Carryer, 01/15/12, 15:23
****************************************************************************/
ES_Event_t RunTapeService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

  switch (CurrentState)
  {
    case InitTapeState:       
    {
      if (ThisEvent.EventType == ES_INIT)    // only respond to ES_Init
      {
        CurrentState = WaitForEvents;
      }
    }
    break;

   //   ES_MIDDLE_TAPE_ONLY,
   // ES_MIDDLE_RIGHT_TAPE,
   // ES_MIDDLE_LEFT_TAPE,
   // ES_LEFT_TAPE_ONLY,
   // ES_MIDDLE_TAPE_ONLY

    case WaitForEvents:        
    {
      if (EnableFlag) 
      {
        switch (ThisEvent.EventType)
        {
          case ES_MIDDLE_RIGHT_TAPE:  
            DB_printf("Middle and Right tape\n");

            // Grab Current Speed
            currentSpeed_left = GetCommandedSpeed_Left();
            currentSpeed_right = GetCommandedSpeed_Right();

            // Updated Speed with bias -> drifitng left -> Move slightly right
            updatedSpeed_left  = ApplyBias(currentSpeed_left, bias_up);
            updatedSpeed_right = ApplyBias(currentSpeed_right, bias_down);
            
            // Change motor speed with updated values
            MotorEditSpeed(updatedSpeed_left, updatedSpeed_right); 
            
            // Go wait for correction to work
            CurrentState = WaitForMiddleTape;

            break;

          case ES_MIDDLE_LEFT_TAPE:
            DB_printf("Beacon L detected First");

            // Grab Current Speed
            currentSpeed_left = GetCommandedSpeed_Left();
            currentSpeed_right = GetCommandedSpeed_Right();

            // Updated Speed with bias -> drifitng right -> Move slightly left
            updatedSpeed_left  = ApplyBias(currentSpeed_left, bias_down);
            updatedSpeed_right = ApplyBias(currentSpeed_right, bias_up);

            // Change motor speed with updated values
            MotorEditSpeed(updatedSpeed_left, updatedSpeed_right);

            // Go wait for correction to work
            CurrentState = WaitForMiddleTape;
            break;

          case ES_RIGHT_TAPE_ONLY:  
            DB_printf("Middle and Right tape\n");

            // Grab Current Speed
            currentSpeed_left = GetCommandedSpeed_Left();
            currentSpeed_right = GetCommandedSpeed_Right();

            // Updated Speed with bias -> drifitng left -> Move slightly right
            updatedSpeed_left  = ApplyBias(currentSpeed_left, bias_up);
            updatedSpeed_right = ApplyBias(currentSpeed_right, bias_down);

            // Change motor speed with updated values
            MotorEditSpeed(updatedSpeed_left, updatedSpeed_right);

            // Go wait for correction to work
            CurrentState = WaitForMiddleTape;
            break;
          
          case ES_LEFT_TAPE_ONLY:
            DB_printf("Beacon L detected First");

            // Grab Current Speed
            currentSpeed_left = GetCommandedSpeed_Left();
            currentSpeed_right = GetCommandedSpeed_Right();

            // Updated Speed with bias -> drifitng right -> Move slightly left
            updatedSpeed_left  = ApplyBias(currentSpeed_left, bias_down);
            updatedSpeed_right = ApplyBias(currentSpeed_right, bias_up);

            // Change motor speed with updated values
            MotorEditSpeed(updatedSpeed_left, updatedSpeed_right);

            // Go wait for correction to work
            CurrentState = WaitForMiddleTape;
            break;
          
          
          break;

          // repeat cases as required for relevant events
          default:
            ;
        }
      }  // end switch on CurrentEvent
    }
    break;

    case WaitForMiddleTape:
      if (EnableFlag) {
        switch (ThisEvent.EventType)
        {
          case ES_MIDDLE_TAPE_ONLY :  
            DB_printf("Middle Tape\n");

            // Reset to be back to normal speed -> Moving straigh hoepfully
            MotorEditSpeed(currentSpeed_left, currentSpeed_right);

            // Go back to wait for off course events
            CurrentState = WaitForEvents;
            break;
        }
      }
    
    break;
    // repeat state pattern as required for other states
    default:
      ;
  }                                   // end switch on Current State
  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/
static int8_t ApplyBias(int8_t speed, int16_t scalePercent)
{
    int16_t temp = ((int16_t)speed * scalePercent) / 100;
    temp = CLAMP(temp, -100, 100);
    return (int8_t)temp;
}

void TapeEnable() {
  CurrentState = WaitForEvents;
  EnableFlag = true;
}

void TapeDisable() {
  EnableFlag = false;
}