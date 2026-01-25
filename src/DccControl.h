// DccControl.h

#ifndef _DCCCONTROL_h
#define _DCCCONTROL_h

#include "DecoderCoreConfig.h"
#include <NmraDcc.h>
#include <Arduino.h>

extern NmraDcc  Dcc;

void beginDCC();
void setupDCC();
void loopDCC();

#endif

