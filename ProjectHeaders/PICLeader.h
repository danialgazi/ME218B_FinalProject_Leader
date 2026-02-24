/****************************************************************************

  Header file for template service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef PICLeader_H
#define PICLeader_H

#include "ES_Types.h"

// Public Function Prototypes

bool InitPICLeaderService(uint8_t Priority);
bool PostPICLeaderService(ES_Event_t ThisEvent);
ES_Event_t RunPICLeaderService(ES_Event_t ThisEvent);



#endif /* ServTemplate_H */

