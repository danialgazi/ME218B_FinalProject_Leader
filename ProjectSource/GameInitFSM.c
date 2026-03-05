/****************************************************************************
 Module
   GameInitFSM.c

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
#include "GameInitFSM.h"
#include "MotorModule.h"
#include "TapeService.h"
#include "Servo_HAL.h"
#include "ArmServoService.h"

/*----------------------------- Module Defines ----------------------------*/
// define constants for the states for this machine
// and any other local defines

#define ENTRY_STATE GI_ROTATING_CW
#define MOTOR_SET_SPEED 45
#define MOTOR_TURN_SPEED 30
#define MOTOR_BEACON_TURN_SPEED 28
#define COLLECTOR_TIMER 5
/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine, things like during
   functions, entry & exit functions.They should be functions relevant to the
   behavior of this state machine
*/
//static ES_Event_t DuringStateOne( ES_Event_t Event);

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well
static GameInitState_t CurrentState;
bool Allow_Ts = false;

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
ES_Event_t RunGameInitFSM ( ES_Event_t CurrentEvent )
{
   DB_printf("In GameInit: RunGameInit\r\n");
   bool MakeTransition = false;/* are we making a state transition? */
   GameInitState_t NextState = CurrentState;
   ES_Event_t EntryEventKind = { ES_ENTRY, 0 };// default to normal entry to new state
   ES_Event_t ReturnEvent = CurrentEvent; // assume we are not consuming event

   switch ( CurrentState )
   {
       case GI_ROTATING_CW :       // If current state is state one
         DB_printf("In GameInit: GI_ROTATING_C%u\r\n", CurrentState);
         // Execute During function for state one. ES_ENTRY & ES_EXIT are
         // processed here allow the lower level state machines to re-map
         // or consume the event
         //ReturnEvent = CurrentEvent = DuringStateOne(CurrentEvent);
         //process any events
         if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
         {
            switch (CurrentEvent.EventType)
            {
              case ES_ENTRY : 
                DB_printf("In GameInit: GI_ROTATING_CW: ES_ENTRY \r\n");
                // INtalize Flag Servo to 90
                servoSetAngle(SERVO_FLAG, 90);

                // ROtate continously
                MotorRotateCW(0, MOTOR_BEACON_TURN_SPEED); // (angle, speed)
                break;
              
              case ES_IN_ARENA_GREEN :
                DB_printf("In GameInit: GI_ROTATING_CW: ES_IN_ARENA_GREEN \r\n");
                //Stop Motor
                MotorStop();
                //Send command to servo to raise Green Flag
                servoSetAngle(SERVO_FLAG, 0);

                NextState = GI_ROTATING_CCW;
                MakeTransition = true;
                ReturnEvent.EventType = ES_NO_EVENT;
                break;

              case ES_IN_ARENA_BLUE :
                //DB_printf("In GameInit: GI_ROTATING_CW: ES_IN_ARENA_BLUE \r\n");
                //Stop Motor
                MotorStop();
                //Send command to servo to raise Blue Flag
                servoSetAngle(SERVO_FLAG, 180);
                
                NextState = GI_ROTATING_CCW;
                MakeTransition = true;
                ReturnEvent.EventType = ES_NO_EVENT;
                break;
                
              case ES_EXIT :
                break;
            }
         }
       break;

      case GI_ROTATING_CCW : 
        //DB_printf("In GameInit: GI_ROTATING_CCW\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              //DB_printf("In GameInit: GI_ROTATING_CCW: ES_ENTRY \r\n");
              // Rotate Clockwise contiously
              MotorRotateCCW(0, MOTOR_TURN_SPEED); // (angle, speed)
              break;

            case ES_MIDDLE_TAPE_ONLY:
              //DB_printf("In GameInit: GI_ROTATING_CCW: ES_MIDDLE_TAPE_ONLY:\r\n");
              MotorStop();

              NextState = GI_MOVE_FWD;
              MakeTransition = true;
              ReturnEvent.EventType = ES_NO_EVENT;
              break;

            case ES_EXIT :
              break;              
          }
        }
        break;

      case GI_MOVE_FWD:       
        //DB_printf("In GameInit: GI_MOVE_FWD:\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              //DB_printf("In GameInit: GI_MOVE_FWD: ES_ENTRY \r\n");
              // Move Forward Contioulsy
              MotorMoveForward(0, MOTOR_SET_SPEED);  // (angle, speed)
              TapeEnable(0);
              // blinding timer 
              ES_Timer_InitTimer(COLLECTOR_TIMER, 8000); 
              break;

              
            case ES_TIMEOUT: 
                //DB_printf("In GameInit: GI_MOVE_FWD: ES_TIMEOUT -> Allowing TJUNCTIONS now:\r\n");
                if (CurrentEvent.EventParam == COLLECTOR_TIMER) {
                    // Set TJunction Allowed variable -> prevent false T Junction calls
                    Allow_Ts = true;

                    // Start moving the arm up
                    ES_Event_t ServoArmTestEvent;
                    ServoArmTestEvent.EventType = ES_NEW_SERVO_ANGLE_REQUESTED;
                    ServoArmTestEvent.EventParam = 120;
                    PostArmServoService(ServoArmTestEvent);
                    //DB_printf("\n\rIn GameINit: Moving Arm to 120\n\r");
                }
                break;
                
                
            case ES_TJUNCTION:
              if (Allow_Ts) {
                //DB_printf("In GameInit: GI_MOVE_FWD: ES_TJUNCTION:\r\n");

                MotorStop();

                NextState = GI_ROTATING_CW_90;
                MakeTransition = true;
                ReturnEvent.EventType = ES_NO_EVENT;
              }
              break;

            case ES_EXIT:
              // Turn Off Tape Follow Service
                TapeDisable();
                break;
          }
        }
        break;

      case GI_ROTATING_CW_90 :  
        //DB_printf("In GameInit: GI_ROTATING_CW_90\r\n");
        if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
        {
          switch (CurrentEvent.EventType)
          {
            case ES_ENTRY:
              //DB_printf("In GameInit: GI_ROTATING_CW_90: ES_ENTRY \r\n");
              // Rotate Clockwise contiously
              MotorRotateCW(0, MOTOR_TURN_SPEED); // (angle, speed)
              break;

            case ES_MIDDLE_TAPE_ONLY :
              //DB_printf("In GameInit: GI_ROTATING_CW_90: ES_MIDDLE_TAPE_ONLY\r\n");
              MotorStop();
              //PostExit Condition;
              PostGamePlayHSM((ES_Event_t){ ES_INIT_DONE, 0 });
              ReturnEvent.EventType = ES_NO_EVENT;
              break;
              
            case ES_EXIT :
              break; 
          }
        }
        break;



      // repeat state pattern as required for other states
    }
    //   If we are making a state transition
    if (MakeTransition == true)
    {
       //   Execute exit function for current state
       CurrentEvent.EventType = ES_EXIT;
       RunGameInitFSM(CurrentEvent);

       CurrentState = NextState; //Modify state variable

       //   Execute entry function for new state
       // this defaults to ES_ENTRY
       RunGameInitFSM(EntryEventKind);
     }
     return(ReturnEvent);
}
/****************************************************************************
 Function
     StartGameInitFSM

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
void StartGameInitFSM ( ES_Event_t CurrentEvent )
{
    //DB_printf("In Game INIT: StartGameInit\r\n");
    
   // to implement entry to a history state or directly to a substate
   // you can modify the initialization of the CurrentState variable
   // otherwise just start in the entry state every time the state machine
   // is started
   if ( ES_ENTRY_HISTORY != CurrentEvent.EventType )
   {
        CurrentState = ENTRY_STATE;
        Allow_Ts = false;
   }
   // call the entry function (if any) for the ENTRY_STATE
   RunGameInitFSM(CurrentEvent);
}

/****************************************************************************
 Function
     QueryGameInitFSM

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
GameInitState_t QueryGameInitFSM ( void )
{
   return(CurrentState);
}

