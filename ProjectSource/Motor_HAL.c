/****************************************************************************
 Module
   Motor_HAL.c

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
#include "dbprintf.h"
#include <sys/attribs.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <xc.h>

/*----------------------------- Module Defines ----------------------------*/
#define LEFT_MOTOR_INT   0   // INT0
#define RIGHT_MOTOR_INT  1   // INT1

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine. They should be functions
   relevant to the behavior of this state machine
*/

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well.
// type of state variable should match htat of enum in header file
static volatile int32_t LeftTicks  = 0;
static volatile int32_t RightTicks = 0;

// Set OCxRS channels for each motor
static MotorSetup_t Motors[] = {
  {&OC4RS},   // Left Motor (index 0)
  {&OC3RS}    // Right Motor (index 1)
};


/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
  motorSetSpeed

 Parameters
  Motor_t motor (MOTOR_LEFT or MOTOR_RIGHT), dutyCycle (unsigned).
  DC < 0: backwards
  DC = 0: stopped
  DC > 0: forwards

 Returns
  None

 Description
  Takes in motor (left or right) and sets the speed accordingly. 
  This drive brake method uses 1 PWM pin and 1 I/O pin per motor.
  FORWARD: I/O pin is set to high, so drive happens during low-portion
  of duty cycle
  REVERSE: I/O pin is set to low, so drive happens during high-portion 
  of duty cycle

 Notes

 Author
     Dani Algazi, 2/16/26, 11:51
****************************************************************************/
void motorSetSpeed(Motor_t whichMotor, int8_t dutyCycle) {

  // Make sure parameters are valid
  if (whichMotor > 1) return; // Ensure valid motor chosen
  if (dutyCycle > 100) dutyCycle = 100;   // Max DC = 100%
  if (dutyCycle < -100) dutyCycle = -100; // Min DC = -100%

  // Set speed from duty cycle
  uint32_t fwdSpeed = (int32_t)((PR2 * abs(100 - dutyCycle)) / 100);
  uint32_t reverseSpeed = (int32_t)((PR2 * abs(dutyCycle)) / 100);

  // Make a pointer to the chosen motor's pin addresses
  const MotorSetup_t *currentMotor = &Motors[whichMotor];

  // Set motor direction and speed
  switch(whichMotor) {
    case MOTOR_LEFT:
    {
      if (dutyCycle > 0) {            // Forward
        *currentMotor->pin_OCxRS = fwdSpeed;
        LATBbits.LATB3 = 1;

      } else if (dutyCycle == 0) {    // Stop
        *currentMotor->pin_OCxRS = 0;
        LATBbits.LATB3 = 0;
      } else {                        // Reverse
        *currentMotor->pin_OCxRS = reverseSpeed;
        LATBbits.LATB3 = 0;
      }
    }
    break;

    case MOTOR_RIGHT:
    {
      if (dutyCycle > 0) {            // Forward
        *currentMotor->pin_OCxRS = fwdSpeed;
        LATBbits.LATB11 = 1;

      } else if (dutyCycle == 0) {    // Stop
        *currentMotor->pin_OCxRS = 0;
        LATBbits.LATB11 = 0;
      } else {                        // Reverse
        *currentMotor->pin_OCxRS = reverseSpeed;
        LATBbits.LATB11 = 0;
      }
    }
    break;

    default:
      ;
  }

}


