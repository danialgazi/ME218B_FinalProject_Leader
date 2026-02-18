/****************************************************************************
 Module
   PICFollower.c

 Notes
 Receives changes in beacon and tape sensor statuses and sends to PIC Leader

 Author:
 Mariam Colborn 2/16/26
****************************************************************************/
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "PICFollower.h"
#include "dbprintf.h"
#include "PIC32_SPI_HAL.h"
#include <proc/p32mx170f256b.h>
#include <sys/attribs.h>


/*----------------------------- Module Defines ----------------------------*/
// bit masks
#define G_BEACON_BITMASK        (1u << 0)
#define B_BEACON_BITMASK        (1u << 1)
#define TAPE_MIDDLE_BITMASK       (1u << 2)
#define TAPE_LEFT_BITMASK      (1u << 3)
#define TAPE_RIGHT_BITMASK     (1u << 4)

// bit positions
#define G_BEACON_BIT            0
#define B_BEACON_BIT            1
#define TAPE_MIDDLE_BIT         2
#define TAPE_LEFT_BIT           3
#define TAPE_RIGHT_BIT          4


/*---------------------------- Module Functions ---------------------------*/
void __ISR(_SPI_1_VECTOR, IPL5SOFT) SetDetection(void);
void __ISR(_INPUT_CAPTURE_1_VECTOR, IPL7SOFT) BeaconG(void);
void __ISR(_INPUT_CAPTURE_2_VECTOR, IPL7SOFT) BeaconB(void);
void __ISR(_TIMER_2_VECTOR, IPL6SOFT) Tapes(void);
void UpdateTapeVals(void);
/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;
static volatile uint8_t Code;  // code of bits that will be sent to leader. 0 indicates not detected, 1 indicates detected
static uint8_t QueryByte;  // junk value for reading leader query, need somewhere to store it
static volatile uint8_t curPin_G;  // status of beacon green detected
static volatile uint8_t curPin_B;  // status of beacon blue detected
static volatile uint32_t TapeSenseM; 
static volatile uint32_t TapeSenseL;
static volatile uint32_t TapeSenseR;
static volatile uint32_t TapeThreshold = 800;  // val to start with
static volatile uint32_t InitReading = 0;  // starting tape val of 0
static volatile uint32_t ADC_Results[3];  // array of tape sensor results
/*------------------------------ Module Code ------------------------------*/
/****************************************************************************

****************************************************************************/
bool InitPICFollowerService(uint8_t Priority)
{
  ES_Event_t ThisEvent;
  __builtin_disable_interrupts();
  
  // init beacon and tape pins
  TRISAbits.RA2 = 1;  // beacon green
  TRISAbits.RA3 = 1;  // beacon blue
  TRISAbits.RA0 = 1;  // tape left
  TRISAbits.RA1 = 1; // tape middle
  TRISBbits.RB2 = 1; // tape right
  ANSELBbits.RB2 = 1; 
  ANSELAbits.RA0 = 1;
  ANSELAbits.RA1 = 1;
  ADC_ConfigAutoScan(BIT0HI | BIT1HI | BIT4HI);

  // init input capture 1 for beacon G
  IC1CONbits.ON = 0;       // disable before config
  IEC0CLR = _IEC0_IC1IE_MASK;     // Disable
  IPC1bits.IC1IP = 7;
  IPC2bits.IC2IS = 0;  // subpriority 0
  IC1Rbits.IC1R = 0;
  IC1CONbits.ICI = 0;      // interrupt on every capture
  IC1CONbits.C32 = 0;      // 16-bit capture mode
  IC1CONbits.ICM = 1;  // capture every edge
  IFS0CLR = _IFS0_IC1IF_MASK;     // Clear flag 
  IEC0SET = _IEC0_IC1IE_MASK;     // Enable
  IC1CONbits.ON = 1; 

  // init input capture 2 for beacon B
  IC2CONbits.ON = 0;       // disable before config
  IEC0CLR = _IEC0_IC2IE_MASK;     // Disable
  IPC2bits.IC2IP = 7;
  IPC2bits.IC2IS = 1;  // subpriority 1
  IC2Rbits.IC2R = 0;
  IC2CONbits.ON = 0;       // disable before config
  IC2CONbits.ICI = 0;      // interrupt on every capture
  IC2CONbits.C32 = 0;      // 16-bit capture mode
  IC2CONbits.ICM = 1;  // capture every edge
  IFS0CLR = _IFS0_IC2IF_MASK;     // Clear flag
  IEC0SET = _IEC0_IC2IE_MASK;     // Enable
  IC2CONbits.ON = 1; 


  // init timer 2 for tapes
  T2CONbits.ON = 0;
  IEC0CLR = _IEC0_T2IE_MASK;   // Disable
  IPC2bits.T2IP = 6;
  T2CONbits.TCKPS = 0b011; // 1:8 prescaler
  PR2 = 4999; // 500 Hz -> Fires every 2 ms
  TMR2 = 0;
  IFS0CLR = _IFS0_T2IF_MASK;
  IEC0SET = _IEC0_T2IE_MASK;
  T2CONbits.ON = 1;


  // init spi 
  SPISetup_DisableSPI(SPI_SPI1);
  IEC1bits.SPI1RXIE = 0; // disable interrupts in SPI
  IPC6bits.SPI1IP = 6; // high priority
  SPISetup_BasicConfig(SPI_SPI1);
  SPISetup_SetFollower(SPI_SPI1, SPI_SMP_MID);
  SPISetup_SetBitTime(SPI_SPI1, 10000); // max sample time
  SPISetup_MapSDOutput(SPI_SPI1, SPI_RPB5);  // RB5 SDO
  SPISetup_MapSDInput(SPI_SPI1, SPI_RPB8); // RB8 SDI
  SPISetup_MapSSInput(SPI_SPI1, SPI_RPB3);  // rb3 SS
  SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_HI);  // ckp = 1
  SPISetup_SetActiveEdge(SPI_SPI1, SPI_SECOND_EDGE); // cke = 0
  SPISetEnhancedBuffer(SPI_SPI1, false);
  SPISetup_SetXferWidth(SPI_SPI1, SPI_8BIT);  // 8 bit transfer
  SPISetup_EnableSPI(SPI_SPI1);
  SPI1STATbits.SPIROV = 0;
  IFS1bits.SPI1RXIF = 0; // clear interrupts
  IEC1bits.SPI1RXIE = 1;  // enable interrupts
  
  Code = 0;
  SPI1BUF = Code;
  TapeSenseL = InitReading;
  TapeSenseM = InitReading;
  TapeSenseR = InitReading;
  __builtin_enable_interrupts();
  MyPriority = Priority;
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


