#include "DccControl.h"

#include "ATtiny_DecoderCore.h"

// Include default pin configuration (can be overridden by project PinConfig.h)
#include "PinConfig_Default.h"

#include "CVConfig.h"
#include "LEDControl.h"

#include <NmraDcc.h>
#include <Arduino.h>

NmraDcc  Dcc;
LED Aux[NUM_OUTPUTS];

void SetFuncState(uint8_t Func, uint8_t state);

// Some global state variables

uint8_t lastAUXState = 0;  // Save the State for the Outputs
bool saveAUXState = false;

uint8_t newDirection = 0;
uint8_t lastDirection = 0;

uint8_t newSpeed = 0;
uint8_t lastSpeed = 0;
uint8_t numSpeedSteps = SPEED_STEP_128;

uint8_t vStart;
uint8_t vHigh;
uint8_t analogMode;
uint8_t AllwaysOn;

#define AUX1 0
#define AUX2 1
#define AUX3 2
#define AUX4 3
#define AUX5 4

uint8_t FactoryDefaultCVIndex = 0;
uint16_t lastDCCTime = millis();        // when we last recived a DCC signal
uint8_t currentDCCInterval = 100;

// This call-back function is called when a CV Value changes so we can update CVs we're using
void notifyCVChange(uint16_t CV, uint8_t Value) {
    switch (CV) {
        // case CV_MANUFACTURER_ID:
        break;

    case CV_VERSION_ID:
        break;

    case CV_DECODER_CARRIER:
        break;

    case CV_DECODER_UNLOCK:
        break;

    case CV_VSTART:
        vStart = Value;
        break;

    case CV_VHIGH:
        vHigh = Value;
        break;

#if SOUND_FEATURE == 1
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

#endif // SOUND_FEATURE == 1

    case CV_Reset:
        if (Value == 8) {
            notifyCVResetFactoryDefault();
        }
        break;

    case CV_ANALOG_MODE:
        analogMode = Dcc.getCV(CV_ANALOG_MODE);
        break;

    default:
        if (FactoryDefaultCVIndex == 0)
            beginDCC();
    }

}

uint8_t notifyCVRead(uint16_t CV) {
#ifdef DEBUG_FUNCTIONS
    Serial.print(F("notifyCVRead: CV: "));
    Serial.print(CV, DEC);
    Serial.print(F(" = "));
#endif

    uint16_t value_ = 0;

    switch (CV) {
    case CV_VERSION_ID:
        value_ = DECODER_VERSION;

    case CV_MANUFACTURER_ID:
        value_ = MAN_ID_DIY;

    default:
        value_ = eeprom_read_byte((uint8_t*)CV);
    }

#ifdef DEBUG_FUNCTIONS
    Serial.println(value_, DEC);
#endif // DEBUG_FUNCTIONS

    return value_;
}

uint8_t notifyCVWrite(uint16_t CV, uint8_t Value) {
#ifdef DEBUG_FUNCTIONS
    Serial.print(F("notifyCVWrite: CV: "));
    Serial.print(CV, DEC);
    Serial.print(F(" = "));
    Serial.println(Value, DEC);
#endif

    if ((Dcc.getCV(CV_DECODER_CARRIER) == Dcc.getCV(CV_DECODER_UNLOCK)) || CV == CV_DECODER_UNLOCK || CV == CV_AUX_State) {

#ifdef DEBUG_FUNCTIONS
        Serial.println(F("Decoder not looked or CV_DECODER_UNLOCK or CV_AUX_State"));
#endif

        if (eeprom_read_byte((uint8_t*)CV) != Value) {
            eeprom_write_byte((uint8_t*)CV, Value);

            if (notifyCVChange)
                notifyCVChange(CV, Value);
        }
        return eeprom_read_byte((uint8_t*)CV);

    };
    return 0;
};

void notifyCVResetFactoryDefault() {
    // Make FactoryDefaultCVIndex non-zero and equal to num CV's to be reset 
    // to flag to the loop() function that a reset to Factory Defaults needs to be done
    FactoryDefaultCVIndex = FactoryDefaultCVsCount;
};

// This call-back function is called whenever we receive a DCC Speed packet for our address 
void notifyDccSpeed(uint16_t Addr, DCC_ADDR_TYPE AddrType, uint8_t Speed, DCC_DIRECTION Dir, DCC_SPEED_STEPS SpeedSteps) {
#ifdef DEBUG_SPEED
    Serial.print("notifyDccSpeed: Addr: ");
    Serial.print(Addr, DEC);
    Serial.print((AddrType == DCC_ADDR_SHORT) ? "-S" : "-L");
    Serial.print(" Speed: ");
    Serial.print(Speed, DEC);
    Serial.print(" Steps: ");
    Serial.print(SpeedSteps, DEC);
    Serial.print(" Dir: ");
    Serial.println((Dir == DCC_DIR_FWD) ? "Forward" : "Reverse");
#endif

    newDirection = Dir;
    newSpeed = Speed;
    numSpeedSteps = SpeedSteps;

    for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
        Aux[i_].newDirection(Dir);
    }

};

