// /****************************************************************************
//  Module
//    CommandGeneratorService.c

//  Revision
//    1.0.1

//  Description
//    This is a template file for implementing a simple service under the
//    Gen2 Events and Services Framework.

//  Notes

//  History
//  When           Who     What/Why
//  -------------- ---     --------
//  01/16/12 09:58 jec      began conversion from TemplateFSM.c
// ****************************************************************************/
// /*----------------------------- Include Files -----------------------------*/
// /* include header files for this state machine as well as any machines at the
//    next lower level in the hierarchy that are sub-machines to this machine
// */
// #include "ES_Configure.h"
// #include "ES_Framework.h"
// #include "CommandGenerator.h"
// #include "dbprintf.h"
// #include "PIC32_SPI_HAL.h"
// #include <proc/p32mx170f256b.h>
// #include <sys/attribs.h>
// #include "MotorService.h"

// /*----------------------------- Module Defines ----------------------------*/
// #define COMMAND_TIMER 3
// #define NOT_READY 0xFF
// #define QUERY 0xAA
// /*---------------------------- Module Functions ---------------------------*/
// /* prototypes for private functions for this service.They should be functions
//    relevant to the behavior of this service
// */
// //void __ISR(_SPI_1_VECTOR, IPL7SOFT) BufferFull(void);
// bool CheckNewByte(void);
// /*---------------------------- Module Variables ---------------------------*/
// // with the introduction of Gen2, we need a module level Priority variable
// static uint8_t MyPriority;
// static volatile uint8_t BufResult;
// static volatile uint8_t CurBuf;
// static uint8_t LastCommand;
// static CommandState_t CurrentState;
// static volatile uint8_t NewByteReceived;
// /*------------------------------ Module Code ------------------------------*/
// /****************************************************************************

// ****************************************************************************/
// bool InitCommandGeneratorService(uint8_t Priority)
// {
//   ES_Event_t ThisEvent;
  
//   // init spi 
//   SPISetup_DisableSPI(SPI_SPI1);
//   IEC1bits.SPI1RXIE = 0; // disable interrupts in SPI
//   IPC7bits.SPI1IP = 7; // high priority
//   SPISetup_BasicConfig(SPI_SPI1);
//   SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);
//   SPISetup_SetBitTime(SPI_SPI1, 10000); // max sample time
//   SPISetup_MapSDInput(SPI_SPI1, SPI_RPB5);  // RB5 SDI
//   SPISetup_MapSDOutput(SPI_SPI1, SPI_RPB11); // RB11 SDO
//   SPISetup_MapSSOutput(SPI_SPI1, SPI_RPA0);  // ra0 SS
//   SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_HI);  // ckp = 1
//   SPISetup_SetActiveEdge(SPI_SPI1, SPI_SECOND_EDGE); // cke = 0
//   SPISetEnhancedBuffer(SPI_SPI1, false);
//   SPISetup_SetXferWidth(SPI_SPI1, SPI_8BIT);  // 8 bit transfer
//   SPISetup_EnableSPI(SPI_SPI1);
//   SPI1STATbits.SPIROV = 0;
//   IFS1bits.SPI1RXIF = 0; // clear interrupts
//   IEC1bits.SPI1RXIE = 1;  // enable interrupts
  
//   MyPriority = Priority;
//   CurrentState = INIT;  // command generator is starting up
//   CurBuf = NOT_READY;
//   BufResult = NOT_READY;
//   NewByteReceived = 0;
//   // init timer at chosen rate
//   ES_Timer_InitTimer(COMMAND_TIMER, 20);  // 20 ms for now
//   ThisEvent.EventType = ES_INIT;
//   if (ES_PostToService(MyPriority, ThisEvent) == true)
//   {
//     return true;
//   }
//   else
//   {
//     return false;
//   }
// }

// /****************************************************************************
// ****************************************************************************/
// bool PostCommandGeneratorService(ES_Event_t ThisEvent)
// {
//   return ES_PostToService(MyPriority, ThisEvent);
// }

