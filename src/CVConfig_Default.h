// CVConfig_Default.h

#ifndef _CVCONFIG_DEFAULT_h
#define _CVCONFIG_DEFAULT_h

#if defined(ARDUINO) && ARDUINO >= 100
	#include "arduino.h"
#else
	#include "WProgram.h"
#endif

#ifndef DEFAULT_DECODER_ADDRESS
#define DEFAULT_DECODER_ADDRESS 3
#endif

#ifndef DECODER_VERSION
#define DECODER_VERSION 1
#endif

#ifndef CV_AUX3_AUTO_OFF
#define CV_AUX3_AUTO_OFF 88
#endif

#ifndef CV_AUX3_DIR
#define CV_AUX3_DIR 63
#endif

#ifndef CV_AUX3_MODE
#define CV_AUX3_MODE 68
#endif

#ifndef CV_AUX3_TIME_ON
#define CV_AUX3_TIME_ON 73
#endif

#ifndef CV_AUX3_TIME_OFF
#define CV_AUX3_TIME_OFF 78
#endif

#ifndef CV_AUX4_AUTO_OFF
#define CV_AUX4_AUTO_OFF 89
#endif

#ifndef CV_AUX4_DIR
#define CV_AUX4_DIR 64
#endif

#ifndef CV_AUX4_MODE
#define CV_AUX4_MODE 69
#endif

#ifndef CV_AUX4_TIME_ON
#define CV_AUX4_TIME_ON 74
#endif

#ifndef CV_AUX4_TIME_OFF
#define CV_AUX4_TIME_OFF 79
#endif

#ifndef CV_AUX5_AUTO_OFF
#define CV_AUX5_AUTO_OFF 90
#endif

#ifndef CV_AUX5_DIR
#define CV_AUX5_DIR 65
#endif

#ifndef CV_AUX5_MODE
#define CV_AUX5_MODE 70
#endif

#ifndef CV_AUX5_TIME_ON
#define CV_AUX5_TIME_ON 75
#endif

#ifndef CV_AUX5_TIME_OFF
#define CV_AUX5_TIME_OFF 80
#endif

// --- Ende der Default-Defines ---

// Structure for CV Values Table
struct CVPair {
	uint16_t  CV;
	uint8_t   Value;
};

// External declaration of the default CV values array
extern const CVPair FactoryDefaultCVs[] PROGMEM;

// Provide size as separate constant
extern const uint8_t FactoryDefaultCVsCount;

#endif

