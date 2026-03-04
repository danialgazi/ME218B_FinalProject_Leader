/****************************************************************************
 Module
   GameTapeFSM.c

 Revision
   2.0.1

 Description
   This is a template file for implementing state machines.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 02/27/17 09:48 jec      another correction to re-assign both CurrentEvent
                         and ReturnEvent to the result of the During function
                         this eliminates the need for the prior fix and allows
                         the during function to-remap an event that will be
                         processed at a higher level.
 02/20/17 10:14 jec      correction to Run function to correctly assign 
                         ReturnEvent in the situation where a lower level
                         machine consumed an event.
 02/03/16 12:38 jec      updated comments to reflect changes made in '14 & '15
                         converted unsigned char to bool where appropriate
                         spelling changes on true (was True) to match standard
                         removed local var used for debugger visibility in 'C32
                         commented out references to Start & RunLowerLevelSM so
                         that this can compile. 
 02/07/13 21:00 jec      corrections to return variable (should have been
                         ReturnEvent, not CurrentEvent) and several EV_xxx
                         event names that were left over from the old version
 02/08/12 09:56 jec      revisions for the Events and Services Framework Gen2
 02/13/10 14:29 jec      revised Start and run to add new kind of entry function
                         to make implementing history entry cleaner
 02/13/10 12:29 jec      added NewEvent local variable to During function and
                         comments about using either it or Event as the return
 02/11/10 15:54 jec      more revised comments, removing last comment in during
                         function that belongs in the run function
 02/09/10 17:21 jec      updated comments about internal transitions on During funtion
 02/18/09 10:14 jec      removed redundant call to RunLowerlevelSM in EV_Entry
                         processing in During function
 02/20/07 21:37 jec      converted to use enumerated type for events & states
 02/13/05 19:38 jec      added support for self-transitions, reworked
                         to eliminate repeated transition code
 02/11/05 16:54 jec      converted to implment hierarchy explicitly
 02/25/03 10:32 jec      converted to take a passed event parameter
 02/18/99 10:19 jec      built template from MasterMachine.c
 02/14/99 10:34 jec      Began Coding
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// Basic includes for a program using the Events and Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include <stdbool.h>
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "GamePlayHSM.h"
#include "GameTapeFSM.h"
#include "MotorModule.h"
#include "TapeService.h"
#include "dbprintf.h"
#include "Servo_HAL.h"
#include "ArmServoService.h"

/*----------------------------- Module Defines ----------------------------*/
// define constants for the states for this machine
// and any other local defines

#define ENTRY_STATE GT_MOVE_FWD
#define MOTOR_SET_SPEED 30
// Initalize timers
#define DISPENSING_TIMER 6
#define DISPENSING_TIME 5000     // 5 seconds

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine, things like during
   functions, entry & exit functions.They should be functions relevant to the
   behavior of this state machine
*/
//static ES_Event_t DuringStateOne( ES_Event_t Event);

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well
static GameTapeState_t CurrentState;

static uint8_t buckets = 0;   // Current Bucket Count returns # of tape buckets completed // CUrrent Tape bucket we are on
static uint8_t LJunctionsSeen = 0; // number of L junction (i.e junctions where once you turn you have a direct line of sight of the bucket)
static bool returning = false;    // Bool for whether we are going to or returning from the bucket
static bool FirstT = true;       // BOol for which T junction we are on when moving backwards
static uint8_t Stage = 1;        // Stage of FSM (i.e which event is suppose to happen)

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
    RunGameTapeFSM

 Parameters
   ES_Event_t: the event to process

 Returns
   ES_Event_t: an event to return

 Description
   add your description here
 Notes
   uses nested switch/case to implement the machine.
 Author
   J. Edward Carryer, 2/11/05, 10:45AM