// /****************************************************************************
// ****************************************************************************/
// ES_Event_t RunCommandGeneratorService(ES_Event_t ThisEvent)
// {
//   ES_Event_t ReturnEvent;
//   ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
//   switch (CurrentState) {
//     case INIT:
//         switch (ThisEvent.EventType) {
//             case ES_TIMEOUT:
//               if (ThisEvent.EventParam == COMMAND_TIMER) {  // time to query
//                 SPIOperate_SPI1_Send8Wait(QUERY);
//                 if (CheckNewByte()) {
//                   if (BufResult != NOT_READY) { // the command generator has been initialized and is sending its first command
//                     ES_Event_t NewEvent;
//                     NewEvent.EventType = ES_NEW_COMMAND;
//                     NewEvent.EventParam = BufResult;
//                     PostCommandGeneratorService(NewEvent);
//                     LastCommand = BufResult;
//                     CurrentState = SENDING_COMMAND;
//                 }
//               }
//               }
//               ES_Timer_InitTimer(COMMAND_TIMER, 20);
//             break;
//             case ES_INIT:
//             break;
//         }
//     break;
//     case QUERY_READY:
//         switch (ThisEvent.EventType) {
//             case ES_TIMEOUT:
//                 if (ThisEvent.EventParam == COMMAND_TIMER) {  // time to query
//                   SPIOperate_SPI1_Send8Wait(QUERY);
//                   if (CheckNewByte()){
//                     if (BufResult != NOT_READY && BufResult != LastCommand) {
//                         ES_Event_t NewEvent;
//                         NewEvent.EventType = ES_NEW_COMMAND;
//                         NewEvent.EventParam = BufResult;
//                         CurrentState = SENDING_COMMAND;
//                         PostCommandGeneratorService(NewEvent);
//                     }
//                   }
//                 }
//                  ES_Timer_InitTimer(COMMAND_TIMER, 20);
//             break;     
//         }
//     break;
//     case SENDING_COMMAND:
//         switch (ThisEvent.EventType) {
//             case ES_NEW_COMMAND: 
//             {
//               ES_Event_t SendingEvent;
//               SendingEvent.EventType = ES_NEW_MOTOR_COMMAND;
//               SendingEvent.EventParam = ThisEvent.EventParam;
//               PostMotorPWMServiceFSM(SendingEvent);  // motor service should have ES_NEW_COMMAND as an event to receive
//               LastCommand = ThisEvent.EventParam;
//             }
//             break; 
//             case ES_TIMEOUT:
//               if (ThisEvent.EventParam == COMMAND_TIMER) {  // time to query
//                   SPIOperate_SPI1_Send8Wait(QUERY);
//                   if (CheckNewByte()) {
//                     if (BufResult != NOT_READY) {
//                         ES_Event_t NewEvent;
//                         NewEvent.EventType = ES_NEW_COMMAND;
//                         NewEvent.EventParam = BufResult;
//                         PostCommandGeneratorService(NewEvent);
//                     }
//                     else {  // command is over
//                         CurrentState = QUERY_READY;
//                     }
//                   }
//               }
//              ES_Timer_InitTimer(COMMAND_TIMER, 20);
//             break;
//         }
//     break;
//   }
//   return ReturnEvent;
// }

// /***************************************************************************
//  private functions
//  ***************************************************************************/
// void __ISR(_SPI_1_VECTOR, IPL7SOFT) BufferFull(void) {
//     if (SPI1STATbits.SPIROV == 1) {SPI1STATbits.SPIROV = 0;}  // clear overflow flag
//     while (SPI1STATbits.SPIRBF) {  // buffer is not empty
//         CurBuf = (uint8_t)SPI1BUF;  // get the first byte
//         NewByteReceived = 1;
//     }
//     IFS1bits.SPI1RXIF = 0;  // clear flag 
// }

// bool CheckNewByte(void) {
//     if (NewByteReceived == 1) {
//         BufResult = CurBuf;
//         NewByteReceived = 0;
//         return true;
//     }
//     return false;
// }

// /*------------------------------- Footnotes -------------------------------*/
// /*------------------------------ End of file ------------------------------*/