// This call-back function is called whenever we receive a DCC Function packet for our address 
void notifyDccFunc(uint16_t Addr, DCC_ADDR_TYPE AddrType, FN_GROUP FuncGrp, uint8_t FuncState) {
#ifdef DEBUG_FUNC2
    Serial.print("notifyDccFunc: Addr: ");
    Serial.print(Addr, DEC);
    Serial.print((AddrType == DCC_ADDR_SHORT) ? "-S" : "-L");
    Serial.print("  Function Group: ");
    Serial.println(FuncGrp, DEC);
#endif

    switch (FuncGrp) {
#ifdef NMRA_DCC_ENABLE_14_SPEED_STEP_MODE    
    case FN_0:
        SetFuncState(0, (FuncState & FN_BIT_00) ? 1 : 0);
        break;
#endif

    case FN_0_4:

#ifdef DEBUG_FUNC
        uint8_t newLedState_ = (FuncState & FN_BIT_00) ? 1 : 0;
        Serial.print(" FN 0: ");
        Serial.println(newLedState_);
#endif

        // Only process Function 0 in this packet if we're not in Speed Step 14 Mode
        if (Dcc.getCV(CV_29_CONFIG) & CV29_F0_LOCATION) {
            SetFuncState(0, (FuncState & FN_BIT_00) ? 1 : 0);
        }

        SetFuncState(1, (FuncState & FN_BIT_01) ? 1 : 0);
        SetFuncState(2, (FuncState & FN_BIT_02) ? 1 : 0);
        SetFuncState(3, (FuncState & FN_BIT_03) ? 1 : 0);
        SetFuncState(4, (FuncState & FN_BIT_04) ? 1 : 0);

        break;

    case FN_5_8:
        SetFuncState(5, (FuncState & FN_BIT_05) ? 1 : 0);
        SetFuncState(6, (FuncState & FN_BIT_06) ? 1 : 0);
        SetFuncState(7, (FuncState & FN_BIT_07) ? 1 : 0);
        SetFuncState(8, (FuncState & FN_BIT_08) ? 1 : 0);
        break;

    case FN_9_12:
        SetFuncState(9, (FuncState & FN_BIT_09) ? 1 : 0);
        SetFuncState(10, (FuncState & FN_BIT_10) ? 1 : 0);
        SetFuncState(11, (FuncState & FN_BIT_11) ? 1 : 0);
        SetFuncState(12, (FuncState & FN_BIT_12) ? 1 : 0);
        break;

    case FN_13_20:
        SetFuncState(13, (FuncState & FN_BIT_13) ? 1 : 0);
        SetFuncState(14, (FuncState & FN_BIT_14) ? 1 : 0);
        SetFuncState(15, (FuncState & FN_BIT_15) ? 1 : 0);
        SetFuncState(16, (FuncState & FN_BIT_16) ? 1 : 0);
        SetFuncState(17, (FuncState & FN_BIT_17) ? 1 : 0);
        SetFuncState(18, (FuncState & FN_BIT_18) ? 1 : 0);
        SetFuncState(19, (FuncState & FN_BIT_19) ? 1 : 0);
        SetFuncState(20, (FuncState & FN_BIT_20) ? 1 : 0);
        break;

    case FN_21_28:
        SetFuncState(21, (FuncState & FN_BIT_21) ? 1 : 0);
        SetFuncState(22, (FuncState & FN_BIT_22) ? 1 : 0);
        SetFuncState(23, (FuncState & FN_BIT_23) ? 1 : 0);
        SetFuncState(24, (FuncState & FN_BIT_24) ? 1 : 0);
        SetFuncState(25, (FuncState & FN_BIT_25) ? 1 : 0);
        SetFuncState(26, (FuncState & FN_BIT_26) ? 1 : 0);
        SetFuncState(27, (FuncState & FN_BIT_27) ? 1 : 0);
        SetFuncState(28, (FuncState & FN_BIT_28) ? 1 : 0);
        break;
    default:
        // FN_LAST or unknown function group - do nothing
        break;
    }

    // get AUX state 
    for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
        // (number & ~(1UL << n)) will clear the nth bit and (x << n) will set the nth bit to x.
        lastAUXState = (lastAUXState & ~(1UL << i_)) | (int(Aux[i_].state()) << i_);

    }

#ifdef DEBUG_FUNC2
    Serial.print(F("AUX State: "));
    Serial.print(lastAUXState, BIN);

    Serial.println();
#endif

    if (saveAUXState)
        Dcc.setCV(CV_AUX_State, lastAUXState);

