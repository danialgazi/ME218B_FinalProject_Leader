/****************************************************************************
 Template header file for Hierarchical Sate Machines AKA StateCharts
 02/08/12 adjsutments for use with the Events and Services Framework Gen2
 3/17/09  Fixed prototpyes to use Event_t
 ****************************************************************************/

#ifndef GameCollectFSM_H
#define GameCollectFSM_H


// typedefs for the states
// State definitions for use with the query function
typedef enum { ROTATING_CCW, ROTATING_CW, MOVE_FWD, ROTATING_CW_90 } TemplateState_t ;


// Public Function Prototypes

ES_Event_t RunGameCollectFSM( ES_Event_t CurrentEvent );
void StartGameCollectFSM ( ES_Event_t CurrentEvent );
TemplateState_t QueryGameCollectFSM ( void );

#endif 

