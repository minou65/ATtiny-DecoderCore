// PinConfig.h

#ifndef _PINCONFIG_h
#define _PINCONFIG_h

#include <Arduino.h>

#ifdef __AVR_ATmega328P__
// This section defines the Arduino UNO Pins to use 

#define DCC_PIN     2
#define DCC_PIN_INT 1   // Interrupt number of the pin

#define DCC_ACK_PIN 3

#define LED_PIN_FWD 3
#define LED_PIN_REV 5
#define LED_PIN_AUX3 6
#define LED_PIN_AUX4 9
#define LED_PIN_AUX5 10

#define NUM_OUTPUTS 5

#if SOUND_FEATURE == 1
#define RX_PIN 10
#define TX_PIN 11
#endif // SOUND_FEATURE


#elif defined(__AVR_ATtiny85__)
// This section defines the Arduino ATTiny85 Pins to use 

// on a attiny debugger do not run 
#undef DEBUG_FUNCTIONS
#undef DEBUG_SPEED
#undef DEBUG_PWM
#undef DEBUG_DCC_ACK
#undef DEBUG_DCC_MSG
#undef DEBUG_PRINT

#define DCC_PIN         2 
#define DCC_PIN_INT     PCINT2   // Interrupt number of the pin

#define LED_PIN_FWD     0   // AUX 1
#define LED_PIN_REV     1   // AUX 2
#define LED_PIN_AUX3    4  // AUX 3

#define DCC_ACK_PIN     LED_PIN_FWD

#if SOUND_FEATURE == 1

#define RX_PIN 3
#define TX_PIN 4

#define NUM_OUTPUTS 3

#else

#define LED_PIN_AUX4 3

#define NUM_OUTPUTS 4

#endif // SOUND_FEATURE

#else
#error "Unsupported CPU, you need to add another configuration section for your CPU"
#endif 

#endif

