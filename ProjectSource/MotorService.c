// /****************************************************************************
//  Module
//    TemplateFSM.c

//  Revision
//    1.0.1

//  Description
//    This is a template file for implementing flat state machines under the
//    Gen2 Events and Services Framework.

//  Notes

//  History
//  When           Who     What/Why
//  -------------- ---     --------
//  01/15/12 11:12 jec      revisions for Gen2 framework
//  11/07/11 11:26 jec      made the queue static
//  10/30/11 17:59 jec      fixed references to CurrentEvent in RunTemplateSM()
//  10/23/11 18:20 jec      began conversion from SMTemplate.c (02/20/07 rev)
// ****************************************************************************/
// /*----------------------------- Include Files -----------------------------*/
// /* include header files for this state machine as well as any machines at the
//    next lower level in the hierarchy that are sub-machines to this machine
// */
// #include "ES_Configure.h"
// #include "ES_Framework.h"
// #include "MotorService.h"
// #include "dbprintf.h"
// #include <stdbool.h>
// #include <sys/attribs.h>  // For creating ISRs
// #include <xc.h>           // Also for interrupts
// #include "ADService.h"    // For getPotVal
// //#include "Interrupts.h" 


// /*----------------------------- Module Defines ----------------------------*/
// #define Motor1_1A LATBbits.LATB12
// #define Motor1_2A LATBbits.LATB13
// #define Motor2_3A LATBbits.LATB10
// #define Motor2_4A LATBbits.LATB15

// #define Rotate45_Time ES_Timer_InitTimer(STOP_Timer, 750);  // 1500 ms = 1.5 secomds, half for each motor
// #define Rotate90_Time ES_Timer_InitTimer(STOP_Timer, 1500);  // 1500 ms = 1.5 secomds

// #define MotorMaxSpeed ((uint32_t)((PR2 * 98) / 100));     // Make Max Speed be 98% of 100% duty cycle -> I have found 100% actaullhy slows it down
// #define MotorHalfSpeed ((uint16_t)(PR2 / 2));     // Make Motor half speed 50% of PR2

// /*---------------------------- Module Functions ---------------------------*/
// /* prototypes for private functions for this machine.They should be functions
//    relevant to the behavior of this state machine
// */
// void InitInputCapture(void);
// void RolloverISR(void);
// void BeaconISR(void);
// void TapeISR(void);

// /*
// Helper Function that takes in thh EventType from Command Generator 
// (i.e the comamnd ike 0X02) and posts event to Motor Service
// */

// // Returns ES_NO_EVENT if the command is invalid / should be ignored
// ES_Event_t MapCommandToMotorEvent(uint8_t command)
// {
//     ES_Event_t e;
//     e.EventParam = 0;

//     // switch based on command from command generator -> map to corresponding event
//     switch (command) {

//         case 0x00:
//             e.EventType = ES_STOP;
//             break;

//         case 0x02:
//             e.EventType = ES_RotateCW_90;
//             break;

//         case 0x03:
//             e.EventType = ES_RotateCW_45;
//             break;

//         case 0x04:
//             e.EventType = ES_RotateCCW_90;
//             break;

//         case 0x05:
//             e.EventType = ES_RotateCCW_45;
//             break;

//         case 0x08:
//             e.EventType = ES_DriveForward_half;
//             break;

//         case 0x09:
//             e.EventType = ES_DriveForward_full;
//             break;

//         case 0x10:
//             e.EventType = ES_DriveBackward_half;
//             break;

//         case 0x11:
//             e.EventType = ES_DriveBackward_full;
//             break;

//         case 0x20:
//             e.EventType = ES_Align;
//             break;

//         case 0x40:
//             e.EventType = ES_Tape;
//             break;

//         default:
//             // per spec: anything else treated as 0xFF → ignore
//             e.EventType = ES_NO_EVENT;
//             break;
//     }

//     return e;
// }

// /*---------------------------- Module Variables ---------------------------*/
// // everybody needs a state variable, you may need others as well.
// // type of state variable should match htat of enum in header file
// static TemplateState_t CurrentState;

