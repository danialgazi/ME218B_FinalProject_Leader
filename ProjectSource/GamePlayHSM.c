/****************************************************************************
 Module
   GamePlayHSM.c

 Revision
   2.0.1

 Description
   This is a template for the top level Hierarchical state machine

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 02/20/17 14:30 jec      updated to remove sample of consuming an event. We 
                         always want to return ES_NO_EVENT at the top level 
                         unless there is a non-recoverable error at the 
                         framework level
 02/03/16 15:27 jec      updated comments to reflect small changes made in '14 & '15
                         converted unsigned char to bool where appropriate
                         spelling changes on true (was True) to match standard
                         removed local var used for debugger visibility in 'C32
                         removed Microwave specific code and replaced with generic
 02/08/12 01:39 jec      converted from MW_MasterMachine.c
 02/06/12 22:02 jec      converted to Gen 2 Events and Services Framework
 02/13/10 11:54 jec      converted During functions to return Event_t
                         so that they match the template
 02/21/07 17:04 jec      converted to pass Event_t to Start...()
 02/20/07 21:37 jec      converted to use enumerated type for events
 02/21/05 15:03 jec      Began Coding
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "GamePlayHSM.h"
#include "MotorModule.h"

#include "GameInitFSM.h"
#include "GameCollectFSM.h"
#include "GameTapeFSM.h"
#include "GameBeaconFSM.h"

#include <NeoPixel_Hal.h>

#include "dbprintf.h"
/*----------------------------- Module Defines ----------------------------*/
#define ENTRY_STATE GAME_INIT
/*---------------------------- Module Functions ---------------------------*/
static ES_Event_t DuringGameInit( ES_Event_t Event);
static ES_Event_t DuringGameCollect( ES_Event_t Event);
static ES_Event_t DuringGameTape( ES_Event_t Event);
static ES_Event_t DuringGameBeacon( ES_Event_t Event);

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, though if the top level state machine
// is just a single state container for orthogonal regions, you could get
// away without it
static MasterState_t CurrentState;
// with the introduction of Gen2, we need a module level Priority var as well
static uint8_t MyPriority;

static uint8_t tapeBucketCompleted = 0;
static uint8_t beaconBucketCompleted = 0;


/*---------------------------- Helper Functions ---------------------------*/
uint8_t CurrentBucketCount() {
    //DB_printf("CurrentBucketCount called, Buckets Completed = %u\r\n", tapeBucketCompleted );
    return tapeBucketCompleted;
}

//void IncreaseBucketCount() {
//    tapeBucketCompleted++;
//    //DB_printf("IncreaseBucketCount called, New Buckets Completed = %u\r\n", tapeBucketCompleted);
//}

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitGamePlayHSM

 Parameters
     uint8_t : the priorty of this service

 Returns
     boolean, False if error in initialization, True otherwise

 Description
     Saves away the priority,  and starts
     the top level state machine
 Notes

 Author
     Daniel Rullan, 02/22/12, 22:06
****************************************************************************/
bool InitGamePlayHSM ( uint8_t Priority )
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;  // save our priority
DB_printf("Game Play\r\n");
  // Set up motor and Encoders
  motorInit();
  //EncoderInit();
  
  // Set up the initial NeoPixels.
  SetAllToGreen();

  ThisEvent.EventType = ES_ENTRY;
  // Start the Master State machine
    DB_printf("In GamePlayHSM: TEST TEST \r\n");
  StartGamePlayHSM( ThisEvent );

  return true;
}

