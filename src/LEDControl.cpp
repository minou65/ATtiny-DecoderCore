#include "LEDControl.h"

LED::LED() :
	m_startTime(0),
	m_OnTime(0),
	m_OffTime(0),
	m_currentInterval(0),
	m_pin(0),
	m_Brightness(255),
	m_flags(0),          // beide Flags (usePWM, State) = false
	m_mode(1),
	m_DIR_Mode(0),
	m_newState(0),
	m_lastState(0),
	m_newDirection(0),
	m_lastDirection(0) {

	pinMode(m_pin, OUTPUT);
	off();
}

LED::LED(uint8_t Pin_) :
	m_startTime(0),
	m_OnTime(0),
	m_OffTime(0),
	m_currentInterval(0),
	m_pin(Pin_),
	m_Brightness(255),
	m_flags(0),          // beide Flags = false
	m_mode(1),
	m_DIR_Mode(0),
	m_newState(0),
	m_lastState(0),
	m_newDirection(0),
	m_lastDirection(0) {

	pinMode(m_pin, OUTPUT);
	off();
}

LED::LED(uint8_t Pin_, uint8_t Brightness_) :
	m_startTime(0),
	m_OnTime(0),
	m_OffTime(0),
	m_currentInterval(0),
	m_pin(Pin_),
	m_Brightness(Brightness_),
	m_flags(0),          // beide Flags = false
	m_mode(1),
	m_DIR_Mode(0),
	m_newState(0),
	m_lastState(0),
	m_newDirection(0),
	m_lastDirection(0) {

	pinMode(m_pin, OUTPUT);
	off();
}

void LED::process() {

	if (m_lastDirection != m_newDirection) {
		m_lastDirection = m_newDirection;
	}

	if (m_lastState != m_newState) {
		m_lastState = m_newState;
		m_startTime = 0;
		m_flags &= ~0x02; // State bit löschen
	}

	switch (m_mode) {

	case 1:	// On / Off
		// DIR_BIT_REV
		if ((m_lastDirection == m_DIR_Mode) && (state())) {
			off();
		}
		// DIR_BIT_FWD
		else if ((m_lastDirection != m_DIR_Mode) && (state())) {
			on();
		}
		// DIR_BIT_BOTH
		else if ((m_DIR_Mode == DIR_BIT_BOTH) && (state())) {
			on();
		}
		// off
		else if (!(state())) {
			off();
		}
		break;

	case 2: // blinker
		// do nothing if not enabled
		if (!(state())) {
			off();
			return;
		}

		// do nothing if wrong direction
		if (!((m_lastDirection == m_DIR_Mode) || (m_DIR_Mode == DIR_BIT_BOTH))) {
			off();
			return;
		}


		// if time to do something, do it
		if (millis() - m_startTime >= m_currentInterval) {
			if (!(m_flags & 0x02)) {
				on();
				m_currentInterval = m_OnTime;
			}
			else {
				off();
				m_currentInterval = m_OffTime;
			}
			m_flags ^= 0x02;
		} // end of if


		break;

	case 3:
		// DIR_BIT_REV
		if ((m_lastDirection == m_DIR_Mode) && (state())) {
			// off();
		}
		// DIR_BIT_FWD
		else if ((m_lastDirection != m_DIR_Mode) && (state())) {
			if (!(m_flags & 0x02)) {
				on();
				m_flags |= 0x02;  // m_State = 1;
			}

		}
		// DIR_BIT_BOTH
		else if ((m_DIR_Mode == DIR_BIT_BOTH) && (state())) {
			if (!(m_flags & 0x02)) {
				on();
				m_flags |= 0x02;  // m_State = 1;
			}
		}
		// off
		else if (!(state())) {
			// off();
		}

		// disable if time
		if (millis() - m_startTime >= m_currentInterval) {
			off();
		}
		break;

	default:
		m_mode = 1;

	}

}

void LED::on() {
	m_startTime = millis();

	if (m_flags & 0x01) { // usePWM bit prüfen
		analogWrite(m_pin, m_Brightness);
	}
	else {
		digitalWrite(m_pin, HIGH);
	}
}

void LED::off() {
	m_startTime = millis();
	digitalWrite(m_pin, LOW);
}

void LED::newState(uint8_t State_) {
	m_newState = State_;
}

void LED::newDirection(uint8_t DIR_) {
	m_newDirection = DIR_;
}

bool LED::state() {
	return m_lastState == 1;
}

void LED::SetPin(uint8_t Pin_) {
	m_pin = Pin_;
	pinMode(m_pin, OUTPUT);
	digitalWrite(m_pin, m_lastState);
}

void LED::SetPinPWM(uint8_t Pin_) {
	m_flags |= 0x01; // usePWM bit setzen
	SetPin(Pin_);
}

void LED::SetBrigthness(uint8_t Brightness_) {
	if (Brightness_ == 0)
		Brightness_ = 1;

	m_Brightness = Brightness_;
}

void LED::SetAutoOff(uint8_t Delay_) {
	m_currentInterval = Delay_ * 10;
}

void LED::SetFunction(uint8_t DIR_, uint8_t Mode_, uint8_t On_, uint8_t Off_) {
	m_DIR_Mode = DIR_ - 1;

	uint16_t onTime_ = (uint16_t)On_ * 10;
	m_OnTime = (onTime_ < On_) ? 65535 : onTime_;

	uint16_t offTime_ = (uint16_t)Off_ * 10;
	m_OffTime = (offTime_ < Off_) ? 65535 : offTime_;
	m_mode = Mode_;
}

