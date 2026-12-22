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
#include <SoftwareSerial.h>
#include <Arduino.h>

uint8_t lastVolume = 0;
uint8_t newVolume = 0;

uint8_t lastSound = 0;
uint8_t newSound = 0;

SoftwareSerial mySoftwareSerial(RX_PIN, TX_PIN); // RX, TX
DFRobotDFPlayerMini myDFPlayer;

void SetFuncStateSound(uint8_t Func, uint8_t state) {
#ifdef DEBUG_FUNCTIONS
    Serial.print("SetFuncState: Func: ");
    Serial.print(Func, DEC);
    Serial.print("  State: ");
    Serial.println(state, DEC);
#endif

    uint8_t value_ = Dcc.getCV(CV_AUX_FN_ASSIGNMENT_BASE + Func);
    uint8_t sound_ = Dcc.getCV(CV_SND_FN_ASSIGNMENT_BASE + Func);

    switch (sound_) {
    case 0: // do nothing
        break;

    case 250:   // Mute, unmute
        if (state) {
            newVolume = 0;
        }
        else {
            newVolume = Dcc.getCV(CV_SND_VOLUME);
        }
        break;
    case 251:   // Volume up
        if ((lastVolume == newVolume) && (state)) {
            newVolume++;
            if (newVolume > 30)
                newVolume = 30;
        }
        break;
    case 252:   // Volume down
        if ((lastVolume == newVolume) && (state)) {
            newVolume--;
            if (newVolume < 1)
                newVolume = 1;
        }
        break;
    default: // Play sound
        if ((state) && (lastSound != value_))
            newSound = value_;

    }
}

void notifyCVChangeSound(uint16_t CV, uint8_t Value) {
    switch (CV) {
        // case CV_MANUFACTURER_ID:
        // break;
    case CV_SND_VOLUME:
        uint8_t volume_ = Dcc.getCV(CV_SND_VOLUME);
        if (volume_ > 30)
            volume_ = 30;
        myDFPlayer.volume(volume_);  //Set volume value (0~30).
        break;

    case CV_SND_EQ:
        uint8_t eq_ = Dcc.getCV(CV_SND_EQ);
        if (eq_ > 5)
            eq_ = 5;
        myDFPlayer.EQ(eq_);
        break;
    }
}

void setupSound() {
    mySoftwareSerial.begin(9600);

#ifdef DEBUG_PRINT
    Serial.println();
    Serial.println(F("DFRobot DFPlayer Mini Demo"));
    Serial.println(F("Initializing DFPlayer ... (May take 3~5 seconds)"));
#endif // DEBUG_PRINT

    if (!myDFPlayer.begin(mySoftwareSerial, false)) {  //Use softwareSerial to communicate with mp3.

#ifdef DEBUG_PRINT
        Serial.println(F("Unable to begin:"));
        Serial.println(F("1.Please recheck the connection!"));
        Serial.println(F("2.Please insert the SD card!"));
#endif // DEBUG_PRINT

        while (true);
    }

#ifdef DEBUG_PRINT
    Serial.println(F("DFPlayer Mini online."));
#endif // DEBUG_PRINT

    myDFPlayer.setTimeOut(500); //Set serial communictaion time out 500ms

    // set volume
    uint8_t volume_ = Dcc.getCV(CV_SND_VOLUME);
    if (volume_ > 30)
        volume_ = 30;
    myDFPlayer.volume(volume_);  //Set volume value (0~30).

    // set EQ
    uint8_t eq_ = Dcc.getCV(CV_SND_EQ);
    if (eq_ > 5)
        eq_ = 5;
    myDFPlayer.EQ(eq_);

    //----Set device we use SD as default----
    myDFPlayer.outputDevice(DFPLAYER_DEVICE_SD);

}

void loopSound() {
    if (lastVolume != newVolume) {
        lastVolume = newVolume;
        myDFPlayer.volume(lastVolume);
    }

    if (lastSound != newSound) {
        lastSound = newSound;
        if ((lastSound >= 1) && (lastSound <= 100)) {
            myDFPlayer.play(lastSound);

        }
        else if ((lastSound >= 101) && (lastSound <= 200)) {
            myDFPlayer.advertise(lastSound);

        }
        else if ((lastSound >= 201) && (lastSound <= 240)) {
            myDFPlayer.loop(lastSound);

        }
    }
}


#else

void setupSound() {
    // Sound feature disabled
}

void loopSound() {
    // Sound feature disabled
}

void SetFuncStateSound(uint8_t Func, uint8_t state){
    // Sound feature disabled
}

void notifyCVChangeSound(uint16_t CV, uint8_t Value){
    // Sound feature disabled
}
    
#endif // SOUND_FEATURE == 1