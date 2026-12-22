
#ifndef _SOUNDCONTROL_H_
#define _SOUNDCONTROL_H_

#include "DecoderCoreConfig.h"
#include <Arduino.h>

void SetFuncStateSound(uint8_t Func, uint8_t state);
void notifyCVChangeSound(uint16_t CV, uint8_t Value);

void setupSound();
void loopSound();

#endif // _SOUNDCONTROL_H_