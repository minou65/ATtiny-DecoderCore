// LEDControll.h

#ifndef _LEDCONTROL_h
#define _LEDCONTROL_h

#include "DecoderCoreConfig.h"
#include <Arduino.h>

#define DIR_BIT_FWD	0
#define DIR_BIT_REV	1
#define DIR_BIT_BOTH 2


class LED {
protected:

    unsigned long _startTime;      // when we last changed state
    uint16_t _OnTime;
    uint16_t _OffTime;
    uint16_t _currentInterval;     // time till we change state

    uint8_t _pin;
    uint8_t _Brightness;

    // Bit-Packing: 8 bools/flags in 1 byte
    uint8_t _flags;                  // bit 0: usePWM, bit 1: State, bit 2-7: reserved

    uint8_t _mode : 2;               // 0-3 (nur 3 Modi verwendet)
    uint8_t _DIR_Mode : 2;           // 0-2 (FWD/REV/BOTH)
    uint8_t _newState : 1;           // 0-1 (boolean)
    uint8_t _lastState : 1;          // 0-1 (boolean)
    uint8_t _newDirection : 2;       // 0-2
    uint8_t _lastDirection : 2;      // 0-2

public:
    LED();
    LED(uint8_t pin);
    LED(uint8_t pin, uint8_t brightness);

    virtual void process();
    void on();
    void off();

    void newState(uint8_t state);
    void newDirection(uint8_t dir);
    bool state();

    void SetPin(uint8_t pin);
    void SetPinPWM(uint8_t pin);
    void SetBrigthness(uint8_t brightness);
    void SetAutoOff(uint8_t delay);
    void SetFunction(uint8_t dir, uint8_t mode, uint8_t on, uint8_t off);

    inline bool getUsePWM() const { return _flags & 0x01; }
    inline void setUsePWM(bool val) { _flags = val ? (_flags | 0x01) : (_flags & ~0x01); }
    inline bool getState() const { return _flags & 0x02; }
    inline void setState(bool val) { _flags = val ? (_flags | 0x02) : (_flags & ~0x02); }
};

#endif