****************************************************************************/
ES_Event_t RunGameTapeFSM ( ES_Event_t CurrentEvent )
{
   bool MakeTransition = false;/* are we making a state transition? */
   GameTapeState_t NextState = CurrentState;
   ES_Event_t EntryEventKind = { ES_ENTRY, 0 };// default to normal entry to new state
   ES_Event_t ReturnEvent = CurrentEvent; // assume we are not consuming event

   switch ( CurrentState )
   {
       case GT_MOVE_FWD : 
         DB_printf("In GameTape: GT_MOVE_FWD\r\n");

         if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
         {
            switch (CurrentEvent.EventType)
            {
              case ES_ENTRY:
                DB_printf("In GameTape: GT_MOVE_FWD: ES_ENTRY\r\n");
                // Move Forward Contioulsy
                MotorMoveForward(0, MOTOR_SET_SPEED);  // (angle, speed)

                // Enable Tape Follow
                TapeEnable(0);
                break;

              // At first junction right out of dispenser
              case ES_BACK_RIGHT_DETECTED :
                DB_printf("In GameTape: GT_MOVE_FWD: ES_BACK_RIGHT_DETECTED\r\n");
                // If not on first bucket
                if (Stage == 1) {
                    if (buckets != 1) {
                      MotorStop();
                      NextState = GT_ROTATING_CW_90;
                      MakeTransition = true;
                      ReturnEvent.EventType = ES_NO_EVENT;
                    
                      // INcrement stage
                      Stage += 1;
                    }
                }
                break;
              
              // at junction righ before bucket
              case ES_BACK_LEFT_DETECTED :
                DB_printf("In GameTape: GT_MOVE_FWD: ES_BACK_LEFT_DETECTED\r\n");
                if (Stage == 3) {
                    if (LJunctionsSeen == 0){
                      DB_printf("In GameTape: GT_MOVE_FWD: ES_BACK_LEFT_DETECTED: LJunctionsSeen = 0\r\n");
                      // Bucket 3 since its first L junction
                      MotorStop();
                      // Increment variable to let system deal with it next time.
                      LJunctionsSeen += 1;
                      NextState = GT_ROTATING_CCW_90;
                      MakeTransition = true;
                      ReturnEvent.EventType = ES_NO_EVENT;
                      
                      // INcrement stage
                      Stage += 1;
                      break;
                      }

                    // Bucket 5
                    if (LJunctionsSeen == 1 && buckets == 3){
                      DB_printf("In GameTape: GT_MOVE_FWD: ES_BACK_LEFT_DETECTED: LJunctionsSeen = 1\r\n");
                      // Bucket 3 since its first L junction
                      MotorStop();
                      // Increment variable to let system deal with it next time.
                      LJunctionsSeen = 0;
                      NextState = GT_ROTATING_CCW_90;										;
                      MakeTransition = true;
                      ReturnEvent.EventType = ES_NO_EVENT;
                    }
                    // INcrement stage
                    Stage += 1;
                }
                break;


              case ES_TJUNCTION:
                DB_printf("In GameTape: GT_MOVE_FWD: ES_TJUNCTION\r\n");
                if (Stage == 1 || Stage == 5) {
                    MotorStop();

                    NextState = GT_DISPENSING;
                    MakeTransition = true;
                    ReturnEvent.EventType = ES_NO_EVENT;
                    
                    // Increase stage
                    if (Stage == 1) {
                        Stage = 6;
                    } else {
                        Stage += 1;
                    }
                }
                break;

              case ES_EXIT:
                DB_printf("In GameTape: GT_MOVE_FWD: ES_EXIT\r\n");
                // Turn Off Tape Follow Service
                TapeDisable();
                break;
            }
         }
       break;

      case GT_ROTATING_CW_90 :   
        DB_printf("In GameTape: GT_ROTATING_CW_90\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              DB_printf("In GameTape: GT_ROTATING_CW_90: ES_ENTRY\r\n");
              // Rotate Clockwise contiously
              MotorRotateCW(0, MOTOR_SET_SPEED); // (angle, speed)
              break;

            case ES_MIDDLE_TAPE_ONLY:
              DB_printf("In GameTape: GT_ROTATING_CW_90: ES_MIDDLE_TAPE_ONLY\r\n");
              MotorStop();

              if (returning == false) 
              {
                NextState = GT_MOVE_FWD;
              } else {
                NextState = GT_MOVE_BACKWARDS;
              }
              MakeTransition = true;
              ReturnEvent.EventType = ES_NO_EVENT;
              
              // INcrement stage
              Stage += 1;
			  break;
            
            case ES_EXIT:
              break;
          }
        }
        break;

      case GT_ROTATING_CCW_90 :   
        DB_printf("In GameTape: GT_ROTATING_CCW_90\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              DB_printf("In GameTape: GT_ROTATING_CCW_90: ES_ENTRY\r\n");
              // Rotate Clockwise contiously
              MotorRotateCCW(0, MOTOR_SET_SPEED); // (angle, speed)
              break;

            case ES_MIDDLE_TAPE_ONLY:
              DB_printf("In GameTape: GT_ROTATING_CCW_90: ES_MIDDLE_TAPE_ONLY\r\n");
              MotorStop();

              if (returning == false) 
              {
                NextState = GT_MOVE_FWD;
              } else {
                // if On return path, this is last step before being in position for COllect Coal
                // Increement Buckets compelted
                //IncreaseBucketCount();

                //PostExitCondtion
                PostGamePlayHSM((ES_Event_t){ ES_TAPE_BUCKET_DONE, 0 });
                ReturnEvent.EventType = ES_NO_EVENT;
                break;

              }
              MakeTransition = true;
              ReturnEvent.EventType = ES_NO_EVENT;

              // INcrement stage
              Stage += 1;
              break;
              
            case ES_EXIT:
              break;
                         
          }
        }
        break;


      case GT_DISPENSING :
        DB_printf("In GameTape: GT_DISPENSING\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              DB_printf("In GameTape: GT_DISPENSING : ES_ENTRY\r\n");
              MotorStop();
              // Move dispensing Arm to dispensing angle
              ES_Event_t ServoArmTestEvent;
              ServoArmTestEvent.EventType = ES_NEW_SERVO_ANGLE_REQUESTED;
              ServoArmTestEvent.EventParam = 180;
              PostArmServoService(ServoArmTestEvent);
              DB_printf("\n\rIn GameTape: Moving Arm to 180\n\r");
              // We are now going to return
              returning = true;

              //Start Dispensing timer
              ES_Timer_InitTimer(DISPENSING_TIMER, DISPENSING_TIME); 
              break;


            case ES_TIMEOUT:
              DB_printf("\n\r\n");
              DB_printf("In GameTape: GT_DISPENSING : ES_TIMEOUT\r\n");
              if (CurrentEvent.EventParam == DISPENSING_TIMER) {
                MotorStop();
                NextState = GT_MOVE_BACKWARDS;
                MakeTransition = true;
                ReturnEvent.EventType = ES_NO_EVENT;
              }
              // INcrement stage
              Stage += 1;
              break;
            
            case ES_EXIT:
              break;
          }
        }
        break;

      case GT_MOVE_BACKWARDS :     
         DB_printf("In GameTape: MOVE_BACKWARDS\r\n");
         if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
         {
            switch (CurrentEvent.EventType)
            {
              case ES_ENTRY : 
                DB_printf("In GameTape: MOVE_BACKWARDS: ES_ENTRY\r\n");
                // Enable Tape FOllow
                //TapeEnable(1);
                
                // Movebackwards X mm -> MotorMoveBackward(uint32_t distance, int8_t speed) 
                MotorMoveBackward(0, MOTOR_SET_SPEED); // (distance, speed)
                break;
              
              case ES_TJUNCTION:
                DB_printf("In GameTape: MOVE_BACKWARDS : ES_TJUNCTION\r\n");
                
                // Make sure it isnt bucket 1.
                if (buckets != 1) {
                    MotorStop();

                    // Check which junction
                    if (FirstT) {   // Junction straight back from bucket
                      DB_printf("In GameTape: MOVE_BACKWARDS : ES_TJUNCTION : First T junction\r\n");
                      NextState = GT_ROTATING_CW_90;
                      FirstT = false;
                    } else {    // Junction right in front of dispenser
                      DB_printf("In GameTape: MOVE_BACKWARDS : ES_TJUNCTION : Second T junction\r\n");
                      NextState = GT_ROTATING_CCW_90;
                      //Reset
                      FirstT = true;
                    }
                
                    MakeTransition = true;
                    ReturnEvent.EventType = ES_NO_EVENT;
                    
                    // Increment Stage
                    Stage += 1;
                }
                break;
              
              case ES_BACK_RIGHT_DETECTED :
                DB_printf("In GameTape: MOVE_BACKWARDS : ES_BACK_RIGHT_DETECTED\r\n");
                if (buckets == 1) {  
                  MotorStop();
                  // Increement Buckets compelted
                  //IncreaseBucketCount();

                  //PostExitCondtion
                  PostGamePlayHSM((ES_Event_t){ ES_TAPE_BUCKET_DONE, 0 });
                  ReturnEvent.EventType = ES_NO_EVENT;
                  
                  // Increment Stage
                  Stage += 1;
                }
                break;

              case ES_EXIT :
                DB_printf("In GameTape: MOVE_BACKWARDS : ES_EXIT\r\n");
                // Turn off any like Tape Follower stuff etc.
               
                TapeDisable();
                break;
              }
            }

     
    }
    //   If we are making a state transition
    if (MakeTransition == true)
    {
       //   Execute exit function for current state
       CurrentEvent.EventType = ES_EXIT;
       RunGameTapeFSM(CurrentEvent);

       CurrentState = NextState; //Modify state variable

       //   Execute entry function for new state
       // this defaults to ES_ENTRY
       RunGameTapeFSM(EntryEventKind);
     }
     return(ReturnEvent);
}