// // with the introduction of Gen2, we need a module level Priority var as well
// static uint8_t MyPriority;                                                                                                                                                                                                                                                                                                                                                        ; // In ms, rate at which we go through each step

// uint32_t IR_Read_Freq;   // Variable for the frequency at which teh value the IR sensor is reading is at

// uint32_t Target_Freq = 1427;     // The Frequnecy of the Beacon
// uint32_t DeadBand = 7;          // Allow some wiggle room


// // --------Interrupt Variables ---------

// // Variables for Beacon
// volatile uint16_t CaptureTime;
// volatile uint32_t NewCaptureTime;
// volatile uint32_t PrevCaptureTime = 0;

// volatile uint32_t RolloverCount = 0;
// volatile uint32_t PeriodTicks = 0;

// // Variabls for Tape
// volatile uint32_t TapeFound = 0;
// volatile uint32_t BlackLineThreshold = 800; // Value I found from testing to be the switch point

// volatile bool STOP_Var = false;
// volatile bool Align = false;
// volatile bool Tape = false;


// // --------Event Conversion Variables --------- (i.e Event_new_Command)
// uint8_t Last_Copy_EventParam = 0;


// /*------------------------------ Module Code ------------------------------*/
// /****************************************************************************
//  Function
//      InitMotorPWMServiceFSM

//  Parameters
//      uint8_t : the priorty of this service

//  Returns
//      bool, false if error in initialization, true otherwise

//  Description
//      Saves away the priority, sets up the initial transition and does any
//      other required initialization for this state machine
//  Notes

//  Author
//      J. Edward Carryer, 10/23/11, 18:55
// ****************************************************************************/
// bool InitMotorPWMServiceFSM(uint8_t Priority)
// {
//   ES_Event_t ThisEvent;

//   MyPriority = Priority;
//   // put us into the Initial PseudoState
//   CurrentState = InitPState;
  
//  InitInputCapture();
//   // ---------- Motor 1 -------------
//   // Set Pins to digitlal outputs
//   // L293NE -> 2A
//   ANSELBbits.ANSB13 = 0;  // Disable analog
//   TRISBbits.TRISB13 = 0;  // 0 = output
//   //LATBbits.LATB2 = 1;  // Set pin high

//   // L293NE -> 1A
//   //ANSELAbits.ANSB12 = 0;  // Disable analog
//   TRISBbits.TRISB12 = 0;  // 0 = output
  
//   // L293NE -> EN12
//   ANSELBbits.ANSB3 = 0;  // Disable analog
//   TRISBbits.TRISB3 = 0;  // 0 = output


//   // ---------- Motor 2 -------------
//   // L293NE -> 4A
//   ANSELBbits.ANSB15 = 0;  // Disable analog
//   TRISBbits.TRISB15 = 0;  // 0 = output
//   //LATBbits.LATB5 = 1;  // Set pin high

//   // L293NE -> 3A
//   //ANSELAbits.ANSB10 = 0;  // Disable analog
//   TRISBbits.TRISB10 = 0;  // 0 = output
  
//   // L293NE -> EN34
//   //ANSELBbits.ANSB8 = 0;  // Disable analog
//   TRISBbits.TRISB8 = 0;  // 0 = output

//   // ----------- Sensors ------------
//   // Line Decector
// //  //ANSELAbits.ANSA4 = 0;  // Disable analog
// //  TRISAbits.TRISA4 = 1;  // 1 = input
//   // Dealt with in AD service -> Uses A1 pin
  
//   // Beacon
//   ANSELBbits.ANSB2 = 0;  // Disable analog
//   TRISBbits.TRISB2 = 1;  // 1 = input


//   // *********** Timer2 SETUP *********
//   T2CONbits.ON = 0;     // Stop Timer
//   T2CONbits.TCKPS = 0b011;  // 1:8 prescaler
//   PR2 = 9999;          // 20MHZ / (8*(PR2+1)) -> Pr2 = 250 Hz
//   TMR2 = PR2;           
//   T2CONbits.ON = 1;     // Start Timer
//   // ************************



