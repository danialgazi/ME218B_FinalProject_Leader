/****************************************************************************
 Module
   BeaconService.c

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
#include "BeaconService.h"
#include "dbprintf.h"
#include "MotorModule.h"
#include "Motor_HAL.h"

/*----------------------------- Module Defines ----------------------------*/

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine.They should be functions
   relevant to the behavior of this state machine
*/

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well.
// type of state variable should match htat of enum in header file
static TemplateState_t CurrentState;

// with the introduction of Gen2, we need a module level Priority var as well
static uint8_t MyPriority;

static uint8_t FirstBeacon;   // Value for knowing which is tbe first beacon seen during our inital turning -> Game Init
static bool BlueArena;        // bool for which arena we are in


/*---------------------------- Notes ---------------------------*/
  /* The main point of this service is to eb able to understand which arena we are in.
    The strategy we use for this is to rotate CCW and detect the first and second beacons we see. 
    No matter what in Arena you are in, the order of detecting beacons should be the same
    Arena G: G -> B -> R -> L -> G
    Arena B: B -> G-> L -> R -> B
  */

  // IDs for each Event
  // ES_NO_BEACON, = 0 
  // ES_BEACON_G_DETECTED, = 1
  // ES_BEACON_B_DETECTED, = 2
  // ES_BEACON_L_DETECTED, = 3
  // ES_BEACON_R_RETECTED, = 4

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitTemplateFSM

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
bool InitBeaconService(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  // put us into the Initial PseudoState
  CurrentState = InitBeaconState;
  
  MotorStop();
  ////DB_printf("Check Check Check\n");
  DB_printf("Beacon \r\n");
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
     PostBeaconService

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
bool PostBeaconService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunBeaconService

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
ES_Event_t RunBeaconService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

  switch (CurrentState)
  {
    case InitBeaconState:       
    {
      if (ThisEvent.EventType == ES_INIT)    // only respond to ES_Init
      {

        CurrentState = WaitForFirstBeacon;
        //MotorRotateCW(0, 35);
      }
    }
    break;


    case WaitForFirstBeacon:        
    {
      switch (ThisEvent.EventType)
      {
        // BEacon G detected first
        case ES_BEACON_G_DETECTED:  
          //DB_printf("Beacon Service: Beacon G detected First\r\n");
          //FirstBeacon = 1;
          //CurrentState = Chill_State;
          
          // For Check POint -> Move Forward 200 mm
          //MotorMoveForward(200, 98);
          break;

        // BEacon G detected first
        case ES_BEACON_B_DETECTED:  
          //DB_printf("Beacon Service: Beacon B detected First\r\n");
          //FirstBeacon = 2;
          //CurrentState = WaitForSecondBeacon;
          
          
          // For Check POint -> Move Forward 200 mm
          //MotorMoveForward(200, 98);
          break;

        // Beacon 
        case ES_BEACON_L_DETECTED:
        {
          //DB_printf("Beacon Service: Beacon L detected First\r\n");
          FirstBeacon = 3;
          CurrentState = Chill_State;
          //DB_printf("BeaconService: Sending Arena Green\r\n");
          // Post to GamePLayHSM
          ES_Event_t Arena = {.EventType = ES_IN_ARENA_GREEN, .EventParam = 0};
          PostGamePlayHSM(Arena);
          
          // For Check POint -> Move Forward 200 mm
          //MotorMoveForward(200, 98);
          break;
        }
        // Beacon 
        case ES_BEACON_R_DETECTED: {
          //DB_printf("Beacon Service: Beacon R detected First\r\n");
          FirstBeacon = 4;
          CurrentState = Chill_State;
          
          //DB_printf("BeaconService: Sending Arena BLUE\r\n");
          // Post to GamePLayHSM
          ES_Event_t Arena = {.EventType = ES_IN_ARENA_BLUE, .EventParam = 0};
          PostGamePlayHSM(Arena);
          // For Check POint -> Move Forward 200 mm
          //MotorMoveForward(200, 98);
          break;
        }
        break;

        // repeat cases as required for relevant events
        default:
          ;
      }  // end switch on CurrentEvent
    }
    break;
    
    case WaitForSecondBeacon:        
    {
      switch (ThisEvent.EventType)
      {
        // BEacon G detected second
        case ES_BEACON_G_DETECTED:  
          //DB_printf("BeaconService: Beacon G detected second\r\n");
          
          if (FirstBeacon == 3) {   // L beacon detected first
            //Set Local variable
            BlueArena = false;
            // Debug print
            //DB_printf("BeaconService: Sending Arena Green\r\n");
            // Post to GamePLayHSM
            //ES_Event_t Arena = {.EventType = ES_IN_ARENA_GREEN, .EventParam = 0};
            //PostGamePlayHSM(Arena);

          } else if (FirstBeacon == 2) {  // B beacon detctect first
            //Set Local variable
            BlueArena = true;
            // Debug print
            //DB_printf("BeaconService: Sending Arena Blue\r\n");
            // Post to GamePLayHSM
            //ES_Event_t Arena = {.EventType = ES_IN_ARENA_BLUE, .EventParam = 0};
            //PostGamePlayHSM(Arena);
          }
          CurrentState = Chill_State;
          break;


          // BEacon B detected second
        case ES_BEACON_B_DETECTED:  
          //DB_printf("BeaconService: Beacon B detected second\r\n");
          if (FirstBeacon == 1) {   // G beacon detcted first
            //Set Local variable
            BlueArena = false;
            
            // Debug print
            //DB_printf("BeaconService: Sending Arena Green\r\n");
            
            // Post to GamePLayHSM
            //ES_Event_t Arena = {.EventType = ES_IN_ARENA_GREEN, .EventParam = 0};
            //PostGamePlayHSM(Arena);

          } else if (FirstBeacon == 4) {  // R beacon detected first 
            //Set Local variable
            BlueArena = true;
            // Debug print
            //DB_printf("BeaconService: Sending Arena Blue\r\n");
                    
            // Post to GamePLayHSM
            //ES_Event_t Arena = {.EventType = ES_IN_ARENA_BLUE, .EventParam = 0};
            //PostGamePlayHSM(Arena);
          }

          CurrentState = Chill_State;
          break;
          

        // BEacon L detected second
        case ES_BEACON_L_DETECTED:  
          //DB_printf("BeaconService: Beacon L detected second\r\n");
          if (FirstBeacon == 4) {   // R beacon detcted first
            //Set Local variable
            BlueArena = false;
            
            // Debug print
            //DB_printf("BeaconService: Sending Arena Green\r\n");
            // Post to GamePLayHSM
//            ES_Event_t Arena = {.EventType = ES_IN_ARENA_GREEN, .EventParam = 0};
//            PostGamePlayHSM(Arena);

          } else if (FirstBeacon == 1) {  // g beacon detected first 
            //Set Local variable
            BlueArena = true;
            // Debug print
            //DB_printf("BeaconService: Sending Arena Blue\r\n");
            // Post to GamePLayHSM
//            ES_Event_t Arena = {.EventType = ES_IN_ARENA_BLUE, .EventParam = 0};
//            PostGamePlayHSM(Arena);
          }

          CurrentState = Chill_State;
          break;




        // BEacon R detected second
        case ES_BEACON_R_DETECTED:  
          //DB_printf("BeaconService: Beacon R detected second\r\n");
          if (FirstBeacon == 2) {   // B beacon detcted first
            //Set Local variable
            BlueArena = false;
            
            // Debug print
            //DB_printf("BeaconService: Sending Arena Green\r\n");
                        
            // Post to GamePLayHSM
//            ES_Event_t Arena = {.EventType = ES_IN_ARENA_GREEN, .EventParam = 0};
//            PostGamePlayHSM(Arena);

          } else if (FirstBeacon == 3) {  // L beacon detected first 
            //Set Local variable
            BlueArena = true;
            
            // Debug print
            //DB_printf("BeaconService: Sending Arena Blue\r\n");
            
            // Post to GamePLayHSM
//            ES_Event_t Arena = {.EventType = ES_IN_ARENA_BLUE, .EventParam = 0};
//            PostGamePlayHSM(Arena);
          }

          CurrentState = Chill_State;
          break;
      }
    }
    break;
    
    case Chill_State:
      //DB_printf("BeaconService: Chill State, should no longer see events from Beacon Service\r\n");
      break;
    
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