#ifdef DEBUG_FUNCTIONS
    Serial.println();
#endif
}

void SetFuncState(uint8_t Func, uint8_t state) {
#ifdef DEBUG_FUNCTIONS
    Serial.print("SetFuncState: Func: ");
    Serial.print(Func, DEC);
    Serial.print("  State: ");
    Serial.println(state, DEC);
#endif

    uint8_t value_ = Dcc.getCV(CV_AUX_FN_ASSIGNMENT_BASE + Func);

    for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
        if (BIT_CHECK(value_, i_)) {
            Aux[i_].newState(state);
        }

        if (BIT_CHECK(AllwaysOn, pgm_read_byte(&bitmask[i_]))) {
            Aux[i_].newState(1);
        }

    }

#ifdef sDecoder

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
#endif // sDecoder

}

// This call-back function is called whenever we receive a DCC Packet
void notifyDccMsg(DCC_MSG* Msg) {
#ifdef  DEBUG_DCC_MSG
    Serial.print("notifyDccMsg: ");
    for (uint8_t i_ = 0; i_ < Msg->Size; i_++) {
        Serial.print(Msg->Data[i_], HEX);
        Serial.write(' ');
    }
    Serial.println();
#endif

    lastDCCTime = millis();

}

// This call-back function is called by the NmraDcc library when a DCC ACK needs to be sent
// Calling this function should cause an increased 60ma current drain on the power supply for 6ms to ACK a CV Read
// So we will just turn the motor on for 8ms and then turn it off again.
void notifyCVAck(void) {
#ifdef DEBUG_DCC_ACK
    Serial.println("notifyCVAck");
#endif

    digitalWrite(DCC_ACK_PIN, HIGH);

    delay(10);

    digitalWrite(DCC_ACK_PIN, LOW);
    //  delay(50);

}

void beginDCC() {
#ifdef DEBUG_PRINT   
    Serial.println("initDecoder");
#endif // DEBUG_PRINT

    Aux[AUX1].SetBrigthness(Dcc.getCV(CV_AUX1_BRIGHTNESS));
    Aux[AUX2].SetBrigthness(Dcc.getCV(CV_AUX2_BRIGHTNESS));

    Aux[AUX1].SetAutoOff(Dcc.getCV(CV_AUX1_AUTO_OFF));
    Aux[AUX2].SetAutoOff(Dcc.getCV(CV_AUX2_AUTO_OFF));
    Aux[AUX3].SetAutoOff(Dcc.getCV(CV_AUX3_AUTO_OFF));
    Aux[AUX4].SetAutoOff(Dcc.getCV(CV_AUX4_AUTO_OFF));
    Aux[AUX5].SetAutoOff(Dcc.getCV(CV_AUX5_AUTO_OFF));

    Aux[AUX1].SetFunction(Dcc.getCV(CV_AUX1_DIR), Dcc.getCV(CV_AUX1_MODE), Dcc.getCV(CV_AUX1_TIME_ON), Dcc.getCV(CV_AUX1_TIME_OFF));
    Aux[AUX2].SetFunction(Dcc.getCV(CV_AUX2_DIR), Dcc.getCV(CV_AUX2_MODE), Dcc.getCV(CV_AUX2_TIME_ON), Dcc.getCV(CV_AUX2_TIME_OFF));
    Aux[AUX3].SetFunction(Dcc.getCV(CV_AUX3_DIR), Dcc.getCV(CV_AUX3_MODE), Dcc.getCV(CV_AUX3_TIME_ON), Dcc.getCV(CV_AUX3_TIME_OFF));
    Aux[AUX4].SetFunction(Dcc.getCV(CV_AUX4_DIR), Dcc.getCV(CV_AUX4_MODE), Dcc.getCV(CV_AUX4_TIME_ON), Dcc.getCV(CV_AUX4_TIME_OFF));
    Aux[AUX5].SetFunction(Dcc.getCV(CV_AUX5_DIR), Dcc.getCV(CV_AUX5_MODE), Dcc.getCV(CV_AUX5_TIME_ON), Dcc.getCV(CV_AUX5_TIME_OFF));

    if (Dcc.getCV(CV_AUX1_MODE) == 3) {
        Aux[AUX1].SetAutoOff(Dcc.getCV(CV_AUX1_AUTO_OFF));
    }
    if (Dcc.getCV(CV_AUX2_MODE) == 3) {
        Aux[AUX2].SetAutoOff(Dcc.getCV(CV_AUX2_AUTO_OFF));
    }
    if (Dcc.getCV(CV_AUX3_MODE) == 3) {
        Aux[AUX3].SetAutoOff(Dcc.getCV(CV_AUX3_AUTO_OFF));
    }
    if (Dcc.getCV(CV_AUX4_MODE) == 3) {
        Aux[AUX4].SetAutoOff(Dcc.getCV(CV_AUX4_AUTO_OFF));
    }
    if (Dcc.getCV(CV_AUX5_MODE) == 3) {
        Aux[AUX5].SetAutoOff(Dcc.getCV(CV_AUX5_AUTO_OFF));
    }

    // Read the current CV values for vStart and vHigh
    vStart = Dcc.getCV(CV_VSTART);
    vHigh = Dcc.getCV(CV_VHIGH);

    analogMode = Dcc.getCV(CV_ANALOG_MODE);
    AllwaysOn = Dcc.getCV(CV_ALLWAYS_ON);

    lastAUXState = Dcc.getCV(CV_AUX_State);
    saveAUXState = bool(Dcc.getCV(CV_AUX_Save));
}

