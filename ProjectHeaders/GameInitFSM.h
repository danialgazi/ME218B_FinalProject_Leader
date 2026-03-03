/****************************************************************************
 Template header file for Hierarchical Sate Machines AKA StateCharts
 02/08/12 adjsutments for use with the Events and Services Framework Gen2
 3/17/09  Fixed prototpyes to use Event_t
 ****************************************************************************/

#ifndef GameInitFSM_H
#define GameInitFSMe_H


// typedefs for the states
// State definitions for use with the query function
typedef enum { GI_ROTATING_CW, GI_ROTATING_CCW, GI_MOVE_FWD, GI_ROTATING_CW_90 } GameInitState_t ;


// Public Function Prototypes

ES_Event_t RunGameInitFSM( ES_Event_t CurrentEvent );
void StartGameInitFSM ( ES_Event_t CurrentEvent );
GameInitState_t QueryGameInitFSM ( void );

#endif 

