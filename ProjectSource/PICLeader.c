/****************************************************************************
 Module
   TemplateService.c

 Revision
   1.0.1

 Description
Test harness for PIC Leader communication

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "PICLeader.h"
//#include "PICFollower.h"
#include "dbprintf.h"
#include "PIC32_SPI_HAL.h"
#include <proc/p32mx170f256b.h>
#include <sys/attribs.h>

/*----------------------------- Module Defines ----------------------------*/
#define QUERY_TIMER 3
#define QUERY 0xFF
/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/

/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;
static uint8_t ReceivedCode;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitTemplateService

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
 Notes

 Author
     J. Edward Carryer, 01/16/12, 10:00
****************************************************************************/
bool InitPICLeaderService(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  SPISetup_DisableSPI(SPI_SPI1);
  SPISetup_BasicConfig(SPI_SPI1);
  SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);
  SPISetup_SetBitTime(SPI_SPI1, 10000); // max sample time
  SPISetup_MapSDInput(SPI_SPI1, SPI_RPB5);  // RB5 SDI
  SPISetup_MapSDOutput(SPI_SPI1, SPI_RPB13); // RB13 SDO
  SPISetup_MapSSOutput(SPI_SPI1, SPI_RPB4);  // rb4 SS
  SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_HI);  // ckp = 1
  SPISetup_SetActiveEdge(SPI_SPI1, SPI_SECOND_EDGE); // cke = 0
  SPISetEnhancedBuffer(SPI_SPI1, false);
  SPISetup_SetXferWidth(SPI_SPI1, SPI_8BIT);  // 8 bit transfer
  SPISetup_EnableSPI(SPI_SPI1);
  SPI1STATbits.SPIROV = 0;
  
  MyPriority = Priority;
  // init timer at chosen rate
  ES_Timer_InitTimer(QUERY_TIMER, 20);  // 20 ms for now
  ThisEvent.EventType = ES_INIT;
  if (ES_PostToService(MyPriority, ThisEvent) == true)
  {
    return true;
  }
  else
  {
    return false;
  }
}

/****************************************************************************
 Function
     PostTemplateService

 Parameters
     EF_Event_t ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:25
****************************************************************************/
bool PostPICLeaderService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunTemplateService

 Parameters
   ES_Event_t : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes

 Author
   J. Edward Carryer, 01/15/12, 15:23
****************************************************************************/
ES_Event_t RunPICLeaderService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
  if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == QUERY_TIMER) {
    SPIOperate_SPI1_Send8Wait(QUERY);
    if (SPI1STATbits.SPIRBF) {
      ReceivedCode = (uint8_t)SPI1BUF;
      DB_printf("Received Code: %d \n", ReceivedCode);
    }
    ES_Timer_InitTimer(QUERY_TIMER, 20);
  }
  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

