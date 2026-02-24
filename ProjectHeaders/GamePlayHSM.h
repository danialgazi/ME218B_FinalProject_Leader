/****************************************************************************
 Template header file for Hierarchical Sate Machines AKA StateCharts

 ****************************************************************************/

#ifndef GamePlayHSM_H
#define GamePlayHSM_H

// State definitions for use with the query function
typedef enum { GAME_INIT, GAME_COLLECT, GAME_TAPE, GAME_BEACON } MasterState_t ;

// Public Function Prototypes

ES_Event_t RunGamePlayHSM ( ES_Event_t CurrentEvent );
void StartGamePlayHSM ( ES_Event_t CurrentEvent );
bool PostGamePlayHSM( ES_Event_t ThisEvent );
bool InitGamePlayHSM ( uint8_t Priority );

// Public Functions for GameTape to know bucket count
uint8_t CurrentBucketCount();
void IncreaseBucketCount();

#endif 

