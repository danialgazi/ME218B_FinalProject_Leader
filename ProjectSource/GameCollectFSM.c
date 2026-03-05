/****************************************************************************
 Module
   GameCollctFSM.c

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
#include "GameCollectFSM.h"
#include "MotorModule.h"
#include "TapeService.h"
#include "dbprintf.h"
#include "Motor_HAL.h"
#include "Servo_HAL.h"
#include "ArmServoService.h"
/*----------------------------- Module Defines ----------------------------*/
// define constants for the states for this machine
// and any other local defines

#define ENTRY_STATE GC_MOVE_FWD
#define MOTOR_SET_SPEED 30
// Initalize timers
#define COLLECTOR_TIMER 5
#define COLLECTING_TIME 8000     // 8 seconds
#define AllPurpose_TIMER 4
#define Reset_TIMER 9
#define Rate_OF_Collect 500       // 0.5 seconds

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine, things like during
   functions, entry & exit functions.They should be functions relevant to the
   behavior of this state machine
*/
//static ES_Event_t DuringStateOne( ES_Event_t Event);

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well
static GameCollectState_t CurrentState;
static NUM_OF_WACKS = 0;
/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
    RunGameInitFSM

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
ES_Event_t RunGameCollectFSM ( ES_Event_t CurrentEvent )
{
   bool MakeTransition = false;/* are we making a state transition? */
   GameCollectState_t NextState = CurrentState;
   ES_Event_t EntryEventKind = { ES_ENTRY, 0 };// default to normal entry to new state
   ES_Event_t ReturnEvent = CurrentEvent; // assume we are not consuming event

   switch ( CurrentState )
   {
       case GC_MOVE_FWD : 
         //DB_printf("In GameCollect: GC_MOVE_FWD\r\n");
         
         if(CurrentEvent.EventType != ES_NO_EVENT) //If an event is active
            {
            switch (CurrentEvent.EventType) {
                case ES_ENTRY: 
                    //DB_printf("In GameCollect: GT_MOVE_FWD: ES_ENTRY\r\n");
                    // Enable Tape Follow
                    TapeEnable(0);
                    // Move Forward Contioulsy
                    MotorMoveForward(0, 35); // (angle, speed)
                    break;
                    
                case ES_TJUNCTION :
                    //DB_printf("In GameCollect: GT_MOVE_FWD: ES_TJUNCTION\r\n");
                    MotorStop();

                    // Lower Arm
                    ES_Event_t ServoArmTestEvent;
                    ServoArmTestEvent.EventType = ES_NEW_SERVO_ANGLE_REQUESTED;
                    ServoArmTestEvent.EventParam = 0;
                    PostArmServoService(ServoArmTestEvent);
                    //DB_printf("\n\rIn GameCollect: Moving Arm to 0\n\r");

                    NextState = GC_MOVE_CLOCKWISE_TINY;
                    MakeTransition = true;
                    ReturnEvent.EventType = ES_NO_EVENT;
                    break;
                
                case ES_EXIT:
                    //DB_printf("In GameCollect: GT_MOVE_FWD: ES_EXIT\r\n");
                    // Turn Off Tape Follow Service
                    TapeDisable();
                    break;
            }
         }
         break;
       
       case GC_MOVE_CLOCKWISE_TINY:
           //DB_printf("In GameCollect: GC_MOVE_CLOCKWISE_TINY\r\n");
            if (CurrentEvent.EventType != ES_NO_EVENT) //If an event is active
            {
                switch (CurrentEvent.EventType) {
                    case ES_ENTRY:
                     //DB_printf("In GameCollect: GC_MOVE_CLOCKWISE_TINY: ES_ENTRY\r\n");
                     // Move Forward Contioulsy
                     MotorRotateCW(0, MOTOR_SET_SPEED);
                     ES_Timer_InitTimer(COLLECTOR_TIMER, 175); 
                     break;

                 case ES_TIMEOUT :
                     //DB_printf("In GameCollect: GC_MOVE_CLOCKWISE_TINY: ES_TIMEOUT\r\n");
                     if (CurrentEvent.EventParam == COLLECTOR_TIMER) {
                         MotorStop();

                         NextState = GC_MOVE_BACKWARDS;
                         MakeTransition = true;
                         ReturnEvent.EventType = ES_NO_EVENT;
                     }
                     break;

                 case ES_EXIT:
                     //DB_printf("In GameCollect: GC_MOVE_CLOCKWISE_TINY: ES_EXIT\r\n");
                     // Turn Off Tape Follow Service
                     TapeDisable();
                     break;
                }
            }
           break;
           
       case GC_MOVE_BACKWARDS : 
         //DB_printf("In GameCollect: GC_MOVE_BACKWARDS\r\n");
         if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
         {
            switch (CurrentEvent.EventType)
            {
              case ES_ENTRY : 
                //DB_printf("In GameCollect: GC_MOVE_BACKWARDS: ES_ENTRY\r\n");
                // Enable Tape Follow
                //TapeEnable(1);
                
                // Movebackward X mm -> MotorMoveBackward(uint32_t distance, int8_t speed) 
                //MotorMoveBackward(0, MOTOR_SET_SPEED); // (angle, speed)
                motorSetSpeed(MOTOR_LEFT, -40);
                motorSetSpeed(MOTOR_RIGHT, -43);
                // Start Backwards -> 10 seconds
                ES_Timer_InitTimer(COLLECTOR_TIMER, 10000); 
                break;
              
                // Once we reach dsired distance -> Posted by motor module
              case ES_TIMEOUT :
                //DB_printf("In GameCollect: GC_MOVE_BACKWARDS: ES_TIMEOUT\r\n");
                if (CurrentEvent.EventParam == COLLECTOR_TIMER) {
                    //Stop Motor
                    MotorStop();

                    NextState = GC_COLLECTING_COAL;
                    MakeTransition = true;
                    ReturnEvent.EventType = ES_NO_EVENT;
                }
                break;
               
              case ES_EXIT :
                  //DB_printf("In GameCollect: GC_MOVE_BACKWARDS: ES_EXIT\r\n");
                  // Disable Tape Follow
                  TapeDisable();
                  break;
            }
         }
       break;

      case GC_COLLECTING_COAL :
        //DB_printf("In GameCollect: GC_COLLECTING_COAL\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              //DB_printf("In GameCollect: GC_COLLECTING_COAL: ES_ENTRY\r\n");
              // Set NUM_OF_WACKS to 0;
              NUM_OF_WACKS = 0;
              
              MotorMoveForward(0, 30);
              
              //ES_Timer_InitTimer(COLLECTOR_TIMER, COLLECTING_TIME); 
              // Start AllPurpose_TIMER -> 0.500 seconds
              ES_Timer_InitTimer(AllPurpose_TIMER, 100); ; 
              
              break;

            case ES_TIMEOUT:
              //DB_printf("\n\r\n");
              //DB_printf("In GameCollect: GC_COLLECTING_COAL: ES_TIMEOUT\r\n");
//              if (CurrentEvent.EventParam == COLLECTOR_TIMER)
//                {
//                // PostExit Condition;
//                  PostGamePlayHSM((ES_Event_t){ ES_COLLECT_DONE, 0 });
//                  ReturnEvent.EventType = ES_NO_EVENT;
//                break;
//              }
              if (CurrentEvent.EventParam == AllPurpose_TIMER)
                {
                MotorStop();
                  // Check if number of wacks is less than 7
                if (NUM_OF_WACKS < 7) {
                  // move dispensing arm
                  servoSetAngle(SERVO_PADDLE, 180);
                  // INcrement count so you only do this like 7 times
                  NUM_OF_WACKS += 1;
                  // Start AllPurpose_TIMER -> 0.500 seconds
                  ES_Timer_InitTimer(Reset_TIMER, Rate_OF_Collect);
                } else {
                    PostGamePlayHSM((ES_Event_t){ ES_COLLECT_DONE, 0 });
                    ReturnEvent.EventType = ES_NO_EVENT;
                }
                break;
              }
              if (CurrentEvent.EventParam == Reset_TIMER)
                {
                // move dispensing arm
                servoSetAngle(SERVO_PADDLE, 0);
                // Start AllPurpose_TIMER -> 0.500 seconds
                ES_Timer_InitTimer(AllPurpose_TIMER, Rate_OF_Collect);
                break;
              }
              break;
              
            case ES_EXIT :
              break; 

          }
        }
        break;


     
    }
    //   If we are making a state transition
    if (MakeTransition == true)
    {
       //   Execute exit function for current state
       CurrentEvent.EventType = ES_EXIT;
       RunGameCollectFSM(CurrentEvent);

       CurrentState = NextState; //Modify state variable

       //   Execute entry function for new state
       // this defaults to ES_ENTRY
       RunGameCollectFSM(EntryEventKind);
     }
     return(ReturnEvent);
}

/****************************************************************************
 Function
     StartGameCollectFSM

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
void StartGameCollectFSM ( ES_Event_t CurrentEvent )
{
   //DB_printf("In GameCollect: StartGameCollect\r\n");
   // to implement entry to a history state or directly to a substate
   // you can modify the initialization of the CurrentState variable
   // otherwise just start in the entry state every time the state machine
   // is started
   if ( ES_ENTRY_HISTORY != CurrentEvent.EventType )
   {
        CurrentState = ENTRY_STATE;
   }
   // call the entry function (if any) for the ENTRY_STATE
   RunGameCollectFSM(CurrentEvent);
}

/****************************************************************************
 Function
     QueryGameCollctFSM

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
GameCollectState_t QueryGameCollectFSM ( void )
{
   return(CurrentState);
}

