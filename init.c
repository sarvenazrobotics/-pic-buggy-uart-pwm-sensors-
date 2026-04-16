#include "init.h"
#include "uart.h"
#include "pwm.h"
#include "adc.h"
#include "i2c.h"
#include "magnetometer.h"
#include "timers.h"

#pragma config FNOSC = FRC
#pragma config IESO = OFF
#pragma config POSCMD = NONE
#pragma config OSCIOFNC = ON
#pragma config FCKSM = CSECMD
#pragma config FWDTEN = OFF
#pragma config IOL1WAY = OFF
#pragma config GWRP = OFF
#pragma config JTAGEN = OFF
#pragma config ALTI2C1 = OFF
#pragma config ALTI2C2 = OFF

void system_init(void) {
    oscillator_init();
    pin_init();
    uart_init();
    pwm_init();
    adc_init();
    i2c1_init(400000);
    mag_init();
    timers_init();  
    
    INTCON1bits.NSTDIS = 1;
    __builtin_enable_interrupts();
}

void oscillator_init(void) {
    // Configure PLL for 70 MIPS (140 MHz Fosc) from 8 MHz FRC
    // Fosc = Fin * (PLLFBD + 2) / (PLLPRE + 2) / 2^PLLPOST
    // 140 = 8 * 35 / 2 / 1  ->  PLLFBD = 33
    
    PLLFBD = 33;                    // M = 35
    CLKDIVbits.PLLPOST = 0;         // Postscaler: 1:1
    CLKDIVbits.PLLPRE = 0;          // Prescaler: 1:1
    
    // Initiate Clock Switch to FRC with PLL
    __builtin_write_OSCCONH(0x01);  // Select FRC+PLL
    __builtin_write_OSCCONL(0x01);  // Enable clock switch
    
    // Wait for PLL lock & clock switch completion
    while(OSCCONbits.LOCK != 1);
    while(OSCCONbits.COSC != 0x01);
}

void pin_init(void) {
    // Disable analog on digital ports
    ANSELB = 0x0000;
    ANSELD = 0x0000;
    ANSELE = 0x0000;
    ANSELG = 0x0000;
    // AN11 will be configured in the ADC module. If needed now:
    // ANSELA &= ~(1 << 11);
    
    // === UART1 Pin Configuration ===
    TRISDbits.TRISD0 = 0;    // RD0/RP64 = TX (output)
    TRISDbits.TRISD11 = 1;   // RD11/RP75 = RX (input)
    
    RPOR0bits.RP64R = 3;     // RP64 (RD0) -> U1TX
    RPINR18bits.U1RXR = 75;  // RP75 (RD11) <- U1RX
    
    // === PWM Pin Configuration (Output Compare) ===
    TRISDbits.TRISD1 = 0;    // RD1/RP65 - Left backward
    TRISDbits.TRISD2 = 0;    // RD2/RP66 - Left forward
    TRISDbits.TRISD3 = 0;    // RD3/RP67 - Right backward
    TRISDbits.TRISD4 = 0;    // RD4/RP68 - Right forward
    
    // RPOR registers are split across multiple SFRs on this device:
    // RP64-65 -> RPOR0 | RP66-67 -> RPOR1 | RP68-69 -> RPOR2
    // OC function codes: OC1=18, OC2=19, OC3=20, OC4=21
    RPOR0bits.RP65R = 18;    // RP65 -> OC1
    RPOR1bits.RP66R = 19;    // RP66 -> OC2
    RPOR1bits.RP67R = 20;    // RP67 -> OC3
    RPOR2bits.RP68R = 21;    // RP68 -> OC4
    
    // === Button Inputs (RE8, RE9) ===
    TRISEbits.TRISE8 = 1;    // RE8 = Start button
    TRISEbits.TRISE9 = 1;    // RE9 = Skip button
    
    // Enable internal pull-ups (bitwise to avoid header naming mismatches)
    CNPUE |= (1 << 8) | (1 << 9);
    
    // === LED A0 (RA0) ===
    TRISAbits.TRISA0 = 0;    // Output
    LATAbits.LATA0 = 0;      // Off initially
    
    // === IR Sensor Enable (RB9) ===
    TRISBbits.TRISB9 = 0;    // RB9 = IR enable output
    LATBbits.LATB9 = 0;      // Disable IR initially
}