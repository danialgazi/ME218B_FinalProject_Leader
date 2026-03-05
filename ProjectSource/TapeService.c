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
#define CLAMP(x, lo, hi)  (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))

// Forward PD gains 
#define Kp_num  25    // numerator for fixed-point gain
#define Kd_num  25
#define U_MAX 5

#define Gain_den 10   // denominator

// Reverse PD gains
#define KpR_num   35
//#define KpR_num   25 
#define KdR_num   25
#define UR_MAX    5


typedef enum {
  TAPE_DIR_FWD = 0,
  TAPE_DIR_REV = 1
} TapeDir_t;
/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine.They should be functions
   relevant to the behavior of this state machine
 */
void TapeEnable(uint8_t dir);
void TapeDisable();
static bool EventToErr(ES_EventType_t t, int8_t *outErr);
static TapeDir_t TapeDir = TAPE_DIR_FWD;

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

// PD variables
static int8_t baseLeft = 0;
static int8_t baseRight = 0;

static int8_t prevErr = 0;

// Variables for not spamming print
volatile int16_t old_Left = 1000;        // Impossibe inital value
volatile int16_t old_Right = 1000;       // Impossible Inital value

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
  
  DB_printf("In Tape Service: Test \r\n");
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
        if (!EnableFlag) break;

        int8_t err;
        if (!EventToErr(ThisEvent.EventType, &err)) break;

        // update base speeds when centered (prevents drift)
        if (err == 0) {
            baseLeft = GetCommandedSpeed_Left();
            baseRight = GetCommandedSpeed_Right();
            prevErr = 0;
            // Optionally: set exact base (no correction)
            MotorEditSpeed(baseLeft, baseRight);
            break;
        }

        int8_t derr = err - prevErr;
        prevErr = err;
        
        // Select gains based on direction
        int16_t kp = (TapeDir == TAPE_DIR_REV) ? KpR_num : Kp_num;
        int16_t kd = (TapeDir == TAPE_DIR_REV) ? KdR_num : Kd_num;
        int16_t umax = (TapeDir == TAPE_DIR_REV) ? UR_MAX : U_MAX;

        // fixed-point PD: u = (Kp*err + Kd*derr)/den
        int16_t u = (kp * err + kd * derr) / Gain_den;
        // Clamp you to not over correct
        u = CLAMP(u, -umax, umax);
        
        if (TapeDir == TAPE_DIR_REV) {
            u = -u;
        }
        
        int16_t left = (int16_t) baseLeft + u;
        int16_t right = (int16_t) baseRight - u;

        left = CLAMP(left, -100, 100);
        right = CLAMP(right, -100, 100);
        
        // Prevent spamming of motor edit speed
        if (old_Left != left || old_Right != right) {
            MotorEditSpeed((int8_t) left, (int8_t) right);
            
            // Reset variables
            old_Left = left;
            old_Right = right;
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
void TapeEnable(uint8_t dir) {
    CurrentState = WaitForEvents;
    EnableFlag = true;

    // Set direction
    if (dir == 0) {
        TapeDir = TAPE_DIR_FWD;
    } else {
        TapeDir = TAPE_DIR_REV;
    }

    baseLeft = GetCommandedSpeed_Left();
    baseRight = GetCommandedSpeed_Right();

    prevErr = 0;

    // Force first write
    old_Left = 1000;
    old_Right = 1000;
}

void TapeDisable() {
  EnableFlag = false;
}

static bool EventToErr(ES_EventType_t t, int8_t *outErr) {
    switch (t) {
        case ES_LEFT_TAPE_ONLY: *outErr = -2;
            ////DB_printf("In Tape Service: ES_LEFT_TAPE_ONLY\r\n");
            return true;
        case ES_MIDDLE_LEFT_TAPE: *outErr = -1;
            ////DB_printf("In Tape Service: ES_MIDDLE_LEFT_TAPE\r\n");
            return true;
        case ES_MIDDLE_TAPE_ONLY: *outErr = 0;
            //DB_printf("In Tape Service: ES_MIDDLE_TAPE_ONLY\r\n");
            return true;
        case ES_MIDDLE_RIGHT_TAPE: *outErr = +1;
            ////DB_printf("In Tape Service: ES_MIDDLE_RIGHT_TAPE\r\n");
            return true;
        case ES_RIGHT_TAPE_ONLY: *outErr = +2;
            ////DB_printf("In Tape Service: ES_RIGHT_TAPE_ONLY\r\n");
            return true;
        default: return false;
    }
}