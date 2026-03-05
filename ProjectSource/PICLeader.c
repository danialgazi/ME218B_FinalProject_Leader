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
#define QUERY 0xFFFF        // make a 16 bit word

#define G_BEACON_BITMASK       (1u << 0)
#define B_BEACON_BITMASK       (1u << 1)
#define L_BEACON_BITMASK       (1u << 2)
#define R_BEACON_BITMASK       (1u << 3)
#define TAPE_MIDDLE_BITMASK    (1u << 4)
#define TAPE_LEFT_BITMASK      (1u << 5)
#define TAPE_RIGHT_BITMASK     (1u << 6)
#define TAPE_BACKLEFT_BITMASK  (1u << 7)
#define TAPE_BACKRIGHT_BITMASK (1u << 8)

/*---------------------------- Module Functions ---------------------------*/

static ES_EventType_t FrontTapeEventFromCode(uint16_t code) {
    bool M = (code & TAPE_MIDDLE_BITMASK) != 0;
    bool L = (code & TAPE_LEFT_BITMASK) != 0;
    bool R = (code & TAPE_RIGHT_BITMASK) != 0;

    // If all three are hit (blob / wide tape / intersection), DON'T jerk:
    // treat as centered so PD doesn't "fight" it.
    if (M && L && R) return ES_MIDDLE_TAPE_ONLY;

    if (M && L) return ES_MIDDLE_LEFT_TAPE;
    if (M && R) return ES_MIDDLE_RIGHT_TAPE;
    if (M) return ES_MIDDLE_TAPE_ONLY;
    if (R) return ES_RIGHT_TAPE_ONLY;
    if (L) return ES_LEFT_TAPE_ONLY;

    return ES_NO_EVENT;
}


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
  ANSELBbits.ANSB15 = 0;
  
  SPISetup_DisableSPI(SPI_SPI2);
  SPISetup_BasicConfig(SPI_SPI2);
  SPISetup_SetLeader(SPI_SPI2, SPI_SMP_MID);
  SPISetup_SetBitTime(SPI_SPI2, 10000); // max sample time
  SPISetup_MapSDInput(SPI_SPI2, SPI_RPA4);  // RA4 SDI
  SPISetup_MapSDOutput(SPI_SPI2, SPI_RPB13); // RB13 SDO
  SPISetup_MapSSOutput(SPI_SPI2, SPI_RPA3);  // ra3 SS
  SPISetup_SetClockIdleState(SPI_SPI2, SPI_CLK_HI);  // ckp = 1
  SPISetup_SetActiveEdge(SPI_SPI2, SPI_SECOND_EDGE); // cke = 0
  SPISetEnhancedBuffer(SPI_SPI2, false);
  SPISetup_SetXferWidth(SPI_SPI2, SPI_16BIT);  // 8 bit transfer
  SPISetup_EnableSPI(SPI_SPI2);
  SPI2STATbits.SPIROV = 0;
  MyPriority = Priority;
  // init timer at chosen rate
  ES_Timer_InitTimer(QUERY_TIMER, 20);  // 20 ms for now
  ThisEvent.EventType = ES_INIT;
  
  DB_printf("PIC leader \r\n");
    // Init the motors
  motorInit();

    // Init the servos
  servoInit();
    
  // Intalize encoder
  //EncoderInit();
          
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
    SPI2STATbits.SPIROV = 0;
    while (SPI2STATbits.SPIRBF) (void)SPI2BUF;
    SPIOperate_SPI2_Send16(QUERY);
    while (!SPI2STATbits.SPIRBF) { } // make sure a full byte is being written first
    uint16_t ThisCode = (uint16_t)SPI2BUF;
    ReceivedCode = ThisCode;
    
    // Post tape Events to tape service ONLY
    ES_Event_t TapeEvt;
    TapeEvt.EventType = FrontTapeEventFromCode(ThisCode);
    if (TapeEvt.EventType != ES_NO_EVENT) {
        ////DB_printf("PICLeader: Posting TapeEvt type = %d\n\r",TapeEvt.EventType);
        PostTapeService(TapeEvt);
        //PostGamePlayHSM(TapeEvt);
    }
    
    