void setupDCC() {

#ifdef EEPROM_Clear
    for (int i_ = 0; i_ < EEPROM.length(); i_++) {
        EEPROM.write(i_, 255);
    }

#ifdef DEBUG_PRINT
    Serial.println(F("eeprom resetet"));
#endif

#endif

#ifdef __AVR_ATmega328P__
    Aux[AUX1].SetPinPWM(LED_PIN_FWD); // AUX 1
    Aux[AUX1].off();

    Aux[AUX2].SetPinPWM(LED_PIN_REV); // AUX 2
    Aux[AUX2].off();

    Aux[AUX3].SetPin(LED_PIN_AUX3);
    Aux[AUX3].off();

#if FUNC_DECODER == 1
    Aux[AUX4].SetPin(LED_PIN_AUX4);
    Aux[AUX4].off();

    Aux[AUX5].SetPin(LED_PIN_AUX5);
    Aux[AUX5].off();
#endif // FUNC_DECODER == 1

#elif defined(__AVR_ATtiny85__)
    // This section defines the Arduino ATTiny85 Pins to use 
    Aux[AUX1].SetPinPWM(LED_PIN_FWD); // AUX 1
    Aux[AUX1].off();

    Aux[AUX2].SetPinPWM(LED_PIN_REV); // AUX 2
    Aux[AUX2].off();

    Aux[AUX3].SetPin(LED_PIN_AUX3);
    Aux[AUX3].off();

#if FUNC_DECODER == 1
    Aux[AUX4].SetPin(LED_PIN_AUX4);
    Aux[AUX4].off();
#endif // FUNC_DECODER == 1

#endif 

    // Setup which External Interrupt, the Pin it's associated with that we're using and enable the Pull-Up 
#ifdef digitalPinToInterrupt
    Dcc.pin(DCC_PIN, 1);
#else
    Dcc.pin(0, DCC_PIN, 1);
#endif // digitalPinToInterrupt

    // Call the main DCC Init function to enable the DCC Receiver
    Dcc.init(MAN_ID_DIY, 10, FLAGS_MY_ADDRESS_ONLY | FLAGS_AUTO_FACTORY_DEFAULT, 0);

#ifdef FactoryDefaults
    notifyCVResetFactoryDefault();
#endif // FactoryDefaults

    if (FactoryDefaultCVIndex == 0) {
        beginDCC();
    };

    saveAUXState = bool(Dcc.getCV(CV_AUX_Save));

    if (saveAUXState) {
#ifdef DEBUG_FUNCTIONS
        Serial.print(F("Saved AUX State: "));
        Serial.print(lastAUXState, BIN);

        Serial.println();
#endif
        // Set the status back
        for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
            Aux[i_].newState(BIT_CHECK(lastAUXState, i_));
        }
    }

#ifdef DEBUG_FUNCTIONS
    Serial.println(F("leave setup"));
#endif // DEBUG_FUNCTIONS

}

void loopDCC() {
    // call the NmraDcc.process() method frequently from the Arduino loop() function for correct library operation
    Dcc.process();

    // If we do not receive a DCC signal within a certain time, then we are in analog mode
    if (millis() - lastDCCTime >= currentDCCInterval) {
#ifdef DEBUG_PRINT
        Serial.println(F("Analog mode"));
#endif    
        for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
            Aux[i_].newState(BIT_CHECK(analogMode, pgm_read_byte(&bitmask[i_])));
        }
    }

    // Handle direction and headlight changes
    for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
        Aux[i_].process();
    }

    // Handle resetting CVs back to Factory Defaults
    if (FactoryDefaultCVIndex && Dcc.isSetCVReady()) {
        FactoryDefaultCVIndex--; // Decrement first as initially it is the size of the array 
        Dcc.setCV(FactoryDefaultCVs[FactoryDefaultCVIndex].CV, FactoryDefaultCVs[FactoryDefaultCVIndex].Value);

        // Is this the last Default CV to set? if so re-init zDecoder
        if (FactoryDefaultCVIndex == 0) {
            beginDCC();
        }
    }
}