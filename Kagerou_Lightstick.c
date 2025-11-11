/******************************************************************
                  || Source Code Information ||
******************************************************************

Developed by: Rhythm8503
Controller: ATTiny85
LED Controller: WS2812B
IMU Sensor: ADXL345BCCZ-RL
Lithium Battery: 18650

*******************************************************************
                        || Libraries ||
******************************************************************/

#include <avr/io.h>        /* AVR IO Library */
#include <stdio.h>         /* Mandatory Studio Library */
#include <util/delay.h>    /* ATTiny85 Delay functions */ 
#include <avr/interrupt.h> /* AVR Interrupt Library */
#include <avr/power.h> 
#include <FastLED.h>       /* WS2812 LED Library */
#include "ADXL345.h"       /* ADXL345 Header File */
#include "WS2812.h"        /* WS2812 Header File */
#include <Adafruit_NeoPixel.h> /*WS2812B LED Driver */

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRBW + NEO_KHZ800);

/*******************************************************************
                        || Definitions ||
******************************************************************/

#define LONG_PRESS 3000
#define DEBOUNCE 250

/******************************************************************
                     || Global Variables ||
******************************************************************/
bool LED_Flashing = false;
bool LED_Pulsing = false;
bool LED_Cycle = false;

volatile bool LeftButton_Flag = 0;
volatile bool LeftButton_LONG = 0;
volatile bool RightButton_Flag = 0;
volatile bool RightButton_LONG = 0;
volatile uint8_t last_state = 0xFF;
volatile uint8_t IMU_State = 0;
volatile uint8_t LED_Brightness = 25;
volatile uint8_t LED_Mode = 0;
volatile uint32_t Timer1 = 0;

/******************************************************************
                      || Initalization ||
******************************************************************/
void init_io(void) {
  /* Setting Data Direct Register */
  cli();                                  /* Disable Global Interrupt */
  DDRB &= ~((1 << DDB3) | (1 << DDB4));   /* Loading Register PB4 & PB5 as INPUTS */
  PORTB |= (1 << PB3) | (1 << PB4);       /* Setting Internal Pull-up HIGH */

  /* Port Interrupt Initalization */
  PCMSK |= (1 << PCINT3) | (1 << PCINT4); /* Enable PB4 and PB5 */
  GIMSK |= (1 << PCIE);                   /* Enable Pin Change Interrupt */
  sei();                                  /* Enable Global Interrupt */

  /* Reference ATMEL-2586Q-AVR-08/2013 Page 56 */
}

void init_i2C(void) {
  /* Setting Data Direct Registers */
  DDRB |= (1 << PB0) | (1 << PB2); /* Setting Pin Mode */
  PORTB |= (1 << PB0) | (1 << PB2); /* Setting Internal Pull-up HIGH */

  /* USI Register Setup for i2c Two-Wire Communication */
  USIDR = 0xFF;

	USICR = (1 << USIWM1) | (1 << USICLK);
  
  USISR = (1 << USISIF) | (1 << USIOIF) | (1 << USIPF) | (1 << USIDC);

  /* Ref: Table 15-1 & Table 15-2 */
}

void init_timer(void) {
  TCCR1 = (1 << CTC1);    /* CTC Mode Enabled, Clock is OFF */
  OCR1A = 124;            /* 8MHz / 64 = 125kHz → 125 ticks = 1 ms */
  TIMSK |= (1 << OCIE1A);
}


/******************************************************************
                   || Functions & Interrupts ||
******************************************************************/
ISR (TIMER1_COMPA_vect) {
  /* Long Button Press leads to IMU Settings Changed! */
  if (LeftButton_Flag == 1 && RightButton_Flag == 0) {
    Timer1++;
    if (Timer1 >= LONG_PRESS) {
      LeftButton_Flag = 0;
      IMU_State = (IMU_State >= 4) ? 1 : IMU_State++;  
    }
  }

  if (RightButton_Flag == 1 && LeftButton_Flag == 0) {
    Timer1++;
    if (Timer1 >= LONG_PRESS) {
      RightButton_Flag = 0;
      LED_Brightness = (LED_Brightness >= 100) ? 25 : LED_Brightness + 25;  
    }
  }
}


