/****************************************************************************
 Module
   MotorModule.h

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

#ifndef MOTOR_MODULE_H
#define MOTOR_MODULE_H

#include <stdbool.h> 
#include <stdint.h>
//#include "ES_Configure.h" /* gets us event definitions */
//#include "ES_Types.h"     /* gets bool type for returns */
#include "ES_Framework.h"

bool InitMotorModuleService(uint8_t Priority);
bool PostMotorModuleService(ES_Event_t ThisEvent);
ES_Event_t RunMotorModuleService(ES_Event_t ThisEvent);
//TemplateState_t QueryMotorModuleService(void);

// ******************** PUBLIC FUNCTIONS ***********************

/****************************************************************************
 Function
  MotorStop() 

 Parameters

 Returns
  None

 Description
  Stops motors
   
Example
****************************************************************************/
void MotorStop();


/****************************************************************************
 Function
  MotorEditSpeed

 Parameters

 Returns
  None

 Description
  Edits the speed wihtout affecting the encoder counts
   
Example
****************************************************************************/
void MotorEditSpeed(int8_t speed_left, int8_t speed_right);


/****************************************************************************
 Function
  motorInit

 Parameters
  None

 Returns
  None

 Description
  Turns motor x distance in mm based on inputted dsitance and at inputted speed foreward
   
Example
  
****************************************************************************/
void MotorMoveForward(uint32_t distance, int8_t speed);


/****************************************************************************
 Function
  EncoderInit

 Parameters
  None

 Returns
  None

 Description
  Turns motor x distance in mm based on inputted dsitance and at inputted speed backwards
   
Example
  
****************************************************************************/
void MotorMoveBackward(uint32_t distance, int8_t speed); 


/****************************************************************************
 Function
  Encoder_LeftTicks

 Parameters
  None

 Returns
  None

 Description
  Turns motor x degrees based on inputted angle and at inputted speed Clock Wise
   
Example
  
****************************************************************************/
void MotorRotateCW(uint32_t angle, int8_t speed); 


/****************************************************************************
 Function
  MotorRotateCCW

 Parameters
  None

 Returns
  None

 Description
  Turns motor x degrees based on inputted angle and at inputted speed Counter Clock Wise
   
Example
  
****************************************************************************/
 void MotorRotateCCW(uint32_t angle, int8_t speed); 

#endif