//    // *********** Setting up PWM + Confifure OC Channel *********
//   OC1CONbits.ON = 0;    // Turn off

//   OC1CONbits.OCM = 0b110; // PWM mode
//   OC1CONbits.OCTSEL = 0;    // Timer 2
  
//   OC1R = 0;
//   OC1RS = 0;        // Set to half, 50% duty cycle

//   //OC1CONbits.ON = 1;    // Turn on.

//   // Setting up the second OC Channel
//   OC2CONbits.ON = 0;    // Turn off

//   OC2CONbits.OCM = 0b110; // PWM mode
//   OC2CONbits.OCTSEL = 0;    // Timer 2
  
//   OC2R = 0;
//   OC2RS = 0;        // Set to 0% duty cycle to start
//   //OC2CONbits.ON = 1;    // Turn on.

//   // ************************


//   /* OC to PPS code in PIC 32
//   OC1	  0b0101
//   OC2	  0b0101
//   OC3	  0b0101
//   OC4	  0b0101
//   OC5	  0b0101
//   */

//   RPB3R = 0b0101;        // Map OC1 to RB3 -> L293NE EN12
//   //RPB4R = 0b0101;     // Map OC1 to RA3 -> L293NE 1A
//   RPB8R = 0b0101;      // Map OC2 to RB8 -> L293NE EN34


//   // **** Turn ON OC Channels ******
//   OC1CONbits.ON = 1;    // Turn on.
//   OC2CONbits.ON = 1;    // Turn on.
//   // *******************************


//   // post the initial transition event
//   ThisEvent.EventType = ES_INIT;
//   if (ES_PostToService(MyPriority, ThisEvent) == true)
//   {
//     return true;
//   }
//   else
//   {
//     return false;
//   }
// }

// /****************************************************************************
//  Function
//      PostMotorPWMServiceFSM

//  Parameters
//      EF_Event_t ThisEvent , the event to post to the queue

//  Returns
//      boolean False if the Enqueue operation failed, True otherwise

//  Description
//      Posts an event to this state machine's queue
//  Notes

//  Author
//      J. Edward Carryer, 10/23/11, 19:25
// ****************************************************************************/
// bool PostMotorPWMServiceFSM(ES_Event_t ThisEvent)
// {
//   return ES_PostToService(MyPriority, ThisEvent);
// }

// /****************************************************************************
//  Function
//     RunTemplateFSM

//  Parameters
//    ES_Event_t : the event to process

//  Returns
//    ES_Event_t, ES_NO_EVENT if no error ES_ERROR otherwise

//  Description
//    add your description here
//  Notes
//    uses nested switch/case to implement the machine.
//  Author
//    J. Edward Carryer, 01/15/12, 15:23
// ****************************************************************************/
// ES_Event_t RunMotorPWMServiceFSM(ES_Event_t ThisEvent)
// {
//   ES_Event_t ReturnEvent;
//   ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

//   switch (CurrentState)
//   {
//     case InitPState:        // If current state is initial Psedudo State
//     {
//       if (ThisEvent.EventType == ES_INIT)    // only respond to ES_Init
//       {
//         // this is where you would put any actions associated with the
//         // transition from the initial pseudo-state into the actual
//         // initial state

//         // now put the machine into the actual initial state
//         CurrentState = UpdatePWM;
//         //DB_printf("Type a Character\r\n");
//         //DB_printf("0 = ES_STOP\r\n");

//         //DB_printf("1 = ES_DriveForward_half\r\n");
//         //DB_printf("2 = ES_DriveForward_full\r\n");
//         //DB_printf("3 = ES_DriveBackward_half\r\n");
//         //DB_printf("4 = ES_DriveBackward_full\r\n");

//         //DB_printf("q = ES_RotateCCW_90\r\n");
//         //DB_printf("w = ES_RotateCCW_45\r\n");
//         //DB_printf("e = ES_RotateCW_45\r\n");
//         //DB_printf("r = ES_RotateCW_90\r\n");

//         //DB_printf("a = ES_Align\r\n");
//         //DB_printf("t = ES_Tape\r\n");

