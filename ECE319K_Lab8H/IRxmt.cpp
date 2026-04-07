/* IRxmt.cpp
 * Satvik Chawla, Shane Nguyen
 * Date: 4/7/2026
 * PA8 GPIO output to IR LED, to other microcontroller IR sensor, PA22 UART2 Rx
 */

#include <ti/devices/msp/msp.h>
#include "IRxmt.h"

#define PA8INDEX  18 // UART1_TX  SPI0_CS0  UART0_RTS TIMA0_C0  TIMA1_C0N
#define IR (1<<8)
#define PulsePerBit 16 // 38000/2375 = 16 pulses each bit
// Adjust IRPULSE on scope to get 38kHz (period ~26.3us) on PA8
#define IRPULSE 339

// Assembly delay: each iteration is ~3 bus cycles
// At 80 MHz, IRPULSE=339 gives ~13.16us half-period
extern "C" void Delay(void);
void Delay(uint32_t time){
#ifdef __GNUC__
  __asm(".syntax unified");
#endif
  __asm volatile(
    "Delay_Loop: SUBS  R0, R0, #1; \n"
    "            BNE   Delay_Loop; \n"
  );
}

// Initialize PA8 as GPIO output for IR LED
// PA8 starts low (IR off)
void IRxmt_Init(void){
  IOMUX->SECCFG.PINCM[PA8INDEX] = 0x81; // GPIO function, output enable
  GPIOA->DOE31_0 |= IR;                  // enable PA8 output
  GPIOA->DOUTCLR31_0 = IR;               // PA8 = 0, IR off
}

// Send one bit using 38 kHz IR modulation
// bit=0: 16 pulses of 38 kHz on PA8 (negative logic, UART start/space)
// bit=1: PA8 stays low for same duration (no IR, UART mark)
// Each bit takes 16 * 26.3us = 421.05us => 2375 baud
void IRxmt_SendBit(int bit){
  for(int i = 0; i < PulsePerBit; i++){
    if(bit == 0){
      GPIOA->DOUTSET31_0 = IR; // PA8 high, IR on
    }else{
      GPIOA->DOUTCLR31_0 = IR; // PA8 low, IR off
    }
    Delay(IRPULSE);             // half-period high (or low)
    GPIOA->DOUTCLR31_0 = IR;   // PA8 low
    Delay(IRPULSE);             // half-period low
  }
}

// Send one 10-bit UART frame: start(0), 8 data bits LSB first, stop(1)
// Blind-cycle synchronization, takes ~4.21ms per frame
void IRxmt_OutChar(char data){
  IRxmt_SendBit(0); // start bit
  for(int i = 0; i < 8; i++){
    IRxmt_SendBit(data & 0x01);
    data >>= 1;
  }
  IRxmt_SendBit(1); // stop bit
}
