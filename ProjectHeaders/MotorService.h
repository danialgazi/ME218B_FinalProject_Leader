// /****************************************************************************

//   Header file for template Flat Sate Machine
//   based on the Gen2 Events and Services Framework

//  ****************************************************************************/

// #ifndef FSMMotorService_H
// #define FSMMotorService_H

// // Event Definitions
// #include "ES_Configure.h" /* gets us event definitions */
// #include "ES_Types.h"     /* gets bool type for returns */
// #include <stdbool.h>

// // Global Variable so event checker can see it
// extern volatile bool STOP_Var;

// // typedefs for the states
// // State definitions for use with the query function
// typedef enum
// {
//   InitPState, UpdatePWM
// }TemplateState_t;

// // Public Function Prototypes

// bool InitMotorPWMServiceFSM(uint8_t Priority);
// bool PostMotorPWMServiceFSM(ES_Event_t ThisEvent);
// ES_Event_t RunMotorPWMServiceFSM(ES_Event_t ThisEvent);
// TemplateState_t QueryMotorPWMServiceFSM(void);

// #endif 