//       }
//     }
//     break;


//     case UpdatePWM:        // If current state is state one
//     {
//       switch (ThisEvent.EventType)
//       {
//         // This case is where we take the ES_NEW_COMMAND from COmmand Generetor and convert into an event for this service
//         case ES_NEW_MOTOR_COMMAND:

//         {
//           uint8_t Copy_EventParam = ThisEvent.EventParam;
          
//           if (Copy_EventParam != Last_Copy_EventParam) {
//             // Take the Event Param (i.e the command from Command Generator) and make it an event
//             ES_Event_t New_Event = MapCommandToMotorEvent(ThisEvent.EventParam);

//             // Post new event
//             PostMotorPWMServiceFSM(New_Event);
//           }
          
//           Last_Copy_EventParam = Copy_EventParam;
//         }

//         break;


//         case ES_STOP:

//         {
//           //DB_printf("Case: ES_STOP\r\n");
//           // Set both to 0 PWM o fully stop
//           OC1RS = 0;
//           OC2RS = 0;
          
//           // Set all motors to 0
//           Motor1_1A = 0;
//           Motor1_2A = 0;
//           Motor2_3A = 0;
//           Motor2_4A = 0;
//         }

//         break;


//         case ES_RotateCW_90:

//         {
//           //DB_printf("Case: RotateCW 90\r\n");
//           // Rotate Code
//           OC1RS = MotorHalfSpeed;   // Set to half duty cycle
//           OC2RS = MotorHalfSpeed;  // half duty

//           // Make Motor 1 go forward
//           Motor1_1A = 1;  // Set 1A pin high
//           Motor1_2A = 0;  // Set 2A pin Low
          
//           // Make Motor 2 Go Back
//           Motor2_3A = 0;
//           Motor2_4A = 1;

//           // Start Timer
//           Rotate90_Time;
//         }

//         break;


//         case ES_RotateCW_45:

//         {
//           //DB_printf("Case: RotateCW 45\r\n");
//           // Rotate Code
//           OC1RS = MotorHalfSpeed;   // Set to half duty cycle
//           OC2RS = MotorHalfSpeed;

//           // Make Motor 1 go forward
//           Motor1_1A = 1;  // Set 1A pin high
//           Motor1_2A = 0;  // Set 2A pin Low
          
//           // Motor 2 go back
//           Motor2_3A = 0;
//           Motor2_4A = 1;

//           // Start Timer
//           Rotate45_Time;
//         }

//         break;


//         case ES_RotateCCW_90:

//         {
//           //DB_printf("Case: RotateCCW 90\r\n");
//           // Rotate Code
//           OC1RS = MotorHalfSpeed; // half duty
//           OC2RS = MotorHalfSpeed;   // Set to half duty cycle

//           // Make Motor 2 go forward
//           Motor2_3A = 1;  // Set 3A pin high
//           Motor2_4A = 0;  // Set 4A pin Low
          
//           // Motor 1 Back
//           Motor1_1A = 0;
//           Motor1_2A = 1;

//           // Start Timer
//           Rotate90_Time;
//         }

//         break;


//         case ES_RotateCCW_45:

//         {
//           //DB_printf("Case: RotateCCW 45\r\n");
//           // Rotate code
//           OC1RS = MotorHalfSpeed;
//           OC2RS = MotorHalfSpeed;   // Set to half duty cycle

//           // Make Motor 2 go forward
//           Motor2_3A = 1;  // Set 3A pin high
//           Motor2_4A = 0;  // Set 4A pin Low
          
//           // Motor 1 Back
//           Motor1_1A = 0;
//           Motor1_2A = 1;

//           // Start Timer
//           Rotate45_Time;
//         }

//         break;

        
//         case ES_DriveForward_half:

//         {
//           //DB_printf("Case: Drive Forward Half\r\n");
//           // Set both to 50% PWM to move forward
//           OC1RS = MotorHalfSpeed;
//           OC2RS = MotorHalfSpeed;   // Set to half duty cycle
          