/****************************************************************************
 Function
  motorInit

 Parameters
  None

 Returns
  None

 Description
  Sets up both motors with PWM channels, pin assignments, etc.

 Notes

 Author
     Dani Algazi, 2/16/26, 11:51
****************************************************************************/
void motorInit(void) {

  // ---------- Digital Output Pin Setup -------------
  // Set pins to digital pins (0)
  ANSELBbits.ANSB2 = 0;   // Left Motor Pin 1
  ANSELBbits.ANSB3 = 0;   // Left Motor Pin 2
//  ANSELBbits.ANSB10 = 0;  // Right Motor Pin 1
//  ANSELBbits.ANSB11 = 0;  // Right Motor Pin 2

  // Set pins to output pins (0)
  TRISBbits.TRISB2 = 0;   // Left motor pin 1
  TRISBbits.TRISB3 = 0;   // Left motor pin 2
  TRISBbits.TRISB10 = 0;  // Right motor pin 1
  TRISBbits.TRISB11 = 0;  // Right motor pin 2

  // ---------- Timer 2 Setup -------------
  T2CONbits.ON = 0;         // Stop Timer
  T2CONbits.TCKPS = 0b000;  // 1:1 prescaler
  // TODO: measure winding resistance and determine appropriate frequency
  PR2 = 2856;               // 20MHZ / (1*(PR2+1)) -> f_pwm = 7000 Hz
  TMR2 = 0;                 // Set timer to 0 at start (note: previously set tmr2=pr2 which worked)
  T2CONbits.ON = 1;         // Start Timer

  // ---------- PWM and OC Setup -------------
  /*
  Each motor has 2 pins, each of which is PWM'ed for drive brake mode.
  Each pin uses a diff OCx.
  */

  // Turn off OC 3 and 4 during setup
  OC3CONbits.ON = 0; 
  OC4CONbits.ON = 0; 

  // Set OC3 and OC4 as PWM mode
  OC3CONbits.OCM = 0b110;
  OC4CONbits.OCM = 0b110;

  // Use timer 2 for OC 3 and 4
  OC3CONbits.OCTSEL = 0;
  OC4CONbits.OCTSEL = 0;

  // Initialize OCxR and OCxRS for 3 and 4
  OC3R = 0;
  OC4R = 0;

  OC3RS = 0;
  OC4RS = 0;

  // Map OC to PPS (Table 11-2)
  /* OC to PPS code in PIC 32
  OC1	  0b0101
  OC2	  0b0101
  OC3	  0b0101
  OC4	  0b0101
  OC5	  0b0110
  */

  RPB2R = 0b0101;     // Map OC4 to RB2 (Left Motor Pin 1)
  RPB10R = 0b0101;    // Map OC3 to RB10 (Right Motor Pin 1)

  // Turn on OC3 and OC4 to finish setup
  OC3CONbits.ON = 1;
  OC4CONbits.ON = 1;
}


/****************************************************************************
 Function
  EncoderInit

 Parameters
  None

 Returns
  None

 Description
  Sets up both the encoders with PWM channels, pin assignments, etc.

 Notes

 Author
     Daniel Rullan, 2/16/26, 11:51
****************************************************************************/
void EncoderInit(void)
{
  //ANSELBbits.ANSB8 = 0;
  //ANSELBbits.ANSB9 = 0;
  TRISBbits.TRISB8 = 1;
  TRISBbits.TRISB9 = 1;

   __builtin_disable_interrupts();

    // 1) Map pins to INT lines (PPS)
    INT1Rbits.INT1R = 0b0100; // Mapping INT 1 to RPB9 -> left
    INT3Rbits.INT3R = 0b0100; // Mapping INT 3 to RPb8 -> Right

    // 2) Configure INT0/INT1 edge polarity (rising edge typical)
    // INT1:
    INTCONbits.INT1EP = 0;   // 0 = rising edge, 1 = falling edge 

    // INT3:
    INTCONbits.INT3EP = 0;

    // 3) Clear flags
    IFS0CLR = _IFS0_INT1IF_MASK;
    IFS0CLR = _IFS0_INT3IF_MASK;

    // 4) Set priorities
    IPC1bits.INT1IP = 6;  IPC1bits.INT1IS = 0;
    IPC3bits.INT3IP = 6;  IPC3bits.INT3IS = 0;

    // 5) Enable interrupts
    IEC0SET = _IEC0_INT1IE_MASK;
    IEC0SET = _IEC0_INT3IE_MASK;

    __builtin_enable_interrupts();
}

/************* Useful Functions for Dealing with Encoders **********/

int32_t Encoder_LeftTicks(void)  { 
  return LeftTicks; 
}

int32_t Encoder_RightTicks(void) { 
  return RightTicks; 
}

void Encoder_Reset(void)
{
    __builtin_disable_interrupts();
    LeftTicks = 0;
    RightTicks = 0;
    __builtin_enable_interrupts();
}

void Encoder_ResetLeft(void)
{
    __builtin_disable_interrupts();
    LeftTicks = 0;
    __builtin_enable_interrupts();
}

void Encoder_ResetRight(void)
{
    __builtin_disable_interrupts();
    RightTicks = 0;
    __builtin_enable_interrupts();
}

// -------- ISRs --------

// INT1 -> Left encoder tick
void __ISR(_EXTERNAL_1_VECTOR, IPL6SOFT) INT1_ISR(void)
{
    LeftTicks++;
    IFS0CLR = _IFS0_INT1IF_MASK;
}

// INT3 -> Right encoder tick
void __ISR(_EXTERNAL_3_VECTOR, IPL6SOFT) INT3_ISR(void)
{
    RightTicks++;
    IFS0CLR = _IFS0_INT3IF_MASK;
}
