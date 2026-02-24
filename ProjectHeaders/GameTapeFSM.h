/****************************************************************************
 Template header file for Hierarchical Sate Machines AKA StateCharts
 02/08/12 adjsutments for use with the Events and Services Framework Gen2
 3/17/09  Fixed prototpyes to use Event_t
 ****************************************************************************/

#ifndef GameTapeFSM_H
#define GameTapeFSM_H


// typedefs for the states
// State definitions for use with the query function
typedef enum { GT_MOVE_FWD, GT_ROTATING_CW_90, GT_ROTATING_CCW_90, GT_DISPENSING, GT_MOVE_BACKWARDS} GameTapeState_t ;


// Public Function Prototypes

ES_Event_t RunGameTapeFSM( ES_Event_t CurrentEvent );
void StartGameTapeFSM ( ES_Event_t CurrentEvent );
GameTapeState_t QueryGameTapeFSM ( void );

#endif 

