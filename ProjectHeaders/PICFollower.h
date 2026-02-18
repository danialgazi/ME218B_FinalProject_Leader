// /****************************************************************************

//   Header file for template service
//   based on the Gen 2 Events and Services Framework

//  ****************************************************************************/

#ifndef PICFollower_H
#define PICFollower_H

// #include "ES_Types.h"

// Public Function Prototypes
typedef enum
{
  INIT, BEACON_FOUND, FINDING_BEACON, 
}PICFollowerState_t;

bool InitPICFollowerService(uint8_t Priority);
bool PostPICFollowerService(ES_Event_t ThisEvent);
ES_Event_t RunPICFollowerService(ES_Event_t ThisEvent);

// #endif /* CommandGen_H */

