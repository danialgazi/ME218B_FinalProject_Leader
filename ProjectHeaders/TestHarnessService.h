/****************************************************************************

  Header file for test harness service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef ServTestHarness_H
#define ServTestHarness_H

#include "ES_Types.h"

// Public Function Prototypes

bool InitTestHarnessService(uint8_t Priority);
bool PostTestHarnessService(ES_Event_t ThisEvent);
ES_Event_t RunTestHarnessService(ES_Event_t ThisEvent);

#endif /* ServTestHarness_H */