/****************************************************************************
 Function
     StartGameTapeFSM

 Parameters
     None

 Returns
     None

 Description
     Does any required initialization for this state machine
 Notes

 Author
    Daniel Rullan, 2/23/26, 10:38AM
****************************************************************************/
void StartGameTapeFSM( ES_Event_t CurrentEvent )
{
   DB_printf("In GameTape: StartGameTape\r\n");
   // to implement entry to a history state or directly to a substate
   // you can modify the initialization of the CurrentState variable
   // otherwise just start in the entry state every time the state machine
   // is started
   if ( ES_ENTRY_HISTORY != CurrentEvent.EventType )
   {
        CurrentState = ENTRY_STATE;
        buckets = CurrentBucketCount() + 1;
        // Reset Stage
        Stage = 1;
    }
    // Print which bucket we on
    DB_printf("In GameTape: GT_MOVE_FWD. Buckets: %u\r\n", buckets);
    
    //Reset Returning to be false
    returning = false;
    
    // call the entry function (if any) for the ENTRY_STATE
    RunGameTapeFSM(CurrentEvent);
}

/****************************************************************************
 Function
     QueryGameTapeFSM

 Parameters
     None

 Returns
     TemplateState_t The current state of the Template state machine

 Description
     returns the current state of the Template state machine
 Notes

 Author
     Daniel Rullan, 2/23/26, 10:38AM
 ****************************************************************************/
GameTapeState_t QueryGameTapeFSM ( void )
{
   return(CurrentState);
}

