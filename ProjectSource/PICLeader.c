/****************************************************************************
 Module
PICLeader.c

 Revision
   1.0.1

 Description
Test harness for PIC Leader communication

 Notes

 History
 Mariam Colborn   2/23/26
 -------------- ---     --------
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "PICLeader.h"
#include "dbprintf.h"
#include "PIC32_SPI_HAL.h"
#include <proc/p32mx170f256b.h>
#include <sys/attribs.h>

/*----------------------------- Module Defines ----------------------------*/
#define QUERY_TIMER 3
#define QUERY 0xFF
/*---------------------------- Module Functions ---------------------------*/


/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;
static uint8_t ReceivedCode;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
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
****************************************************************************/
bool PostPICLeaderService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
****************************************************************************/
ES_Event_t RunPICLeaderService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
  if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == QUERY_TIMER) {
    SPIOperate_SPI1_Send8Wait(QUERY);
    // check received code is diff from last code with event checker

    ES_Timer_InitTimer(QUERY_TIMER, 20);
  }
  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/

void __ISR(_SPI_1_VECTOR, IPL6SOFT) SetDetection(void) {
    if (SPI1STATbits.SPIROV == 1) {SPI1STATbits.SPIROV = 0;}  // clear overflow flag
    if (SPI1STATbits.SPIRBF) {
      ReceivedCode = (uint8_t)SPI1BUF;
    }
    IFS1bits.SPI1RXIF = 0;  // clear flag 
}
/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

