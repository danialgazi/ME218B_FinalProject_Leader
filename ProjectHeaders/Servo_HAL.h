/****************************************************************************
 Module
   Servo_HAL.h

 Revision
   1.0.1

 Description
   Servo HAL header for simplifying Servo direction, speed, etc. in other functions

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 03/03/26 13:31 DA       Creation of HAL
****************************************************************************/

#ifndef Servo_HAL
#define Servo_HAL

#include <stdbool.h> 
#include <stdint.h>

// typedef enum { 
//   SERVO_ = 0,   // Robot's left motor
//   MOTOR_RIGHT = 1   // Robot's right motor
// } Motor_t;

// typedef struct {
//   volatile uint32_t * const pin1_OCxRS;       // Motor Pin1 duty cycle OC
//   volatile uint32_t * const pin2_OCxRS;        // Motor Pin2 duty cycle OC
// } MotorSetup_t;

// ******************** PUBLIC FUNCTIONS ***********************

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
  Takes in motor (left or right) and sets the duty cycle accordingly.
   
Example
  motorSetSpeed(MOTOR_LEFT, -20);
****************************************************************************/
// void motorSetSpeed(Motor_t whichMotor, int8_t dutyCycle);


/****************************************************************************
 Function
  motorInit

 Parameters
  None

 Returns
  None

 Description
  Sets up both motors with PWM channels, pin assignments, etc.
   
Example
  
****************************************************************************/
// void motorInit(void);


#endif //Motor_HAL defined
