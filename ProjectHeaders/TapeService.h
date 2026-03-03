/****************************************************************************

  Header file for template service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef TapeService_H
#define TapeService_H

// Public Function Prototypes
// Event Definitions
#include "ES_Configure.h" /* gets us event definitions */
#include "ES_Types.h"     /* gets bool type for returns */

// typedefs for the states
// State definitions for use with the query function
typedef enum
{
  InitTapeState, WaitForEvents, WaitForMiddleTape
}TapeState_t;

bool InitTapeService(uint8_t Priority);
bool PostTapeService(ES_Event_t ThisEvent);
ES_Event_t RunTapeService(ES_Event_t ThisEvent);

void TapeEnable(uint8_t dir);
void TapeDisable();
#endif /* BeaconService */

