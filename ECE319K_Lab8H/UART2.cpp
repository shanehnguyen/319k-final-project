/* UART2.cpp
 * Satvik Chawla, Shane Nguyen
 * Data:
 * PA22 UART2 Rx from other microcontroller PA8 IR output<br>
 */


#include <ti/devices/msp/msp.h>
#include "UART2.h"
#include "../inc/Clock.h"
#include "../inc/LaunchPad.h"
#include "../inc/FIFO2.h"

uint32_t LostData, RxCounter;
extern Queue FIFO;

// power Domain PD0
// for 80MHz bus clock, UART2 clock is ULPCLK 40MHz
// initialize UART2 for 2375 baud rate
// no transmit, interrupt on receive timeout
void UART2_Init(void){
  LostData = 0;

  // 2) Reset and power on UART2
    UART2->GPRCM.RSTCTL = 0xB1000003;
    UART2->GPRCM.PWREN  = 0x26000001;
    Clock_Delay(24);

    // 3) PA22 as UART2 Rx: INENA (bit18) + PC (bit7) + function 4
    IOMUX->SECCFG.PINCM[PA22INDEX] = 0x00040084;

    // 4) Clock source = ULPCLK (40 MHz), no divide
    UART2->CLKSEL = 0x08;
    UART2->CLKDIV = 0x00;

    // 5) Disable UART2 before configuring
    UART2->CTL0 &= ~0x01;

    // 6) RX only, enable HW FIFO
    //    bit17 RXE=1, bit16 TXE=0, bit4 FEN=1
    UART2->CTL0 = 0x00020010;

    // 7) Baud rate 2375 bps
    //    40,000,000 / (16 * 2375) = 1052.6316
    //    IBRD = 1052, FBRD = round(0.6316 * 64) = 40
    UART2->IBRD = 1052;
    UART2->FBRD = 40;

    // 8) 8 data bits, 1 stop bit, no parity
    UART2->LCRH = 0x00000030;

    // 9) Receiver timeout = 4 bit times (lab requirement: IFLS bits[11:8] = 4)
    UART2->IFLS = (UART2->IFLS & ~0x00000F00) | (4 << 8);

    // 10) Arm RTOUT interrupt only (bit 0), clear any pending flags
    UART2->CPU_INT.IMASK = 0x01;
    //UART2->CPU_INT.ICLR = 0xFFFFFFFF;

    // 11) Enable UART2
    UART2->CTL0 |= 0x01;

    // 12) Arm UART2 in NVIC — but do NOT call __enable_irq() here
    //     main program calls __enable_irq() after all inits are done
    NVIC->ISER[0] = (1 << 18); // UART2 = IRQ18
}

//------------UART2_InChar------------
// Get new serial port receive data from FIFO2
// Input: none
// Output: Return 0 if the FIFO2 is empty
//         Return nonzero data from the FIFO1 if available
char UART2_InChar(void){char out;
  if (!FIFO.Get(&out)) return 0;
  return out;
}

extern "C" void UART2_IRQHandler(void);
void UART2_IRQHandler(void){ uint32_t status; char letter;
  status = UART2->CPU_INT.IIDX; // reading clears bit in RTOUT
  if(status == 0x01){   // 0x01 receive timeout
    GPIOB->DOUTTGL31_0 = BLUE; // toggle PB22 (minimally intrusive debugging)
    GPIOB->DOUTTGL31_0 = BLUE; // toggle PB22 (minimally intrusive debugging)
    // read all data, putting in FIFO
    // finish writing this
    while ((UART2->STAT & 0x04) == 0) {
      letter = (char)(UART2->RXDATA & 0xFF);
      if (!FIFO.Put(letter)) {
        LostData++;
      }
    }
    
    RxCounter++;
    //UART2->CPU_INT.ICLR = 1;
    GPIOB->DOUTTGL31_0 = BLUE; // toggle PB22 (minimally intrusive debugging)
  }
}