/****************************************************************************
 Function
     PostGamePlayHSM

 Parameters
     ES_Event_t ThisEvent , the event to post to the queue

 Returns
     boolean False if the post operation failed, True otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     Daniel Rullan, 02/22/12, 22:06
****************************************************************************/
bool PostGamePlayHSM( ES_Event_t ThisEvent )
{
  return ES_PostToService( MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunGamePlayHSM

 Parameters
   ES_Event: the event to process

 Returns
   ES_Event: an event to return

 Description
   the run function for the top level state machine 
 Notes
   uses nested switch/case to implement the machine.
 Author
   Daniel Rullan, 02/22/12, 22:06
****************************************************************************/
ES_Event_t RunGamePlayHSM( ES_Event_t CurrentEvent )
{
   bool MakeTransition = false;/* are we making a state transition? */
   MasterState_t NextState = CurrentState;
   ES_Event_t EntryEventKind = { ES_ENTRY, 0 };// default to normal entry to new state
   ES_Event_t ReturnEvent = { ES_NO_EVENT, 0 }; // assume no error

    switch ( CurrentState )
   {
        case GAME_INIT :       // If current state is state one
            // Execute During function for state one. ES_ENTRY & ES_EXIT are
            // processed here allow the lowere level state machines to re-map
            // or consume the event
            CurrentEvent = DuringGameInit(CurrentEvent);
            //process any events
            //DB_printf("In GamePlayHSM: Game Init\r\n");
            
            if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
            {
                switch(CurrentEvent.EventType)
                {
                    case ES_INIT_DONE:
                            NextState = GAME_COLLECT;
                            MakeTransition = true;
                            
                            // Consume
                            ReturnEvent.EventType = ES_NO_EVENT; 
                            break;
                }

            }
            break;


        case GAME_COLLECT :
            CurrentEvent = DuringGameCollect(CurrentEvent);
            //process any events
            //DB_printf("In GamePlayHSM: Game Collect \r\n");
            
            if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
            {
                switch(CurrentEvent.EventType)
                {
                    case ES_COLLECT_DONE:
                        // decide whether the tapephase is done
						if (tapeBucketCompleted < 3) {
							NextState = GAME_TAPE;
						} else {
							NextState = GAME_BEACON;
						}

                        MakeTransition = true;
						// Consume
                        ReturnEvent.EventType = ES_NO_EVENT; 
                        break;

                }

            }
            break;

        case GAME_TAPE :
            CurrentEvent = DuringGameTape(CurrentEvent);
            //process any events
            //DB_printf("In GamePlayHSM: Game Tape \r\n");
            
            if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
            {
                switch(CurrentEvent.EventType)
                {
                    case ES_TAPE_BUCKET_DONE:
						// Add to num of tape buckets done
                        //DB_printf("In GamePlayHSM: GAME_TAPE : IncreaseBucketCount called, New Buckets Completed = %u\r\n", tapeBucketCompleted);
						tapeBucketCompleted++;

                        NextState = GAME_COLLECT;
                        MakeTransition = true;

                        // Consume
                        ReturnEvent.EventType = ES_NO_EVENT; 
                        break;


                }

            }
            break;


        case GAME_BEACON :
            CurrentEvent = DuringGameBeacon(CurrentEvent);
            //process any events
            //DB_printf("In GamePlayHSM: Game Beacon \r\n");
            
            if ( CurrentEvent.EventType != ES_NO_EVENT ) //If an event is active
            {
                switch(CurrentEvent.EventType)
                {
                    case ES_BEACON_BUCKET_DONE:
						// Add to num of beacon buckets done
						beaconBucketCompleted++;

                        NextState = GAME_COLLECT;
                        MakeTransition = true;
                        // Consume
                        ReturnEvent.EventType = ES_NO_EVENT; 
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
       RunGamePlayHSM(CurrentEvent);

       CurrentState = NextState; //Modify state variable

       // Execute entry function for new state
       // this defaults to ES_ENTRY
       RunGamePlayHSM(EntryEventKind);
     }
   // in the absence of an error the top level state machine should
   // always return ES_NO_EVENT, which we initialized at the top of func
   return(ReturnEvent);
}
/****************************************************************************
 Function
     StartGamePlayHSM

 Parameters
     ES_Event CurrentEvent

 Returns
     nothing

 Description
     Does any required initialization for this state machine
 Notes

 Author
     J. Edward Carryer, 02/06/12, 22:15
****************************************************************************/
void StartGamePlayHSM ( ES_Event_t CurrentEvent )
{
  // if there is more than 1 state to the top level machine you will need 
  // to initialize the state variable
  CurrentState = ENTRY_STATE;
  // now we need to let the Run function init the lower level state machines
  // use LocalEvent to keep the compiler from complaining about unused var
  RunGamePlayHSM(CurrentEvent);
  return;
}

/****************************************************************************
 Function
     QueryTopHSMTemplateSM

 Parameters
     None

 Returns
     MasterState_t  The current state of the Top Level Template state machine

 Description
     returns the current state of the Template state machine
 Notes

 Author
     J. Edward Carryer, 2/05/22, 10:30AM
****************************************************************************/
MasterState_t  QueryGamePlayHSM ( void )
{
   return(CurrentState);
}

/***************************************************************************
 private functions
 ***************************************************************************/

static ES_Event_t DuringGameInit( ES_Event_t Event)
{
    //DB_printf("In GamePlayHSM: DuringGameInit\r\n");
    
    ES_Event_t ReturnEvent = Event; // assme no re-mapping or comsumption

    // process ES_ENTRY, ES_ENTRY_HISTORY & ES_EXIT events
    if ( (Event.EventType == ES_ENTRY) ||
         (Event.EventType == ES_ENTRY_HISTORY) )
    {
        // implement any entry actions required for this state machine
        
        // Tape Follow_enable(true)
    
        // after that start any lower level machines that run in this state
        //StartLowerLevelSM( Event );
        // repeat the StartxxxSM() functions for concurrent state machines
        // on the lower level
        motorInit();
        SetAllToGreen();
        StartGameInitFSM(Event); 
        
    }
    else if ( Event.EventType == ES_EXIT )
    {
        // on exit, give the lower levels a chance to clean up first
        //RunLowerLevelSM(Event);
        // repeat for any concurrently running state machines
        // now do any local exit functionality
        // let sub-FSM cleanup first
        RunGameInitFSM(Event);

            // then local cleanup
        //TapeFollow_Enable(false);
        MotorStop();
      
    }else
    // do the 'during' function for this state
    {
        // run any lower level state machine
        // ReturnEvent = RunLowerLevelSM(Event);
        ReturnEvent = RunGameInitFSM(Event);

        // repeat for any concurrent lower level machines
      
        // do any activity that is repeated as long as we are in this state
    }
    // return either Event, if you don't want to allow the lower level machine
    // to remap the current event, or ReturnEvent if you do want to allow it.
    return(ReturnEvent);
}


static ES_Event_t DuringGameCollect( ES_Event_t Event)
{
    ES_Event_t ReturnEvent = Event; // assme no re-mapping or comsumption

    // process ES_ENTRY, ES_ENTRY_HISTORY & ES_EXIT events
    if ( (Event.EventType == ES_ENTRY) ||
         (Event.EventType == ES_ENTRY_HISTORY) )
    {
        // implement any entry actions required for this state machine
        
        // Tape Follow_enable(true)
    
        // after that start any lower level machines that run in this state
        //StartLowerLevelSM( Event );
        // repeat the StartxxxSM() functions for concurrent state machines
        // on the lower level
        StartGameCollectFSM(Event); 
    }

    else if ( Event.EventType == ES_EXIT )
    {
        // on exit, give the lower levels a chance to clean up first
        //RunLowerLevelSM(Event);
        // repeat for any concurrently running state machines
        // now do any local exit functionality
        // let sub-FSM cleanup first
        RunGameCollectFSM(Event);

            // then local cleanup
        //TapeFollow_Enable(false);
        MotorStop();
      
    }else
    // do the 'during' function for this state
    {
        // run any lower level state machine
        // ReturnEvent = RunLowerLevelSM(Event);
        ReturnEvent = RunGameCollectFSM(Event);
        
        // repeat for any concurrent lower level machines
      
        // do any activity that is repeated as long as we are in this state
    }
    // return either Event, if you don't want to allow the lower level machine
    // to remap the current event, or ReturnEvent if you do want to allow it.
    return(ReturnEvent);
}


static ES_Event_t DuringGameTape( ES_Event_t Event)
{
    ES_Event_t ReturnEvent = Event; // assme no re-mapping or comsumption

    // process ES_ENTRY, ES_ENTRY_HISTORY & ES_EXIT events
    if ( (Event.EventType == ES_ENTRY) ||
         (Event.EventType == ES_ENTRY_HISTORY) )
    {
        // implement any entry actions required for this state machine
        
        // Tape Follow_enable(true)
    
        // after that start any lower level machines that run in this state
        //StartLowerLevelSM( Event );
        // repeat the StartxxxSM() functions for concurrent state machines
        // on the lower level
        StartGameTapeFSM(Event); 
    }

    else if ( Event.EventType == ES_EXIT )
    {
        // on exit, give the lower levels a chance to clean up first
        //RunLowerLevelSM(Event);
        // repeat for any concurrently running state machines
        // now do any local exit functionality
        // let sub-FSM cleanup first
        RunGameTapeFSM(Event);

            // then local cleanup
        //TapeFollow_Enable(false);
        MotorStop();
      
    }else
    // do the 'during' function for this state
    {
        // run any lower level state machine
        // ReturnEvent = RunLowerLevelSM(Event);
        ReturnEvent = RunGameTapeFSM(Event);
        
        // repeat for any concurrent lower level machines
      
        // do any activity that is repeated as long as we are in this state
    }
    // return either Event, if you don't want to allow the lower level machine
    // to remap the current event, or ReturnEvent if you do want to allow it.
    return(ReturnEvent);
}


static ES_Event_t DuringGameBeacon( ES_Event_t Event)
{
    ES_Event_t ReturnEvent = Event; // assme no re-mapping or comsumption

    // process ES_ENTRY, ES_ENTRY_HISTORY & ES_EXIT events
    if ( (Event.EventType == ES_ENTRY) ||
         (Event.EventType == ES_ENTRY_HISTORY) )
    {
        // implement any entry actions required for this state machine
        
        // Tape Follow_enable(true)
    
        // after that start any lower level machines that run in this state
        //StartLowerLevelSM( Event );
        // repeat the StartxxxSM() functions for concurrent state machines
        // on the lower level
        StartGameBeaconFSM(Event); 
    }

    else if ( Event.EventType == ES_EXIT )
    {
        // on exit, give the lower levels a chance to clean up first
        //RunLowerLevelSM(Event);
        // repeat for any concurrently running state machines
        // now do any local exit functionality
        // let sub-FSM cleanup first
        RunGameBeaconFSM(Event);

            // then local cleanup
        //TapeFollow_Enable(false);
        MotorStop();
      
    }else
    // do the 'during' function for this state
    {
        // run any lower level state machine
        // ReturnEvent = RunLowerLevelSM(Event);
        ReturnEvent = RunGameBeaconFSM(Event);
        
        // repeat for any concurrent lower level machines
      
        // do any activity that is repeated as long as we are in this state
    }
    // return either Event, if you don't want to allow the lower level machine
    // to remap the current event, or ReturnEvent if you do want to allow it.
    return(ReturnEvent);
}