//    // test for NUM of encoder ticks per one revolution
//    uint32_t Current_Left = Encoder_LeftTicks();
//    uint32_t Current_Right = Encoder_RightTicks();
//    //DB_printf("PICLeader: LeftCount = %d  RightCount = %d\n\r", Current_Left, Current_Right);
////    
    ES_Timer_InitTimer(QUERY_TIMER, 20);
  }
  
    // check received code is diff from last code with event checker
  if (ThisEvent.EventType == ES_NEW_CODE) {
      uint16_t curCode = LastCode;
      //DB_printf("New Code Received = %u\r\n", (unsigned) curCode);
      if (curCode & G_BEACON_BITMASK) {
          //DB_printf("PICLeader: ES_BEACON_G_DETECTED\r\n" );
          ES_Event_t NewEvent;
          NewEvent.EventType = ES_BEACON_G_DETECTED;
          PostBeaconService(NewEvent);
       }
        else if (curCode & B_BEACON_BITMASK) {
            //DB_printf("PICLeader: ES_BEACON_B_DETECTED\r\n");
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_BEACON_B_DETECTED;
            PostBeaconService(NewEvent);
        }
        else if (curCode & L_BEACON_BITMASK) {
            //DB_printf("PICLeader: ES_BEACON_L_DETECTED\r\n");
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_BEACON_L_DETECTED;
            PostBeaconService(NewEvent);
        }
        else if (curCode & R_BEACON_BITMASK) {
            //DB_printf("PICLeader: ES_BEACON_R_DETECTED\r\n");
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_BEACON_R_DETECTED;
            PostBeaconService(NewEvent);
        }
        else if (curCode & (G_BEACON_BITMASK | B_BEACON_BITMASK | L_BEACON_BITMASK | R_BEACON_BITMASK)) {
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_NO_BEACON;
            PostBeaconService(NewEvent);
        }
        // front tapes
        if ((curCode & TAPE_MIDDLE_BITMASK) && (curCode & TAPE_LEFT_BITMASK) && (curCode & TAPE_RIGHT_BITMASK)){
            //DB_printf("PICLeader: No event, three front sensors detected something\r\n");
            //ES_Event_t NewEvent;
            //NewEvent.EventType = ES_TJUNCTION;
            //PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_MIDDLE_BITMASK) && (curCode & TAPE_LEFT_BITMASK)) {
            //DB_printf("PICLeader: ES_MIDDLE_LEFT_TAPE\r\n");
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_MIDDLE_LEFT_TAPE;
            PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_MIDDLE_BITMASK) && (curCode & TAPE_RIGHT_BITMASK)) {
            //DB_printf("PICLeader: ES_MIDDLE_RIGHT_TAPE\r\n");
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_MIDDLE_RIGHT_TAPE;
            PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_MIDDLE_BITMASK)) {
            //DB_printf("PICLeader: ES_MIDDLE_TAPE_ONLY\r\n");
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_MIDDLE_TAPE_ONLY;
            PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_RIGHT_BITMASK)) {
            //DB_printf("PICLeader: ES_RIGHT_ONLY\r\n");
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_RIGHT_TAPE_ONLY;
            PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_LEFT_BITMASK)) {
            //DB_printf("PICLeader: ES_LEFT_ONLY\r\n");
            ES_Event_t NewEvent;
            NewEvent.EventType = ES_LEFT_TAPE_ONLY;
            PostGamePlayHSM(NewEvent);
        }
        // back tapes
        if ((curCode & TAPE_BACKLEFT_BITMASK) && (curCode & TAPE_BACKRIGHT_BITMASK)){ // both back detected
          //DB_printf("PICLeader: ES_TJUNCTION\r\n");
          ES_Event_t NewEvent;
          NewEvent.EventType = ES_TJUNCTION;
          PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_BACKLEFT_BITMASK)){ // back left 
          //DB_printf("PICLeader: ES_BACK_LEFT_DETECTED\r\n");
          ES_Event_t NewEvent;
          NewEvent.EventType = ES_BACK_LEFT_DETECTED;
          PostGamePlayHSM(NewEvent);
        }
        else if ((curCode & TAPE_BACKRIGHT_BITMASK)){ // back right
          //DB_printf("PICLeader: ES_BACK_RIGHT_DETECTED\r\n");
          ES_Event_t NewEvent;
          NewEvent.EventType = ES_BACK_RIGHT_DETECTED;
          PostGamePlayHSM(NewEvent);
        }
    }
  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

