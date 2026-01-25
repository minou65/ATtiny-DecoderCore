
#ifndef _SOUNDCONTROL_H_
#define _SOUNDCONTROL_H_

#include "DecoderCoreConfig.h"
#include <Arduino.h>

void SetFuncStateSound(uint8_t Func, uint8_t state);
void notifyCVChangeSound(uint16_t CV, uint8_t Value);

void setupSound();
void loopSound();

#ifndef RX_PIN
#define RX_PIN -1			// RX Pin for Sound Module
#endif

#ifndef TX_PIN
#define TX_PIN -1			// TX Pin for Sound Module
#endif

#endif // _SOUNDCONTROL_H_