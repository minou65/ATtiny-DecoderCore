// CVConfig.h

#ifndef _CVCONFIG_h
#define _CVCONFIG_h

#include <NmraDcc.h>
#include <Arduino.h>

// Structure for CV Values Table
struct CVPair {
    uint16_t  CV;
    uint8_t   Value;
};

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
#endif // SOUND_FEATURE == 1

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
#define LED_PIN_AUX3    4   // AUX 3

#define DCC_ACK_PIN     LED_PIN_FWD

#if SOUND_FEATURE == 1

#define RX_PIN 3
#define TX_PIN 4

#define NUM_OUTPUTS 3

#else

#define LED_PIN_AUX4 3

#define NUM_OUTPUTS 4

#endif // SOUND_FEATURE == 1

#else
#error "Unsupported CPU, you need to add another configuration section for your CPU"
#endif 

#ifndef DEFAULT_DECODER_ADDRESS
#define DEFAULT_DECODER_ADDRESS 3
#endif

#ifndef DECODER_VERSION
#define DECODER_VERSION 1
#endif // !DECODER_VERSION

#define DIR_BIT_FWD	0
#define DIR_BIT_REV	1
#define DIR_BIT_BOTH 2

// CV Addresses we will be using
#define CV_VSTART  2
#define CV_VHIGH   5
#define CV_Reset    8

#define CV_ANALOG_MODE 13

#define CV_DECODER_UNLOCK	15		// Decoder unlock, must have the same value as CV_DECODER_CARRIER
#define CV_DECODER_CARRIER	16

#define CV_AUX_FN_ASSIGNMENT_BASE 30

#define CV_AUX1_DIR 61
#define CV_AUX2_DIR 62
#define CV_AUX3_DIR 63

#if SOUND_FEATURE == 0
#define CV_AUX4_DIR 64
#define CV_AUX5_DIR 65
#endif // SOUND_FEATURE == 0

#define CV_AUX1_MODE 66
#define CV_AUX2_MODE 67
#define CV_AUX3_MODE 68

#if SOUND_FEATURE == 0
#define CV_AUX4_MODE 69
#define CV_AUX5_MODE 70
#endif // SOUND_FEATURE == 0

#define CV_AUX1_TIME_ON 71
#define CV_AUX2_TIME_ON 72
#define CV_AUX3_TIME_ON 73

#if SOUND_FEATURE == 0
#define CV_AUX4_TIME_ON 74
#define CV_AUX5_TIME_ON 75
#endif // SOUND_FEATURE == 0

#define CV_AUX1_TIME_OFF 76
#define CV_AUX2_TIME_OFF 77
#define CV_AUX3_TIME_OFF 78

#if SOUND_FEATURE == 0
#define CV_AUX4_TIME_OFF 79
#define CV_AUX5_TIME_OFF 80
#endif // SOUND_FEATURE == 0

#define CV_AUX1_BRIGHTNESS  81
#define CV_AUX2_BRIGHTNESS  82

#define CV_AUX1_AUTO_OFF 86
#define CV_AUX2_AUTO_OFF 87
#define CV_AUX3_AUTO_OFF 88

#if SOUND_FEATURE == 0
#define CV_AUX4_AUTO_OFF 89
#define CV_AUX5_AUTO_OFF 90
#endif // SOUND_FEATURE == 0

#define CV_AUX_Save     122
#define CV_AUX_State    255

#define CV_ALLWAYS_ON   123

#if SOUND_FEATURE == 1
#define CV_SND_VOLUME   125 // Sound volume CV
#define CV_SND_EQ       126 // Sound EQ CV
#define CV_SND_FN_ASSIGNMENT_BASE 130 // Base address for sound function assignment
#endif // SOUND_FEATURE == 1

// External declaration of the default CV values array
extern const CVPair FactoryDefaultCVs[];

// Provide size as separate constant
extern const uint8_t FactoryDefaultCVsCount;

#endif