bool PostPICFollowerService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

ES_Event_t RunPICFollowerService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
  for (uint32_t i = 0; i < 1000000; i++) {} // delay
  DB_printf("Sending Code: %d", Code);
  ES_Event_t NewEvent;
  NewEvent.EventType = ES_NO_EVENT;
  PostPICFollowerService(NewEvent);
  return ReturnEvent;
}
/***************************************************************************
 private functions
 ***************************************************************************/
void __ISR(_SPI_1_VECTOR, IPL5SOFT) SetDetection(void) {
    if (SPI1STATbits.SPIROV == 1) {SPI1STATbits.SPIROV = 0;}  // clear overflow flag
    QueryByte = (uint8_t)SPI1BUF;  // read buf to clear it
    SPI1BUF = Code;
    IFS1bits.SPI1RXIF = 0;  // clear flag 
}

void __ISR(_INPUT_CAPTURE_1_VECTOR, IPL7SOFT) BeaconG(void) {
  while (IC1CONbits.ICBNE) { volatile uint16_t time = IC1BUF; }  // drain the time val of input capture, dont need it
  curPin_G = PORTAbits.RA2;
  if (curPin_G != ((Code & G_BEACON_BITMASK) >> G_BEACON_BIT)){ // change in state
    ES_Event_t NewEvent;
    if (curPin_G == 1) { // detected
      Code |= G_BEACON_BITMASK; 
    }
    else {
      Code &= ~G_BEACON_BITMASK;
    }
  }
  IFS0CLR = _IFS0_IC1IF_MASK;
}

void __ISR(_INPUT_CAPTURE_2_VECTOR, IPL7SOFT) BeaconB(void) {
  while (IC2CONbits.ICBNE) { volatile uint16_t time = IC2BUF; }  // drain the time val of input capture, dont need it
  curPin_B = PORTAbits.RA3;
  if (curPin_B != ((Code & B_BEACON_BITMASK) >> B_BEACON_BIT)){ // change in state
    ES_Event_t NewEvent;
    if (curPin_B == 1) { // detected
      Code |= B_BEACON_BITMASK; 
    }
    else {
      Code &= ~B_BEACON_BITMASK; 
    }
  }
  IFS0CLR = _IFS0_IC2IF_MASK;
}

void __ISR(_TIMER_2_VECTOR, IPL6SOFT) Tapes(void) {
  IFS0CLR = _IFSO_T2IF_MASK;
  UpdateTapeVals();
  if (TapeSenseM > TapeThreshold) { // middle tape detected
    Code |= TAPE_MIDDLE_BITMASK;
  }
  if (TapeSenseM <= TapeThreshold) {
    Code &= ~TAPE_MIDDLE_BITMASK;
  }
    if (TapeSenseL > TapeThreshold) { // left tape detected
    Code |= TAPE_LEFT_BITMASK;
  }
  if (TapeSenseL <= TapeThreshold) {
    Code &= ~TAPE_LEFT_BITMASK;
  }
    if (TapeSenseR > TapeThreshold) { // right tape detected
    Code |= TAPE_RIGHT_BITMASK;
  }
  if (TapeSenseR <= TapeThreshold) {
    Code &= ~TAPE_RIGHT_BITMASK;
  }
}

void UpdateTapeVals(void){
  ADC_MultiRead(ADC_Results);
  TapeSenseL = ADC_Results[0];
  TapeSenseM = ADC_Results[1];
  TapeSenseR = ADC_Results[2];
}
/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

