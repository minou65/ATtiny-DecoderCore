// LEDControll.h

#ifndef _LEDCONTROL_h
#define _LEDCONTROL_h

#include <Arduino.h>

#define DIR_BIT_FWD	0
#define DIR_BIT_REV	1
#define DIR_BIT_BOTH 2


class LED {
protected:

    unsigned long m_startTime;      // when we last changed state
    uint16_t m_OnTime;
    uint16_t m_OffTime;
    uint16_t m_currentInterval;     // time till we change state

    uint8_t m_pin;
    uint8_t m_Brightness;

    // Bit-Packing: 8 bools/flags in 1 byte
    uint8_t m_flags;                  // bit 0: usePWM, bit 1: State, bit 2-7: reserved

    uint8_t m_mode : 2;               // 0-3 (nur 3 Modi verwendet)
    uint8_t m_DIR_Mode : 2;           // 0-2 (FWD/REV/BOTH)
    uint8_t m_newState : 1;           // 0-1 (boolean)
    uint8_t m_lastState : 1;          // 0-1 (boolean)
    uint8_t m_newDirection : 2;       // 0-2
	uint8_t m_lastDirection : 2;      // 0-2

public:
    LED();
    LED(uint8_t Pin_);
    LED(uint8_t Pin_, uint8_t Brightness_);

    virtual void process();
    void on();
    void off();

    void newState(uint8_t State_);

    void newDirection(uint8_t DIR_);
    bool state();

    void SetPin(uint8_t Pin_);
    void SetPinPWM(uint8_t Pin_);
    void SetBrigthness(uint8_t Brightness_);
    void SetAutoOff(uint8_t Delay_);
    void SetFunction(uint8_t DIR_, uint8_t Mode_, uint8_t On_, uint8_t Off_);

    inline bool getUsePWM() const { return m_flags & 0x01; }
    inline void setUsePWM(bool val) { m_flags = val ? (m_flags | 0x01) : (m_flags & ~0x01); }
    inline bool getState() const { return m_flags & 0x02; }
    inline void setState(bool val) { m_flags = val ? (m_flags | 0x02) : (m_flags & ~0x02); }


};

#endif

