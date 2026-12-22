#include "DecoderCoreConfig.h"
#include <Arduino.h>

#if SOUND_FEATURE == 1

#include "SoundControl.h"

#if USE_DEFAULT_CVCONFIG == 0
#include "CVConfig.h"
#endif
#include "CVConfig_Default.h"

#if USE_DEFAULT_PINCONFIG == 0
#include "PinConfig.h"
#endif
#include "PinConfig_Default.h"

#include "ATtiny_DecoderCore.h"
#include "DccControl.h"

#include <DFRobotDFPlayerMini.h>
#if !defined(__AVR_ATmega328P__)
#include <SoftwareSerial.h>
SoftwareSerial mySoftwareSerial(RX_PIN, TX_PIN);
#endif

DFRobotDFPlayerMini myDFPlayer;

static uint32_t functionStates;
static uint8_t volume;
static uint8_t sentVolume = 255;
static uint8_t equalizer;
static uint8_t sentEqualizer = 255;
static uint8_t pendingSound;
static bool soundPending;
static bool muted;
static bool loopEnabled;
static unsigned long soundStartTime;

void SetFuncStateSound(uint8_t Func, uint8_t state) {
    if (Func > 28)
        return;

    const uint32_t mask = 1UL << Func;
    const bool active = state != 0;
    if (((functionStates & mask) != 0) == active)
        return;
    if (active)
        functionStates |= mask;
    else
        functionStates &= ~mask;

    const uint8_t sound = Dcc.getCV(CV_SND_FN_ASSIGNMENT_BASE + Func);
    if (sound == 250) {
        muted = active;
    } else if (active && sound == 251) {
        if (volume < 30)
            ++volume;
    } else if (active && sound == 252) {
        if (volume > 0)
            --volume;
    } else if (active && sound >= 1 && sound <= 240) {
        pendingSound = sound;
        soundPending = true;
    }
}

void notifyCVChangeSound(uint16_t CV, uint8_t Value) {
    if (CV == CV_SND_VOLUME)
        volume = Value > 30 ? 30 : Value;
    else if (CV == CV_SND_EQ)
        equalizer = Value > 5 ? 5 : Value;
}

void setupSound() {
#if defined(__AVR_ATmega328P__)
    Serial.begin(9600);
    myDFPlayer.begin(Serial, false, false);
#else
    mySoftwareSerial.begin(9600);
    myDFPlayer.begin(mySoftwareSerial, false, false);
#endif
    const uint8_t configuredVolume = Dcc.getCV(CV_SND_VOLUME);
    const uint8_t configuredEq = Dcc.getCV(CV_SND_EQ);
    volume = configuredVolume > 30 ? 30 : configuredVolume;
    equalizer = configuredEq > 5 ? 5 : configuredEq;
    soundStartTime = millis();
}

void loopSound() {
    if (millis() - soundStartTime < 3000)
        return;

    const uint8_t targetVolume = muted ? 0 : volume;
    if (sentVolume != targetVolume) {
        myDFPlayer.volume(targetVolume);
        sentVolume = targetVolume;
        return;
    }
    if (sentEqualizer != equalizer) {
        myDFPlayer.EQ(equalizer);
        sentEqualizer = equalizer;
        return;
    }
    if (!soundPending)
        return;

    const uint8_t sound = pendingSound;
    soundPending = false;
    if (sound <= 100) {
        if (loopEnabled) {
            myDFPlayer.disableLoop();
            loopEnabled = false;
        }
        myDFPlayer.playMp3Folder(sound);
    } else if (sound <= 200) {
        myDFPlayer.advertise(sound);
    } else {
        myDFPlayer.playMp3Folder(sound);
        myDFPlayer.enableLoop();
        loopEnabled = true;
    }
}

#else

void setupSound() {}
void loopSound() {}
void SetFuncStateSound(uint8_t Func, uint8_t state) {}
void notifyCVChangeSound(uint16_t CV, uint8_t Value) {}

#endif