//           // Make Motor 1 go forward
//           Motor1_1A = 1;  // Set 1A pin high
//           Motor1_2A = 0;  // Set 2A pin Low

//           // Make Motor 2 go forward
//           Motor2_3A = 1;  // Set 3A pin high
//           Motor2_4A = 0;  // Set 4A pin Low
//         }

//         break;


//         case ES_DriveForward_full:

//         {
//            //DB_printf("Case: Drive Forward Full\r\n");
//           // Set both to 100% PWM to move forward
//           OC1RS = MotorMaxSpeed;
//           OC2RS = MotorMaxSpeed;   // Set to half duty cycle
          
//           // Make Motor 1 go forward
//           Motor1_1A = 1;  // Set 1A pin high
//           Motor1_2A = 0;  // Set 2A pin Low

//           // Make Motor 2 go forward
//           Motor2_3A = 1;  // Set 3A pin high
//           Motor2_4A = 0;  // Set 4A pin Low
//         }

//         break;


//         case ES_DriveBackward_half:

//         {
//           //DB_printf("Case: Drive Backward Half\r\n");
//           // Set both to 50% PWM
//           OC1RS = MotorHalfSpeed;
//           OC2RS = MotorHalfSpeed;   
          
//           // Make Motor 1 go backward
//           Motor1_1A = 0;  // Set 1A pin high
//           Motor1_2A = 1;  // Set 2A pin Low

//           // Make Motor 2 go backward
//           Motor2_3A = 0;  // Set 3A pin high
//           Motor2_4A = 1;  // Set 4A pin Low
//         }

//         break;


//         case ES_DriveBackward_full:

//         {
//           //DB_printf("Case: Drive Backward Full\r\n");
//           // Set both to 100% PWM 
//           OC1RS = MotorMaxSpeed;
//           OC2RS = MotorMaxSpeed;  
          
//           // Make Motor 1 go backward
//           Motor1_1A = 0;  // Set 1A pin high
//           Motor1_2A = 1;  // Set 2A pin Low

//           // Make Motor 2 go backward
//           Motor2_3A = 0;  // Set 3A pin high
//           Motor2_4A = 1;  // Set 4A pin Low
//         }
        
//         break;


//         case ES_Align:

//         {
//           //DB_printf("Case: ES_Align\r\n");
//           // Reset stopping Variable
//           STOP_Var = false;
          
//           // set flag that we are in align code
//           Align = true;

//           // Clear Previous Flag declaration
//           IFS0CLR = _IFS0_IC1IF_MASK;

//           // Rotate code
//           OC1RS = MotorHalfSpeed;
//           OC2RS = MotorHalfSpeed;   // Set to half duty cycle

//           // Make Motor 2 go forward
//           Motor2_3A = 1;  // Set 3A pin high
//           Motor2_4A = 0;  // Set 4A pin Low

//           // Motor 1 Back
//           Motor1_1A = 0;
//           Motor1_2A = 1;
//         }

//         break;

        
//         case ES_Tape:
        
//         { // Same Code as move forward
//           //DB_printf("Case: ES_TAPE\r\n");

//           // Reset stopping Variable
//           STOP_Var = false;
          
//           // set flag that we are in Tape code
//           Tape = true;

//           // Set both to 50% PWM to move forward
//           OC1RS = MotorMaxSpeed;
//           OC2RS = MotorMaxSpeed;   // Test these variables Make sure it doesn't drift
          
//           // Make Motor 1 go forward
//           Motor1_1A = 1;  // Set 1A pin high
//           Motor1_2A = 0;  // Set 2A pin Low

//           // Make Motor 2 go forward
//           Motor2_3A = 1;  // Set 3A pin high
//           Motor2_4A = 0;  // Set 4A pin Low
//         }

//         break;
        
        
//         case ES_TIMEOUT:
//         {
//           // ON Timeout: STOP
//           ES_Event_t Stop_Timeout = {.EventType = ES_STOP, .EventParam = 0};

//           // Post new event
//           PostMotorPWMServiceFSM(Stop_Timeout);
//         }
        
