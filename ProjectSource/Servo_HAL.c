/****************************************************************************
 Module
   Servo_HAL.c

 Revision
   1.0.1

 Description
   Servo Motor HAL for simplifying motor direction and angle in other modules

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 03/03/26 11:53 DA       Creation of HAL
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "Servo_HAL.h"
#include "dbprintf.h"
#include <sys/attribs.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <xc.h>

/*----------------------------- Module Defines ----------------------------*/
#define ARM_SERVO_INT    0   // INT0
#define PADDLE_SERVO_INT 1   // INT1
#define FLAG_SERVO_INT   2   // INT2

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine. They should be functions
   relevant to the behavior of this state machine
*/

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well.
// type of state variable should match htat of enum in header file


// Set OCxRS channels for Pins 1 and 2 on each motor
//static MotorSetup_t Motors[] = {
//  {&OC4RS, &OC1RS},   // Left Motor (index 0)
//  {&OC2RS, &OC3RS}    // Right Motor (index 1)
//};


/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
  Name

 Parameters
  None

 Returns
  None

 Description
  None

 Notes

 Author
     Dani Algazi, 2/16/26, 11:51
****************************************************************************/