ISR (PCINT0_vect) {
  /* Short Button Press leads to Switched LED Mode! */
  uint8_t current = PINB;
  uint8_t changed = current ^ last_state;  /* XOR = bits that flipped */
  uint8_t fallen  = ~current & changed;    /* Bits that went 1→0 */
  uint8_t risen   = current & changed;     /* Bits that went 0→1 */
  
  if ( (fallen & (1 << PB3)) && (PINB & (1 << PB4)) ) {               /* Singular button Press */
    LeftButton_Flag = 1;
    TCNT1 = 0;                                /* Reset Timer Counter */
    TCCR1 |= ((1 << CS12) | (1 << CS10));     /* Clock is ON */
    Timer1 = 0;
  }

  if (risen & (1 << PB3) && LeftButton_Flag != 0 && PINB & (1 << PB4)) {
    if (LeftButton_Flag == 1 && Timer1 < LONG_PRESS && DEBOUNCE < Timer1) {
      TCCR1 &= ~((1 << CS12) | (1 << CS10));    /* Clock is OFF */
      LED_Mode = (LED_Mode >= 25) ? 1 : LED_Mode++;        /* Increment Mode, reset to 1 after exceeding 15 */
    }
  }

  if ((fallen & (1 << PB4)) && (PINB & (1 << PB3))) {                /* Singular button Press */
    RightButton_Flag = true;
    TCNT1 = 0;                                /* Reset Timer Counter */
    TCCR1 |= ((1 << CS12) | (1 << CS10));     /* Clock is ON */
    Timer1 = 0;
  }

  if (risen & (1 << PB4) && RightButton_Flag != 0 && PINB & (1 << PB3)) {
    if (RightButton_Flag == 1 && Timer1 < LONG_PRESS && DEBOUNCE < Timer1) {
      TCCR1 &= ~((1 << CS12) | (1 << CS10));    /* Clock is OFF */
      LED_Mode = (LED_Mode <= 1) ? 25 : LED_Mode--;       /* Increment Mode, reset to 1 after exceeding 15 */
    }
  }
}

/******************************************************************
                       || Control Loop ||
******************************************************************/

int main(void) {
  /* Initalization Functions for Boot */
  init_io();                        /* Initalize Interrupt Ports */
  init_i2C();                       /* Activate i2C for ADXL Accelerometer */
  init_timer();                     /* Initalize Global Count Timer */

  init_ADXL345();                   /* Initalize ADXL345 Sensor */
  ADXL345_range(0x02);              /* Set ADXL345 Range to 8G */
  ADXL345_datarate(ADXL345_BW_400); /* Set ADXL345 Datarate to 800Hz */

  init_WS2812B();                   /* Initalize Ports for WS2812B LEDs */

  /* Primary Control Loop */
  while(1) {

    /* WS2812B LED Control */
    switch(IMU_State) {
      case 1: 
        LED_Cycle = false;
      break;

      case 2:
        LED_Flashing = true;
      break;

      case 3:
        LED_Flashing = false;
        LED_Pulsing = true;
      break;

      case 4:
        LED_Pulsing = false;
        LED_Cycle = true;
      break;
    }

    ADXL345_read(); /* ADXL345 I2C Sensor Read */

    /* First Cycle from the first 15 colors available */
    if (LED_Mode < 17 && LED_Mode > 1) { /* LED Mode must be between 1-16*/
      ColorCycle(LED_Mode, LED_Brightness);
    }

    else if (LED_Mode > 16) {            /* LED Mode must be between 17 - 25 */
      AnimationSelection(LED_Mode, LED_Brightness);
    }

    else if (LED_Mode == 1) {           /* LED Mode if 1 will turn off lights */
      WS2812_Off();
    }

  }
}


                      