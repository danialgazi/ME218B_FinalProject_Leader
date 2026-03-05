// Modue that contains all of the motor controls for the robot

/****************************************************************************
 Module
    MotorModule.c

 Revision
   1.0.1

 Description
   Motor HAL for simplifying motor direction, speed, etc. in other functions

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 02/16/26 11:53 DA       Creation of HAL
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "Motor_HAL.h"
#include "MotorModule.h"
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "dbprintf.h"
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/attribs.h>
#include <xc.h>

/*----------------------------- Module Defines ----------------------------*/
#define TICKS_PER_REV 150 // Needs to be updated
#define M_PI 3.1415926535897932384
#define WHEEL_DIAMETER_MM 80
#define TRACK_WIDTH_MM 280 // 280 mm is measured distance between inner part of the two wheels.

// Set the timers
#define DistanceTimer 7

#define PBCLK_HZ          20000000UL   // peripheral clock
#define T3_PRESCALER      1UL          // if TCKPS=0 => 1:1
#define PULSES_PER_REV    512UL          // 512 pulese per revolution


#define ENC_KP_NUM   12     // start here, tune 1..6
#define ENC_KP_DEN   1
#define ENC_CORR_MAX 12

#define CLAMP(x, lo, hi)  (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))

/*---------------------------- Module Functions ---------------------------*/

/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
 */
 /* --------------------------- Private Module Functions ----------------------------*/
static void moveDistance_mm(uint32_t distance_angle, bool turning);
static uint32_t mmToTicks(uint32_t distance_mm);
static uint32_t rotationDegToTicks(uint32_t angle_deg);


/*------------------------------ Necesaary stuff for getting Speed ------------------------*/
int8_t GetCommandedSpeed_Left();
int8_t GetCommandedSpeed_Right();


// Variable for tape service to understand speed
int8_t CommandedSpeed_Left;
int8_t CommandedSpeed_Right;
bool active = false; // bool for allowing run service to go


/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;

static uint8_t TimerFreq = 10;    // Fast for stopping precision
//static uint32_t GearRatio = 5.9;    // Gear Ratio on our motor

// varaibles for converting ticks into time
static int32_t Local_RightTicks = 0;
static int32_t Local_LeftTicks = 0;

static int32_t PrevLeftTicks = 0;
static int32_t PrevRightTicks = 0;
static int8_t ReverseBaseSpeed = 0;

static int32_t avg_Ticks = 0;


static int32_t targetTicks = 0;       // Target amount of ticks based on x distance in mm
//bool active = false; // bool for allowing run service to go



/*----------------------------- Public Module Functions  ----------------------------*/

void MotorStop() 
    {
        //DB_printf("In Motor Module: STOP\r\n");
        
        // Set Speeds to 0
        motorSetSpeed(MOTOR_LEFT, 0);
        motorSetSpeed(MOTOR_RIGHT, 0);

        // Set commanded speed to be equal
        CommandedSpeed_Left = CommandedSpeed_Right = 0;
        
        //Set Active to false because if we stop we command to stop then we should no longer be trying to calcualte distance
        active = false;
    }

    // Note if traveling backwards, person needs to write a negative value into it 
void MotorEditSpeed(int8_t speed_left, int8_t speed_right)
    {
        //DB_printf("In Motor Module: Changing MotorSpeed\r\n");
        //DB_printf("In Motor Module | speed left:%d speed right:%d\n\r",
            //speed_left, speed_right);
        
        // Set spees
        motorSetSpeed(MOTOR_LEFT, speed_left);
        motorSetSpeed(MOTOR_RIGHT, speed_right);

        // Set commanded speed to thier correspond speed
        CommandedSpeed_Left = speed_left;
        CommandedSpeed_Right = speed_right;
    }

    // Distance should be in mm
void MotorMoveForward(uint32_t distance, int8_t speed) 
    {
        //DB_printf("In Motor Module: Move FOrward\r\n");
        
        if (distance != 0) {    // Code to run continousy 
            // Start the calcuation to get distance
            moveDistance_mm(distance, false);
        }

        // Set Speeds to both go forwards
        motorSetSpeed(MOTOR_LEFT, speed);
        motorSetSpeed(MOTOR_RIGHT, speed);

        // Set commanded speed to be equal
        CommandedSpeed_Left = CommandedSpeed_Right = speed;
}

void MotorMoveBackwardStraight(uint32_t distance_mm, int8_t speed) {
    //DB_printf("In Motor Module: Move Backward Straight\r\n");

    // optional distance setup (reuse your distance timer/targetTicks)
//    if (distance_mm != 0) {
    moveDistance_mm(distance_mm, false);
    active = true; // IMPORTANT: actually enable distance completion
//    }

    // reset encoder deltas for straightening
    uint32_t PrevLeftTicks = Encoder_LeftTicks();
    uint32_t PrevRightTicks = Encoder_RightTicks();

//    ReverseStraightActive = true;

    // base reverse command (negative)
    ReverseBaseSpeed = -abs(speed);

    // start moving
    MotorEditSpeed(ReverseBaseSpeed, ReverseBaseSpeed);

    // kick the periodic loop
    ES_Timer_InitTimer(DistanceTimer, TimerFreq);
}

