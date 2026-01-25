/*
 Name:		ATtiny_DecoderCore.h
 Created:	12.01.2026 06:19:50
 Author:	andy
 Editor:	http://www.visualmicro.com
*/

#ifndef _ATtiny_DecoderCore_h
#define _ATtiny_DecoderCore_h

#if defined(ARDUINO) && ARDUINO >= 100
	#include "arduino.h"
#else
	#include "WProgram.h"
#endif

#include "DecoderCoreConfig.h"
#include "LEDControl.h"
#include "DccControl.h"
#include "CVConfig.h"
#include <NmraDcc.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-variable"
#include <EEPROM.h>
#pragma GCC diagnostic pop

#if SOUND_FEATURE == 1
#include "SoundControl.h"
#endif // SOUND_FEATURE

#if CAR_DECODER == 1 // cDecoder
#endif // CAR_DECODER

#if FUNC_DECODER == 1 // fDecoder
#endif // FUNC_DECODER

// DEFAULT_DECODER_ADDRESS sets the default DCC address for the decoder if not defined elsewhere.
// DECODER_VERSION defines the firmware version of the decoder if not defined elsewhere.
#ifndef DEFAULT_DECODER_ADDRESS
#define DEFAULT_DECODER_ADDRESS 3
#endif

#ifndef DECODER_VERSION
#define DECODER_VERSION 1
#endif


/* a=target variable, b=bit number to act upon 0-n */
#define BIT_SET(a,b) ((a) |= (1ULL<<(b)))
#define BIT_CLEAR(a,b) ((a) &= ~(1ULL<<(b)))
#define BIT_FLIP(a,b) ((a) ^= (1ULL<<(b)))
#define BIT_CHECK(a,b) (!!((a) & (1ULL<<(b))))        // '!!' to make sure this returns 0 or 1

/* x=target variable, y=mask */
#define BITMASK_SET(x,y) ((x) |= (y))
#define BITMASK_CLEAR(x,y) ((x) &= (~(y)))
#define BITMASK_FLIP(x,y) ((x) ^= (y))
#define BITMASK_CHECK_ALL(x,y) (((x) & (y)) == (y))   // warning: evaluates y twice
#define BITMASK_CHECK_ANY(x,y) ((x) & (y))

// Bitmask array
const uint8_t bitmask[] PROGMEM = { 1, 2, 4, 8, 16 };

#endif