//         break;
        
        
//         case ES_NEW_KEY: {
//             //DB_printf("ES_NEW_KEY received with -> %c <- in Service \r\n", (char)ThisEvent.EventParam);
//             // Get the char pressed
//             char k = (char)ThisEvent.EventParam;
            
//             ////DB_printf("Key Pressed %c\r\n", (char) k);
            
//             ES_Event_t e = { .EventType = ES_NO_EVENT, .EventParam = 0 };
            
//             // Post an event depending on char
//             switch (k) {
//                 // ---- Stop ----
//                 case '0': e.EventType = ES_STOP; break;

//                 // ---- Forward / Backward ----
//                 case '1': e.EventType = ES_DriveForward_half; break;
//                 case '2': e.EventType = ES_DriveForward_full; break;
//                 case '3': e.EventType = ES_DriveBackward_half; break;
//                 case '4': e.EventType = ES_DriveBackward_full; break;

//                 // ---- Rotations ----
//                 case 'q': e.EventType = ES_RotateCCW_90; break;
//                 case 'w': e.EventType = ES_RotateCCW_45; break;
//                 case 'e': e.EventType = ES_RotateCW_45;  break;
//                 case 'r': e.EventType = ES_RotateCW_90;  break;

//                 // ---- Special behaviors ----
//                 case 'a': e.EventType = ES_Align; break; // your code starts rotating + enables beacon stop logic
//                 case 't': e.EventType = ES_Tape;  break; // your code drives forward + enables tape stop logic

//                 default:
//                     // ignore unknown key
//                     break;
//             }

//             // Re-post as a real motor event
//             if (e.EventType != ES_NO_EVENT) {
//                 PostMotorPWMServiceFSM(e);
//             }

//             break;
//         }


//         // repeat cases as required for relevant events
//         default:
//           ;
//       }  // end switch on CurrentEvent
//     }
    
//     break;
//     // repeat state pattern as required for other states
//     default:
//       ;
//   }                                   // end switch on Current State
//   return ReturnEvent;
// }


// /****************************************************************************
//  Function
//      QueryTemplateSM

//  Parameters
//      None

//  Returns
//      TemplateState_t The current state of the Template state machine

//  Description
//      returns the current state of the Template state machine
//  Notes

//  Author
//      J. Edward Carryer, 10/23/11, 19:21
// ****************************************************************************/
// TemplateState_t QueryMotorPWMServiceFSM(void)
// {
//   return CurrentState;
// }

// /***************************************************************************
//  private functions
//  ***************************************************************************/

// // ISR for tape and for Beam. Assume beam 
// void InitInputCapture(void) {
//     // disable interrupts
//     __builtin_disable_interrupts();

//     // Set encoder pin to input
//     ANSELBbits.ANSB2 = 0;  // Disable analog
//     TRISBbits.TRISB2 = 1;  // 1 = input

//     // Mapping RPB2 to IC1
//     IC1Rbits.IC1R = 0b0100;

//     // *********** Timer3 SETUP *********
//     T3CONbits.ON = 0;     // Stop Timer
//     T3CONbits.TCKPS = 0;  // 1:1 prescaler
//     PR3 = 0xFFFF;          // free run max
//     TMR3 = 0;           
// //    T3CONbits.ON = 1;     // Start Timer
//     // ****************

//     IFS0CLR = _IFS0_T3IF_MASK;      // Clear timer 3 interrupt falg status
//     IEC0CLR = _IEC0_T3IE_MASK;      // Disable timer 3 inteerupts 

//     // *********** Timer4 SETUP *********
//     T4CONbits.ON = 0; // Stop Timer
//     T4CONbits.TCKPS = 0b011; // 1:8 prescaler
//     PR4 = 4999; // 500 Hz -> Fires every 2 ms
//     TMR4 = 0;
//     // ****************
    
//     IFS0CLR = _IFS0_T4IF_MASK;      // Clear timer 4 interrupt falg status
//     IEC0CLR = _IEC0_T4IE_MASK;      // Disable timer 4 inteerupts 

