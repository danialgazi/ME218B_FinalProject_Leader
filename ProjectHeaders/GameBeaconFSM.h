/****************************************************************************
 Template header file for Hierarchical Sate Machines AKA StateCharts
 02/08/12 adjsutments for use with the Events and Services Framework Gen2
 3/17/09  Fixed prototpyes to use Event_t
 ****************************************************************************/

#ifndef GameBeaconFSM_H
#define GameBeaconFSM_H


// typedefs for the states
// State definitions for use with the query function
typedef enum { GB_MOVE_FWD, GB_ROTATING_CW_90, GB_ROTATING_CCW_90, GB_DISPENSING, GB_MOVE_BACKWARDS} GameBeaconState_t ;


// Public Function Prototypes

ES_Event_t RunGameBeaconFSM( ES_Event_t CurrentEvent );
void StartGameBeaconFSM ( ES_Event_t CurrentEvent );
GameBeaconState_t QueryGameBeaconFSM ( void );

#endif 

