/****************************************************************************
 Module
   GameBeaconFSM.c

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

/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "GamePlayHSM.h"
#include "GameBeaconFSM.h"
#include "MotorModule.h"
#include "TapeService.h"

/*----------------------------- Module Defines ----------------------------*/
// define constants for the states for this machine
// and any other local defines

#define ENTRY_STATE GB_MOVE_FWD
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
static GameBeaconState_t CurrentState;

//static uint8_t buckets = 0; // CUrrent Tape bucket we are on
//static uint8_t LJunctionsSeen = 0 // number of L junction (i.e junctions where once you turn you have a direct line of sight of the bucket)
bool returning = false;    // Bool for whether we are going to or returning from the bucket
bool first = true;         // If going for first bucket
bool atBucket = false;
bool FirstT = true;       // BOol for which T junction we are on when moving backwards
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
ES_Event_t RunGameBeaconFSM ( ES_Event_t CurrentEvent )
{
   ////DB_printf("In GameBeacon: RunGameBeacon\r\n");
   bool MakeTransition = false;/* are we making a state transition? */
   GameBeaconState_t NextState = CurrentState;
   ES_Event_t EntryEventKind = { ES_ENTRY, 0 };// default to normal entry to new state
   ES_Event_t ReturnEvent = CurrentEvent; // assume we are not consuming event

   switch ( CurrentState )
   {
       case GB_MOVE_FWD :    
         //DB_printf("In GameBeacon: GB_MOVE_FWD\r\n");
         if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
         {
            switch (CurrentEvent.EventType)
            {
              case ES_ENTRY:
                //DB_printf("In GameBeacon: GB_MOVE_FWD: ES_ENTRY\r\n");
                // Enable Tape Service before entering this mode. Only certain cases you want it on.
                // Move Forward Contioulsy
                MotorMoveForward(0, MOTOR_SET_SPEED);  // (angle, speed)
                //buckets = CurrentBucketCount() + 1;   // Current Bucket Count returns # of tape buckets completed
                break;
              
              // At first junction right out of dispenser
              case ES_BACK_RIGHT_DETECTED :
                //DB_printf("In GameBeacon: GB_MOVE_FWD: ES_BACK_RIGHT_DETECTED\r\n");
                MotorStop();
                NextState = GB_ROTATING_CW_90;
                MakeTransition = true;
                ReturnEvent.EventType = ES_NO_EVENT;
                break;
              
              // at junction righ before bucket
              case ES_DISTANCE_MET :
                //DB_printf("In GameBeacon: GB_MOVE_FWD: ES_DISTANCE_MET\r\n");
                MotorStop();
                
                if (atBucket == false) {
                  NextState = GB_ROTATING_CCW_90;
                  // Next time yu willl be at bucket so set it
                  atBucket = true;
                } else {
                  NextState = GB_DISPENSING;
                }

                MakeTransition = true;
                ReturnEvent.EventType = ES_NO_EVENT;
                break;

            case ES_EXIT:
              //DB_printf("In GameBeacon: GB_MOVE_FWD: ES_EXIT\r\n");
              // Turn Off Tape Follow Service
              TapeDisable();
              break;
            }
         }
       break;

      case GB_ROTATING_CW_90 :    
        //DB_printf("In GameBeacon: GB_ROTATING_CW_90\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              //DB_printf("In GameBeacon: GB_ROTATING_CW_90: ES_ENTRY\r\n");
              // Rotate Clockwise contiously
              MotorRotateCW(90, MOTOR_SET_SPEED); // (angle, speed)
              break;

            case ES_DISTANCE_MET:
              //DB_printf("In GameBeacon: GB_ROTATING_CW_90: ES_DISTANCE_MET\r\n");
              MotorStop();

              if (returning == false && first)  // Going for cloest beacon
              {
                //Enable Tape Follow for this Event
                //TapeEnable();
                
                // Move Forward Cuntil you reach half way, calculate but about 460 mm
                MotorMoveForward(460, MOTOR_SET_SPEED);  // (distane, speed)
                
                first = false;
              } else if (returning == false && first == false) {   // Going for second beacon
                //Enable Tape Follow for this Event
                //TapeEnable();
                
                MotorMoveForward(1400, MOTOR_SET_SPEED);  // (distane, speed)
                // Reset first
                first = true;
              }

              if (returning == false) 
              {
                NextState = GB_MOVE_FWD;
              } else {
                NextState = GB_MOVE_BACKWARDS;
              }

              MakeTransition = true;
              ReturnEvent.EventType = ES_NO_EVENT;
					    break;
            
            case ES_EXIT :
              break; 
          }
        }
        break;

      case GB_ROTATING_CCW_90 :  
        //DB_printf("In GameBeacon: GB_ROTATING_CCW_90\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              //DB_printf("In GameBeacon: GB_ROTATING_CCW_90: ES_ENTRY\r\n");
              // Rotate Clockwise contiously
              MotorRotateCCW(90, MOTOR_SET_SPEED); // (angle, speed)
              break;

            case ES_DISTANCE_MET:
              //DB_printf("In GameBeacon: GB_ROTATING_CCW_90: ES_DISTANCE_MET\r\n");
              MotorStop();

              if (returning == false) 
              {
                // At lien pareall with bucket, need to travel dsitance of tape to bucket
                MotorMoveForward(371, MOTOR_SET_SPEED);  // (distane, speed)
                NextState = GB_MOVE_FWD;
              } else {
                // if On return path, this is last step before being in position for Collect Coal
                //PostExitCondtion
                PostGamePlayHSM((ES_Event_t){ ES_BEACON_BUCKET_DONE, 0 });
                ReturnEvent.EventType = ES_NO_EVENT;
                break;

              }
              MakeTransition = true;
              ReturnEvent.EventType = ES_NO_EVENT;
					    break;
            
            case ES_EXIT :
              //DB_printf("In GameBeacon: GB_ROTATING_CCW_90: ES_EXIT\r\n");
              break;
          }
        }
        break;


      case GB_DISPENSING :
        //DB_printf("In GameBeacon: GB_DISPENSING\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              //DB_printf("In GameBeacon: GB_DISPENSING: ES_ENTRY\r\n");
              MotorStop();
              // Move dispensing Arm to dispensing angle

              // We are now going to return
              returning = true;

              //Start Dispensing timer
              ES_Timer_InitTimer(DISPENSING_TIMER, DISPENSING_TIME); 
              break;


            case ES_TIMEOUT:
              //DB_printf("In GameBeacon: GB_DISPENSING: ES_TIMEOUT\r\n");
              if (CurrentEvent.EventParam == DISPENSING_TIMER) {
                MotorStop();
                NextState = GB_MOVE_BACKWARDS;
                MakeTransition = true;
                ReturnEvent.EventType = ES_NO_EVENT;
                break;
              }
            
            case ES_EXIT :
              break; 
          }
        }
        break;

      case GB_MOVE_BACKWARDS :   
         //DB_printf("In GameBeacon: GB_MOVE_BACKWARDS\r\n");
         if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
         {
            switch (CurrentEvent.EventType)
            {
              case ES_ENTRY : 
                //DB_printf("In GameBeacon: GB_MOVE_BACKWARDS: ES_ENTRY\r\n");
                if (FirstT == false) {
                  //TapeEnable();
                }
                // Movebackwards X mm -> MotorMoveBackward(uint32_t distance, int8_t speed) 
                MotorMoveBackward(0, MOTOR_SET_SPEED); // (distance speed)
                break;
              
              case ES_TJUNCTION:
                //DB_printf("In GameBeacon: GB_MOVE_BACKWARDS: ES_TJUNCTION\r\n");
                MotorStop();

                // Check which junction
                if (FirstT) {   // Junction straight back from bucket
                  NextState = GB_ROTATING_CW_90;
                  FirstT = false;
                } else {    // Junction right in front of dispenser
                  NextState = GB_ROTATING_CCW_90;
                  //Reset
                  FirstT = true;
                }
                MakeTransition = true;
	              ReturnEvent.EventType = ES_NO_EVENT;
                break;

              case ES_EXIT :
                //DB_printf("In GameBeacon: GB_MOVE_BACKWARDS: ES_EXIT\r\n");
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
       RunGameBeaconFSM(CurrentEvent);

       CurrentState = NextState; //Modify state variable

       //   Execute entry function for new state
       // this defaults to ES_ENTRY
       RunGameBeaconFSM(EntryEventKind);
     }
     return(ReturnEvent);
}

/****************************************************************************
 Function
     StartGameBeaconFSM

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
void StartGameBeaconFSM( ES_Event_t CurrentEvent )
{
   //DB_printf("In GameBeacon: StartGameBeacon\r\n");
   // to implement entry to a history state or directly to a substate
   // you can modify the initialization of the CurrentState variable
   // otherwise just start in the entry state every time the state machine
   // is started
   if ( ES_ENTRY_HISTORY != CurrentEvent.EventType )
   {
        CurrentState = ENTRY_STATE;
   }
   // call the entry function (if any) for the ENTRY_STATE
   RunGameBeaconFSM(CurrentEvent);
}

/****************************************************************************
 Function
     QueryGameBeaconFSM 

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
GameBeaconState_t QueryGameBeaconFSM ( void )
{
   return(CurrentState);
}