//     // *********** IC1 SETUP *********
//     IC1CONbits.ON = 0;       // disable before config
//     IC1CONbits.ICTMR = 0;    // 0 = Timer3 is capture timebase
//     IC1CONbits.ICI = 0;      // interrupt on every capture
//     IC1CONbits.C32 = 0;      // 16-bit capture mode
//     IC1CONbits.ICM = 0b011;  // capture every rising edge (common choice)
//     IFS0CLR = _IFS0_IC1IF_MASK;     // CLear Inout Captuer interrupt falg 
//     IEC0CLR = _IEC0_IC1IE_MASK;     // Disable 
//     // ****************

    
//     IC1CONbits.ON = 1;       // Enable IC1
//     T3CONbits.ON = 1;     // Start Timer 3
//     T4CONbits.ON = 1;     // Start TImer 4

//     // ****** Turning everything on *******
//     // Set Prioirties
//     IPC3bits.T3IP = 5;
//     IPC3bits.T3IS = 0;
    
//     IPC4bits.T4IP = 4;
//     IPC4bits.T4IS = 0;

//     IPC1bits.IC1IP = 6;
//     IPC1bits.IC1IS = 0;

//     // Enable Both interrupts
//     IFS0CLR = _IFS0_T3IF_MASK;
//     IEC0SET = _IEC0_T3IE_MASK;
    
//     IFS0CLR = _IFS0_T4IF_MASK;
//     IEC0SET = _IEC0_T4IE_MASK;

//     IFS0CLR = _IFS0_IC1IF_MASK;
//     IEC0SET = _IEC0_IC1IE_MASK;
//     // ****************

        
//     // enable interrupts
//     __builtin_enable_interrupts();
// }

// void __ISR(_TIMER_3_VECTOR, IPL5SOFT) RolloverISR(void) 
// {  
//     // disable interrupts
//     __builtin_disable_interrupts();
//     // timer 3
//     // If T3IF is pending
//     if (IFS0bits.T3IF) {
//         RolloverCount++;
//         IFS0CLR = _IFS0_T3IF_MASK;
//     }
    
//     // enable interrupts
//     __builtin_enable_interrupts();
// }


// void __ISR(_INPUT_CAPTURE_1_VECTOR, IPL6AUTO) BeaconISR(void){
//     // Read the ICxBUF into local variable
//     CaptureTime = (uint16_t)IC1BUF;

//     // Clean the capture Interrupt
//     if (IFS0bits.T3IF && (CaptureTime < 0x8000u)) {
//         RolloverCount++;
//         IFS0CLR = _IFS0_T3IF_MASK;
//     }

//     NewCaptureTime = (RolloverCount << 16) | (uint32_t)CaptureTime;

//     if (PrevCaptureTime != 0) {     // Not first time around
//         // Find time between Capture Times
//         PeriodTicks = NewCaptureTime - PrevCaptureTime;
//         // Set Flag
//         // NewEdgeFlag = 1;
//         IR_Read_Freq = 20000000UL / PeriodTicks;        // (PBCLK / prescaler for TImer 3 (1)) / Period Ticks


//         // Check if within Frequency Range
//         if (Align && IR_Read_Freq < (Target_Freq + DeadBand) && IR_Read_Freq > (Target_Freq - DeadBand)) {
//             // Stop motors
//             STOP_Var = true;
//             //OC1RS = 0;
//             //OC2RS = 0;
            
//             // Reset Align Only
//             Align = false;
//         }
//     } 

    
//     // Reset for next time
//     PrevCaptureTime = NewCaptureTime;

//     // Clear IC1 interrupt flag
//     IFS0CLR = _IFS0_IC1IF_MASK;
// }


// void __ISR(_TIMER_4_VECTOR, IPL4SOFT) TapeISR(void) 
// {
//     // Clear the Interrupt
//     IFS0CLR = _IFS0_T4IF_MASK;

//     TapeFound = getPotVal();
    
//     // // Debug statement
//     // //DB_printf("TAPE THRESHOLD: %d\n", TapeFound);

//     if (Tape && TapeFound > BlackLineThreshold) {
//         STOP_Var = true;

//         // Reset Tape
//         Tape = false;
//     }
// }