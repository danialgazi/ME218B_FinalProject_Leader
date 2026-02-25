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

#define G_BEACON_BITMASK       (1u << 0)
#define B_BEACON_BITMASK       (1u << 1)
#define L_BEACON_BITMASK       (1u << 2)
#define R_BEACON_BITMASK       (1u << 3)
#define TAPE_MIDDLE_BITMASK    (1u << 4)
#define TAPE_LEFT_BITMASK      (1u << 5)
#define TAPE_RIGHT_BITMASK     (1u << 6)
/*---------------------------- Module Functions ---------------------------*/


/*---------------------------- Module Variables ---------------------------*/
static uint8_t MyPriority;
#include <stdint.h>
volatile uint16_t ReceivedCode = 0;
volatile uint16_t LastCode = 0;


/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
****************************************************************************/
bool InitPICLeaderService(uint8_t Priority)
{
  ES_Event_t ThisEvent;
  //__builtin_disable_interrupts();
  MyPriority = Priority;
  ANSELBbits.ANSB14 = 0;
  
  //IEC1bits.SPI1RXIE = 0; // disable interrupts in SPI
  //IPC7bits.SPI1IP = 5; // high priority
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
  //IFS1bits.SPI1RXIF = 0; // clear interrupts
  //IEC1bits.SPI1RXIE = 1;  // enable interrupts
  //__builtin_enable_interrupts();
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
    SPI1STATbits.SPIROV = 0;
    while (SPI1STATbits.SPIRBF) (void)SPI1BUF;
    SPIOperate_SPI1_Send8(QUERY);
    while (!SPI1STATbits.SPIRBF) { } // make sure a full byte is being written first
    uint8_t ThisCode = (uint8_t)SPI1BUF;
    ReceivedCode = ThisCode;
    //DB_printf("Received Code: %d \n", ReceivedCode);
    // Reset timer
    ES_Timer_InitTimer(QUERY_TIMER, 20);
  }
    // check received code is diff from last code with event checker
  if (ThisEvent.EventType == ES_NEW_CODE) {
      DB_printf("New Code Received");
        
      uint8_t curCode = LastCode;
      if (curCode & G_BEACON_BITMASK) {
          ES_Event_t NewEvent;
          NewEvent.EventType = ES_BEACON_G_DETECTED;
          PostBeaconService(NewEvent);
       }
      else if (curCode & B_BEACON_BITMASK) {
        DB_printf("Beacon B detected in PIc Leader");
        ES_Event_t NewEvent;
        NewEvent.EventType = ES_BEACON_B_DETECTED;
        PostBeaconService(NewEvent);
        }
        else if (curCode & L_BEACON_BITMASK) {
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_BEACON_L_DETECTED;
            PostBeaconService(NewEvent);
        }
        else if (curCode & R_BEACON_BITMASK) {
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_BEACON_R_DETECTED;
            PostBeaconService(NewEvent);
        }
        else if (curCode & (G_BEACON_BITMASK | B_BEACON_BITMASK | L_BEACON_BITMASK | R_BEACON_BITMASK)) {
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_NO_BEACON;
            PostBeaconService(NewEvent);
        }
        // tapes
        if ((curCode & TAPE_MIDDLE_BITMASK) && (curCode & TAPE_LEFT_BITMASK) && (curCode & TAPE_RIGHT_BITMASK)){
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_TJUNCTION;
            PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_MIDDLE_BITMASK) && (curCode & TAPE_LEFT_BITMASK)) {
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_MIDDLE_LEFT_TAPE;
            PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_MIDDLE_BITMASK) && (curCode & TAPE_RIGHT_BITMASK)) {
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_MIDDLE_RIGHT_TAPE;
            PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_MIDDLE_BITMASK)) {
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_MIDDLE_TAPE_ONLY;
            PostGamePlayHSM(NewEvent);
        }
    }
  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/

//void __ISR(_SPI_1_VECTOR, IPL5SOFT) SetDetection(void) {
//    if (SPI1STATbits.SPIROV == 1) {SPI1STATbits.SPIROV = 0;}  // clear overflow flag
//    if (SPI1STATbits.SPIRBF) {
//      ReceivedCode = (uint8_t)SPI1BUF;
//    }
//    IFS1bits.SPI1RXIF = 0;  // clear flag 
//}
/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

