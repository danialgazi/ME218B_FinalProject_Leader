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
#include "Servo_HAL.h"
#include "BeaconService.h"
#include "GamePlayHSM.h"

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

  // Init the servos
  servoInit();
  
  // When doing testing, it is useful to announce just which program
  // is running.
  clrScrn();
  puts("\rStarting Test Harness for \r");
  //DB_printf("ME 218b Final Project \r\n");
  //DB_printf("compiled at %s on %s\n", __TIME__, __DATE__);
  //DB_printf("\n\r\n");
  ////DB_printf("Motor Movement keys:\n\r");
  ////DB_printf("Press 'f' to drive forward @ full\n\r");
  ////DB_printf("Press 'h' to drive forward @ half\n\r");
  ////DB_printf("Press 'b' to drive backward @ full\n\r");
  ////DB_printf("Press 'v' to drive backward @half\n\r");
  ////DB_printf("Press 'c' to drive clockwise\n\r");
  ////DB_printf("Press 't' drive counter-clockwise\n\r");
  ////DB_printf("Press 's' to stop motors\n\r");
  
  ////DB_printf("\n\r--- Perception/Event Injection Keys ---\n\r");
  //DB_printf("Beacons:\n\r");
  //DB_printf("  'o' -> ES_BEACON_G_DETECTED\n\r");
  //DB_printf("  'p' -> ES_BEACON_B_DETECTED\n\r");
  //DB_printf("  'k' -> ES_BEACON_L_DETECTED\n\r");
  //DB_printf("  'l' -> ES_BEACON_R_DETECTED\n\r");
  //DB_printf("  'n' -> ES_NO_BEACON\n\r");
  
  //DB_printf("Tape sensor patterns:\n\r");
  //DB_printf("  '1' -> ES_MIDDLE_TAPE_ONLY\n\r");
  //DB_printf("  '2' -> ES_MIDDLE_LEFT_TAPE\n\r");
  //DB_printf("  '3' -> ES_MIDDLE_RIGHT_TAPE\n\r");
  //DB_printf("  '4' -> ES_BACK_LEFT_DETECTED;\n\r");
  //DB_printf("  '5' -> ES_BACK_RIGHT_DETECTED\n\r");
  //DB_printf("  '6' -> ES_TJUNCTION\n\r");

  //DB_printf("Encoder data -> Distance completed:\n\r");
  //DB_printf("  '7' -> ES_DISTANCE_MET\n\r");

  //DB_printf("Arena location :\n\r");
  //DB_printf("  '8' -> ES_IN_ARENA_GREEN\n\r");
  //DB_printf("  '9' -> ES_IN_ARENA_BLUE\n\r");
    
  //DB_printf("\n\rTip: Use these to drive GamePlay transitions without the follower PIC.\n\r");
  //DB_printf("------------------------------------------------\n\r");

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
        //DB_printf("\n\r\n");
        //DB_printf("TEST: Drive forward @ full speed \n\r");
      } else if (ThisEvent.EventParam == 'h') {    // FWD half speed
        motorSetSpeed(MOTOR_LEFT, 50);
        motorSetSpeed(MOTOR_RIGHT, 50);
        //DB_printf("\n\r\n");
        //DB_printf("TEST: Drive forward @ half speed \n\r");
      } else if (ThisEvent.EventParam == 'b') {    // Reverse full speed
        motorSetSpeed(MOTOR_LEFT, -100);
        motorSetSpeed(MOTOR_RIGHT, -100);
        //DB_printf("\n\r\n");
        //DB_printf("TEST: Drive reverse @ full speed \n\r");
      } else if (ThisEvent.EventParam == 'v') {    // Reverse half speed
        motorSetSpeed(MOTOR_LEFT, -40);
        motorSetSpeed(MOTOR_RIGHT, -45);
        //DB_printf("\n\r\n");
        //DB_printf("TEST: Drive reverse @ half speed \n\r");
      } else if (ThisEvent.EventParam == 'c') {    // Rotate clockwise
        motorSetSpeed(MOTOR_LEFT, 30);
        motorSetSpeed(MOTOR_RIGHT, -30);
        //DB_printf("\n\r\n");
        //DB_printf("TEST: Rotate CW \n\r");
      } else if (ThisEvent.EventParam == 't') {    // Rotate counter-clockwise
        motorSetSpeed(MOTOR_LEFT, -30);
        motorSetSpeed(MOTOR_RIGHT, 30);
        //DB_printf("\n\r\n");
        //DB_printf("TEST: Rotate CCW \n\r");
      } else if (ThisEvent.EventParam == 's') {    // Stop drive motors
        motorSetSpeed(MOTOR_LEFT, 0);
        motorSetSpeed(MOTOR_RIGHT, 0);
        //DB_printf("\n\r\n");
        //DB_printf("TEST: Stop drive motors \n\r");
      }
      else {
        ES_Event_t NewEvent;
        NewEvent.EventParam = (uint8_t)ThisEvent.EventParam; // keep the key for debugging

        switch (ThisEvent.EventParam)
        {
          // --- Beacons ---
          case 'o':  // Beacon G
            NewEvent.EventType = ES_BEACON_G_DETECTED;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: Beacon G detected\n\r");
            PostBeaconService(NewEvent);
            break;

          case 'p':  // Beacon B
            NewEvent.EventType = ES_BEACON_B_DETECTED;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: Beacon B detected\n\r");
            PostBeaconService(NewEvent);
            break;

          case 'k':  // Beacon L
            NewEvent.EventType = ES_BEACON_L_DETECTED;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: Beacon L detected\n\r");
            PostBeaconService(NewEvent);
            break;

          case 'l':  // Beacon R
            NewEvent.EventType = ES_BEACON_R_DETECTED;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: Beacon R detected\n\r");
            PostBeaconService(NewEvent);
            break;

          case 'n':  // No beacon
            NewEvent.EventType = ES_NO_BEACON;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: No beacon\n\r");
            PostBeaconService(NewEvent);
            break;
          
          case '7':  // Encoder data = distance met
            NewEvent.EventType = ES_DISTANCE_MET;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: Reached expected Distance\n\r");
            PostGamePlayHSM(NewEvent);
            break;
            
          // --- Arena Codes ---            
          case '8':  // In bGreen Arena
            NewEvent.EventType = ES_IN_ARENA_GREEN;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: In Green Arena\n\r");
            PostGamePlayHSM(NewEvent);
            break;
            
          case '9': // IN Blue Arena
            NewEvent.EventType = ES_IN_ARENA_BLUE;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: In Blue Arena\n\r");
            PostGamePlayHSM(NewEvent);
            break;
            
             
          // --- Tape patterns ---
          case '1':  // Middle only
            NewEvent.EventType = ES_MIDDLE_TAPE_ONLY;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: Middle tape only\n\r");
            PostGamePlayHSM(NewEvent);
            break;

          case '2':  // Middle + Left
            NewEvent.EventType = ES_MIDDLE_LEFT_TAPE;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: Middle + Left tape\n\r");
            PostGamePlayHSM(NewEvent);
            break;

          case '3':  // Middle + Right
            NewEvent.EventType = ES_MIDDLE_RIGHT_TAPE;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: Middle + Right tape\n\r");
            PostGamePlayHSM(NewEvent);
            break;

          case '4':  // L junction on left
            NewEvent.EventType = ES_BACK_LEFT_DETECTED;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: ES_BACK_LEFT_DETECTED\n\r");
            PostGamePlayHSM(NewEvent);
            break;

          case '5': // L junction on right
            NewEvent.EventType = ES_BACK_RIGHT_DETECTED;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: ES_BACK_RIGHT_DETECTED \n\r");
            PostGamePlayHSM(NewEvent);
            break;

          case '6':  // TJunction
            NewEvent.EventType = ES_TJUNCTION;
            //DB_printf("\n\r\n");
            //DB_printf("TEST: TJunction\n\r");
            PostGamePlayHSM(NewEvent);
            break;
        
          case 'u' :
            MotorMoveBackwardStraight(10000, 40);
            //DB_printf("\n\rTEST: Tape-follow forward enabled\n\r");
            break;
            
         case 'w':
            MotorMoveForward(0, 40);
            TapeEnable(0);
            //DB_printf("\n\rTEST: Tape-follow forward enabled\n\r");
            break;
            
          case 'y' :
            TapeDisable();
            MotorStop();
            //DB_printf("\n\rTEST: Tape-follow stopped\n\r");
            break;
            
          
          // Servo testing'
            case 'z' :
            servoSetAngle(SERVO_PADDLE, 60);
            //DB_printf("\n\rTEST: Set servo flag to 0 deg\n\r");
            break;
          
          case 'x' :
            servoSetAngle(SERVO_PADDLE, 90);
            //DB_printf("\n\rTEST: Set servo flag to 90 deg\n\r");
            break;

          case 'q' :
            servoSetAngle(SERVO_PADDLE, 180);
            //DB_printf("\n\rTEST: Set servo flag to 180 deg\n\r");
            break;

          case '.' :
            servoSetAngle(SERVO_ARM, 0);
            //DB_printf("\n\rTEST: Set servo flag to 0 deg\n\r");
            break;
          
          case ';' :
            servoSetAngle(SERVO_ARM, 90);
            //DB_printf("\n\rTEST: Set servo flag to 90 deg\n\r");
            break;

          case '[' :
            servoSetAngle(SERVO_ARM, 180);
            //DB_printf("\n\rTEST: Set servo flag to 180 deg\n\r");
            break;

          case '/' :    // Speed control 90 deg on arm servo with param = angle
          {
            ES_Event_t ServoArmTestEvent;
            ServoArmTestEvent.EventType = ES_NEW_SERVO_ANGLE_REQUESTED;
            ServoArmTestEvent.EventParam = 90;
            PostArmServoService(ServoArmTestEvent);
            //DB_printf("\n\rTEST: Speed control on arm servo\n\r");
          }
          break;

          case '?' :    // Speed control 0 deg on arm servo with param = angle
          {
            ES_Event_t ServoArmTestEvent;
            ServoArmTestEvent.EventType = ES_NEW_SERVO_ANGLE_REQUESTED;
            ServoArmTestEvent.EventParam = 0;
            PostArmServoService(ServoArmTestEvent);
            //DB_printf("\n\rTEST: Speed control on arm servo 0 degrees \n\r");
          }
          break;

          case '>' :    // Speed control 180 deg on arm servo with param = angle
          {
            ES_Event_t ServoArmTestEvent;
            ServoArmTestEvent.EventType = ES_NEW_SERVO_ANGLE_REQUESTED;
            ServoArmTestEvent.EventParam = 180;
            PostArmServoService(ServoArmTestEvent);
            //DB_printf("\n\rTEST: Speed control on arm servo 180 degrees \n\r");
          }
          break;
          

        default:
        // ignore other keys
        break;
        }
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

