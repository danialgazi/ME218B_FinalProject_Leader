/****************************************************************************
 Module
   Motor_HAL.h

 Revision
   1.0.1

 Description
   Motor HAL header for simplifying motor direction, speed, etc. in other functions

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 02/16/26 11:53 DA       Creation of HAL
****************************************************************************/

#ifndef Motor_HAL
#define Motor_HAL

#include <stdbool.h> 
#include <stdint.h>

typedef enum { 
  MOTOR_LEFT = 0,   // Robot's left motor
  MOTOR_RIGHT = 1   // Robot's right motor
} Motor_t;

typedef struct {
  volatile uint32_t * const pin1_OCxRS;       // Motor Pin1 duty cycle OC
  volatile uint32_t * const pin2_OCxRS;        // Motor Pin2 duty cycle OC
} MotorSetup_t;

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
void motorSetSpeed(Motor_t whichMotor, int8_t dutyCycle);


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
void motorInit(void);


/****************************************************************************
 Function
  EncoderInit

 Parameters
  None

 Returns
  None

 Description
  Sets up both encoders for both motors, external interrupts
   
Example
  
****************************************************************************/
void EncoderInit(void);


/****************************************************************************
 Function
  Encoder_LeftTicks

 Parameters
  None

 Returns
  None

 Description
  Returns the current value of ticks on left motor
   
Example
  
****************************************************************************/
int32_t Encoder_LeftTicks(void);


/****************************************************************************
 Function
  Encoder_RightTicks

 Parameters
  None

 Returns
  None

 Description
  Returns the current value of ticks on right motor
   
Example
  
****************************************************************************/
int32_t Encoder_RightTicks(void);


/****************************************************************************
 Function
  Encoder_Reset

 Parameters
  None

 Returns
  None

 Description
  Resets both LeftTicks and Right Ticks to 0
   
Example
  
****************************************************************************/
void Encoder_Reset(void);


/****************************************************************************
 Function
  Encoder_ResetLeft

 Parameters
  None

 Returns
  None

 Description
  Resets ONLY LeftTicks to 0 
   
Example
  
****************************************************************************/
void Encoder_ResetLeft(void);


/****************************************************************************
 Function
  Encoder_ResetLeft

 Parameters
  None

 Returns
  None

 Description
  Resets ONLY RightTicks to 0 
   
Example
  
****************************************************************************/
void Encoder_ResetRight(void);


#endif //Motor_HAL defined
