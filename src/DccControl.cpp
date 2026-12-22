
#include "DccControl.h"
#include "DecoderCoreConfig.h"
#include "ATtiny_DecoderCore.h"

// Include default pin configuration (can be overridden by project PinConfig.h)
#if USE_DEFAULT_CVCONFIG == 0
#include "CVConfig.h"
#endif
#include "CVConfig_Default.h"


#if USE_DEFAULT_PINCONFIG == 0
#include "PinConfig.h"
#endif
#include "PinConfig_Default.h"

#include "LEDControl.h"

#include <NmraDcc.h>
#include <Arduino.h>

NmraDcc  Dcc;
LED Aux[NUM_OUTPUTS];

void SetFuncState(uint8_t Func, uint8_t state);

// Some global state variables

uint8_t lastAUXState = 0;  // Save the State for the Outputs
bool saveAUXState = false;
bool saveAUXStatePending = false;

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
unsigned long lastDCCTime = 0;          // when we last received a DCC signal
uint8_t currentDCCInterval = 100;

// This call-back function is called when a CV Value changes so we can update CVs we're using
void notifyCVChange(uint16_t CV, uint8_t Value) {
#if SOUND_FEATURE == 1
	notifyCVChangeSound(CV, Value);
#endif // SOUND_FEATURE == 1

    switch (CV) {
        // case CV_MANUFACTURER_ID:
        //break;

    case CV_VERSION_ID:
        break;

    case CV_DECODER_CARRIER:
        break;

    case CV_DECODER_UNLOCK:
    case CV_AUX_State:
        break;

    case CV_VSTART:
        vStart = Value;
        break;

    case CV_VHIGH:
        vHigh = Value;
        break;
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

    uint8_t value_ = eeprom_read_byte((uint8_t*)CV);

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

    static bool restoringLockedCV29 = false;
    if (restoringLockedCV29)
        return eeprom_read_byte((uint8_t*)CV);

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
    if (CV == CV_29_CONFIG) {
        uint8_t currentValue = eeprom_read_byte((uint8_t*)CV);
        // NmraDcc updates its CV29 cache before calling notifyCVWrite.
        restoringLockedCV29 = true;
        Dcc.setCV(CV, currentValue);
        restoringLockedCV29 = false;
        return currentValue;
    }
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

    if (Dcc.getCV(CV_29_CONFIG) & CV29_LOCO_DIR)
        Dir = (Dir == DCC_DIR_FWD) ? DCC_DIR_REV : DCC_DIR_FWD;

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

    if (saveAUXState)
        saveAUXStatePending = true;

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

#if SOUND_FEATURE == 1
    SetFuncStateSound(Func, state);
#endif // SOUND_FEATURE == 1

    uint8_t value_ = Dcc.getCV(CV_AUX_FN_ASSIGNMENT_BASE + Func);

    for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
        if (BIT_CHECK(value_, i_)) {
            Aux[i_].newState(state);
        }

    }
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


    Aux[AUX1].SetFunction(Dcc.getCV(CV_AUX1_DIR), Dcc.getCV(CV_AUX1_MODE), Dcc.getCV(CV_AUX1_TIME_ON), Dcc.getCV(CV_AUX1_TIME_OFF));
    Aux[AUX2].SetFunction(Dcc.getCV(CV_AUX2_DIR), Dcc.getCV(CV_AUX2_MODE), Dcc.getCV(CV_AUX2_TIME_ON), Dcc.getCV(CV_AUX2_TIME_OFF));
    

    if (Dcc.getCV(CV_AUX1_MODE) == 3) {
        Aux[AUX1].SetAutoOff(Dcc.getCV(CV_AUX1_AUTO_OFF));
    }
    if (Dcc.getCV(CV_AUX2_MODE) == 3) {
        Aux[AUX2].SetAutoOff(Dcc.getCV(CV_AUX2_AUTO_OFF));
    }


#if NUM_OUTPUTS > 2
    Aux[AUX3].SetAutoOff(Dcc.getCV(CV_AUX3_AUTO_OFF));
    Aux[AUX3].SetFunction(Dcc.getCV(CV_AUX3_DIR), Dcc.getCV(CV_AUX3_MODE), Dcc.getCV(CV_AUX3_TIME_ON), Dcc.getCV(CV_AUX3_TIME_OFF));
    if (Dcc.getCV(CV_AUX3_MODE) == 3) {
        Aux[AUX3].SetAutoOff(Dcc.getCV(CV_AUX3_AUTO_OFF));
    }
#endif

#if NUM_OUTPUTS > 3
    Aux[AUX4].SetAutoOff(Dcc.getCV(CV_AUX4_AUTO_OFF));
    Aux[AUX4].SetFunction(Dcc.getCV(CV_AUX4_DIR), Dcc.getCV(CV_AUX4_MODE), Dcc.getCV(CV_AUX4_TIME_ON), Dcc.getCV(CV_AUX4_TIME_OFF));
    if (Dcc.getCV(CV_AUX4_MODE) == 3) {
        Aux[AUX4].SetAutoOff(Dcc.getCV(CV_AUX4_AUTO_OFF));
    }
#endif

#if NUM_OUTPUTS > 4
    Aux[AUX5].SetAutoOff(Dcc.getCV(CV_AUX5_AUTO_OFF));
    Aux[AUX5].SetFunction(Dcc.getCV(CV_AUX5_DIR), Dcc.getCV(CV_AUX5_MODE), Dcc.getCV(CV_AUX5_TIME_ON), Dcc.getCV(CV_AUX5_TIME_OFF));
    if (Dcc.getCV(CV_AUX5_MODE) == 3) {
        Aux[AUX5].SetAutoOff(Dcc.getCV(CV_AUX5_AUTO_OFF));
    }
#endif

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

#if NUM_OUTPUTS > 2
    Aux[AUX3].SetPin(LED_PIN_AUX3);
    Aux[AUX3].off();
#endif

#if NUM_OUTPUTS > 3
    Aux[AUX4].SetPin(LED_PIN_AUX4);
    Aux[AUX4].off();
#endif

#if NUM_OUTPUTS > 4
    Aux[AUX5].SetPin(LED_PIN_AUX5);
    Aux[AUX5].off();
#endif

#elif defined(__AVR_ATtiny85__)
    // This section defines the Arduino ATTiny85 Pins to use 
    Aux[AUX1].SetPinPWM(LED_PIN_FWD); // AUX 1
    Aux[AUX1].off();

    Aux[AUX2].SetPinPWM(LED_PIN_REV); // AUX 2
    Aux[AUX2].off();

#if NUM_OUTPUTS > 2
    Aux[AUX3].SetPin(LED_PIN_AUX3);
    Aux[AUX3].off();
#endif

#if NUM_OUTPUTS > 3
    Aux[AUX4].SetPin(LED_PIN_AUX4);
    Aux[AUX4].off();
#endif

#endif 

    // Setup which External Interrupt, the Pin it's associated with that we're using and enable the Pull-Up 
#ifdef digitalPinToInterrupt
    Dcc.pin(DCC_PIN, 1);
#else
    Dcc.pin(0, DCC_PIN, 1);
#endif // digitalPinToInterrupt

    // Call the main DCC Init function to enable the DCC Receiver
    Dcc.init(MAN_ID_DIY, DECODER_VERSION, FLAGS_MY_ADDRESS_ONLY | FLAGS_AUTO_FACTORY_DEFAULT, 0);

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
            Aux[i_].newState(BIT_CHECK(analogMode, i_));
        }
    }

    // Handle direction and headlight changes
    for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
        if (BIT_CHECK(AllwaysOn, i_))
            Aux[i_].newState(1);
        Aux[i_].process();
    }

    if (saveAUXStatePending) {
        saveAUXStatePending = false;
        lastAUXState = 0;
        for (uint8_t i_ = 0; i_ < NUM_OUTPUTS; i_++) {
            if (Aux[i_].state())
                lastAUXState |= 1U << i_;
        }
        Dcc.setCV(CV_AUX_State, lastAUXState);
    }

    // Handle resetting CVs back to Factory Defaults
    if (FactoryDefaultCVIndex && Dcc.isSetCVReady()) {
        FactoryDefaultCVIndex--; // Decrement first as initially it is the size of the array 
        Dcc.setCV(pgm_read_word(&FactoryDefaultCVs[FactoryDefaultCVIndex].CV),
                  pgm_read_byte(&FactoryDefaultCVs[FactoryDefaultCVIndex].Value));

        // Is this the last Default CV to set? if so re-init zDecoder
        if (FactoryDefaultCVIndex == 0) {
            beginDCC();
        }
    }
}