void MotorMoveBackward(uint32_t distance, int8_t speed) 
    {
        //DB_printf("In Motor Module: Move Backward\r\n");
        
        if (distance != 0) {    // Distance = 0 = Code to run continousy 
            // Start the calcuation to get distance
            moveDistance_mm(distance, false);
        }

        // Set Speeds to both go backwards
        motorSetSpeed(MOTOR_LEFT, -speed);
        motorSetSpeed(MOTOR_RIGHT, -speed);

        // Set commanded speed to be equal
        CommandedSpeed_Left = CommandedSpeed_Right = -speed;
    }

 void MotorRotateCW(uint32_t angle, int8_t speed) 
    {
        //DB_printf("In Motor Module: Move Rotate CW\r\n");
        
        if (angle != 0) {    // Angle = 0 = Code to run continousy 
            // Start the calcuation to get distance
            moveDistance_mm(angle, true);
        }
        
        // Set Speeds to have left foreward and right backwards
        motorSetSpeed(MOTOR_LEFT, speed);
        motorSetSpeed(MOTOR_RIGHT, -speed);

        // Set commanded speed to be equal
        CommandedSpeed_Left = speed;
        CommandedSpeed_Right = -speed;
                
    }   

 void MotorRotateCCW(uint32_t angle, int8_t speed) 
    {
        //DB_printf("In Motor Module: Rotate CCW\r\n");


        if (angle != 0) {    // Angle = 0 = Code to run continousy  
            // Start the calcuation to get distance
            moveDistance_mm(angle, true);
        }

        // Set Speeds to have right foreward and left backwards
        motorSetSpeed(MOTOR_LEFT, -speed);
        motorSetSpeed(MOTOR_RIGHT, speed);

        // Set commanded speed to be equal
        CommandedSpeed_Left = -speed;
        CommandedSpeed_Right = speed;
    }   







/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitTemplateService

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
bool InitMotorModuleService(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  
  ////DB_printf("Motor Module\n");
  
  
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
     PostTemplateService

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
bool PostMotorModuleService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunTemplateService

 Parameters
   ES_Event_t : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes

 Author
   J. Edward Carryer, 01/15/12, 15:23
****************************************************************************/
ES_Event_t RunMotorModuleService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
  
  switch (ThisEvent.EventType)
      {
        case ES_TIMEOUT:  // Timer passsed, chec continously
        {
          if (active) {
            // --- Reverse straightening loop ---
            int32_t L = Encoder_LeftTicks();
            int32_t R = Encoder_RightTicks();

            int32_t dL = L - PrevLeftTicks;
            int32_t dR = R - PrevRightTicks;

            PrevLeftTicks = L;
            PrevRightTicks = R;

            int32_t e = dL - dR; // + means left moved more than right in this interval

            int32_t corr = (ENC_KP_NUM * e) / ENC_KP_DEN;
            corr = CLAMP(corr, -ENC_CORR_MAX, ENC_CORR_MAX);

            int16_t leftCmd = (int16_t) ReverseBaseSpeed - corr;
            int16_t rightCmd = (int16_t) ReverseBaseSpeed + corr;

            leftCmd = CLAMP(leftCmd, -100, 100);
            rightCmd = CLAMP(rightCmd, -100, 100);

            MotorEditSpeed((int8_t) leftCmd, (int8_t) rightCmd);
        }
            //DB_printf("In Motor Module: Run Function is Active\r\n");
            Local_RightTicks = Encoder_RightTicks();
            Local_LeftTicks = Encoder_LeftTicks();    


            avg_Ticks = (abs(Local_RightTicks) + abs(Local_LeftTicks)) / 2;


            if (avg_Ticks >= targetTicks) {
                // Stop motors
                //DB_printf("In Motor Module: Run Function : AVG_TICKs = target Ticks \r\n");
                MotorStop();

                // Turn off loop
                active = false;

                // Post to services that need it -> post ES_DISTANCE_MET
                ES_Event_t DistanceDone = {.EventType = ES_DISTANCE_MET, .EventParam = 0};
                PostGamePlayHSM(DistanceDone);
                // Post

                break;
            }

            // Restart timer 
            ES_Timer_InitTimer(DistanceTimer, TimerFreq);         
        }
      }
  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/
static void moveDistance_mm(uint32_t distance_angle, bool turning)
{
    // Stop Motors first
    MotorStop();

    // Reset Encoders
    Encoder_Reset();

    // Allow the run service to start
    active = true;

    if (turning == false) {
        // Calaculte targegt distance in terms of ticks
        targetTicks = mmToTicks(distance_angle);
    } else {
        // distance here is just the angle
        targetTicks = rotationDegToTicks(distance_angle);
    }

    // Start Timer to contoiously check in Run function
    ES_Timer_InitTimer(DistanceTimer, TimerFreq);  
}


static uint32_t mmToTicks(uint32_t distance_mm) 
{
    uint32_t denom = (uint32_t)(M_PI * WHEEL_DIAMETER_MM);
    return (distance_mm * TICKS_PER_REV + denom/2) / denom;
}


static uint32_t rotationDegToTicks(uint32_t angle_deg)
{
    return (angle_deg * TRACK_WIDTH_MM * TICKS_PER_REV)
           / (360 * WHEEL_DIAMETER_MM); 
}


int8_t GetCommandedSpeed_Left()
{
    return CommandedSpeed_Left;
}

int8_t GetCommandedSpeed_Right()
{
    return CommandedSpeed_Right;
}
