/****************************************************************************
 Template header file for Hierarchical Sate Machines AKA StateCharts
 02/08/12 adjsutments for use with the Events and Services Framework Gen2
 3/17/09  Fixed prototpyes to use Event_t
 ****************************************************************************/

#ifndef GameCollectFSM_H
#define GameCollectFSM_H


// typedefs for the states
// State definitions for use with the query function
typedef enum { GC_MOVE_FWD, GC_MOVE_CLOCKWISE_TINY, GC_MOVE_BACKWARDS, GC_COLLECTING_COAL } GameCollectState_t ;


// Public Function Prototypes

ES_Event_t RunGameCollectFSM( ES_Event_t CurrentEvent );
void StartGameCollectFSM ( ES_Event_t CurrentEvent );
GameCollectState_t QueryGameCollectFSM ( void );

#endif 

