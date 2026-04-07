/* UART2.cpp
 * Satvik Chawla, Shane Nguyen
 * Date: 4/7/2026
 * PA22 UART2 Rx from other microcontroller PA8 IR output
 */

#include <ti/devices/msp/msp.h>
#include "UART2.h"
#include "../inc/Clock.h"
#include "../inc/LaunchPad.h"
#include "../inc/FIFO2.h"

uint32_t LostData;   // incremented when FIFO is full on Put
uint32_t RxCounter;  // number of RTOUT interrupts received
extern Queue FIFO;   // declared in Lab8HMain.cpp

// Initialize UART2 receiver on PA22
// Baud rate = 2375 bps, 8N1, RX only
// Arm RTOUT (receiver timeout) interrupt, RXTOSEL = 4 bit times
// Does NOT call __enable_irq(); main does that
void UART2_Init(void){
  LostData = 0;
  RxCounter = 0;

  // Reset and enable power to UART2
  UART2->GPRCM.RSTCTL = 0xB1000003;
  UART2->GPRCM.PWREN  = 0x26000001;
  Clock_Delay(24);

  // Configure PA22 as UART2 RX (function 4, input enable, pull-up)
  IOMUX->SECCFG.PINCM[PA22INDEX] = 0x00040084;

  // Clock source = ULPCLK (40 MHz), no divider
  UART2->CLKSEL = 0x08;
  UART2->CLKDIV = 0x00;

  // Disable UART2 before configuring
  UART2->CTL0 &= ~0x01;

  // RX only, HW FIFO enabled: RXE=1 (bit17), TXE=0 (bit16), FEN=1 (bit4)
  UART2->CTL0 = 0x00020010;

  // Baud rate = 2375 bps
  // BRD = 40,000,000 / (16 * 2375) = 1052.6316
  // IBRD = 1052, FBRD = round(0.6316 * 64) = 40
  UART2->IBRD = 1052;
  UART2->FBRD = 40;

  // 8 data bits, 1 stop bit, no parity (WLEN=0x3 in bits 6:5)
  UART2->LCRH = 0x00000030;

  // Receiver timeout = 4 bit times (RXTOSEL bits 11:8)
  UART2->IFLS = (UART2->IFLS & ~0x00000F00) | (4 << 8);

  // Arm RTOUT interrupt only (bit 0 of IMASK)
  UART2->CPU_INT.IMASK = 0x01;

  // Enable UART2
  UART2->CTL0 |= 0x01;

  // Enable UART2 interrupt in NVIC (IRQ 18)
  NVIC->ISER[0] = (1 << 18);
}

// Blocking read: spin until data is available in the software FIFO
// Returns one character from the FIFO
char UART2_InChar(void){
  char out;
  while(!FIFO.Get(&out)){};
  return out;
}

// UART2 ISR: triggered on receiver timeout (RTOUT)
// Reads all bytes from HW FIFO and puts them into SW FIFO
extern "C" void UART2_IRQHandler(void);
void UART2_IRQHandler(void){
  uint32_t status;
  char letter;
  status = UART2->CPU_INT.IIDX; // acknowledge: reading IIDX clears RTOUT
  if(status == 0x01){            // 0x01 = RTOUT
    GPIOB->DOUTTGL31_0 = BLUE;  // first toggle PB22
    GPIOB->DOUTTGL31_0 = BLUE;  // second toggle PB22
    // Read all available bytes from HW RX FIFO
    while((UART2->STAT & 0x04) == 0){ // while RXFE == 0 (not empty)
      letter = (char)(UART2->RXDATA & 0xFF);
      if(!FIFO.Put(letter)){
        LostData++;
      }
    }
    RxCounter++;
    GPIOB->DOUTTGL31_0 = BLUE;  // third toggle PB22
  }
}
