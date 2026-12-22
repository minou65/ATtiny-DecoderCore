#include "LEDControl.h"
#include "DecoderCoreConfig.h"

LED::LED() :
	_startTime(0),
	_OnTime(0),
	_OffTime(0),
	_currentInterval(0),
	_pin(0),
	_Brightness(255),
	_flags(0),          // beide Flags (usePWM, State) = false
	_mode(1),
	_DIR_Mode(0),
	_newState(0),
	_lastState(0),
	_newDirection(0),
	_lastDirection(0) {

	pinMode(_pin, OUTPUT);
	off();
}

LED::LED(uint8_t pin) :
	_startTime(0),
	_OnTime(0),
	_OffTime(0),
	_currentInterval(0),
	_pin(pin),
	_Brightness(255),
	_flags(0),          // beide Flags = false
	_mode(1),
	_DIR_Mode(0),
	_newState(0),
	_lastState(0),
	_newDirection(0),
	_lastDirection(0) {

	pinMode(_pin, OUTPUT);
	off();
}

LED::LED(uint8_t pin, uint8_t brightness) :
	_startTime(0),
	_OnTime(0),
	_OffTime(0),
	_currentInterval(0),
	_pin(pin),
	_Brightness(brightness),
	_flags(0),          // beide Flags = false
	_mode(1),
	_DIR_Mode(0),
	_newState(0),
	_lastState(0),
	_newDirection(0),
	_lastDirection(0) {

	pinMode(_pin, OUTPUT);
	off();
}

void LED::process() {

	if (_lastDirection != _newDirection) {
		_lastDirection = _newDirection;
	}

	if (_lastState != _newState) {
		_lastState = _newState;
		_startTime = 0;
		_flags &= ~0x02; // State bit löschen
	}

	switch (_mode) {

	case 1:	// On / Off
		// DIR_BIT_REV
		if ((_lastDirection == _DIR_Mode) && (state())) {
			off();
		}
		// DIR_BIT_FWD
		else if ((_lastDirection != _DIR_Mode) && (state())) {
			on();
		}
		// DIR_BIT_BOTH
		else if ((_DIR_Mode == DIR_BIT_BOTH) && (state())) {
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
		if (!((_lastDirection != _DIR_Mode) || (_DIR_Mode == DIR_BIT_BOTH))) {
			off();
			return;
		}

		// if time to do something, do it
		if (millis() - _startTime >= _currentInterval) {
			if (!(_flags & 0x02)) {
				on();
				_currentInterval = _OnTime;
			}
			else {
				off();
				_currentInterval = _OffTime;
			}
			_flags ^= 0x02;
		} // end of if

		break;

	case 3:
		// DIR_BIT_REV
		if ((_lastDirection == _DIR_Mode) && (state())) {
			// off();
		}
		// DIR_BIT_FWD
		else if ((_lastDirection != _DIR_Mode) && (state())) {
			if (!(_flags & 0x02)) {
				on();
				_flags |= 0x02;  // _State = 1;
			}

		}
		// DIR_BIT_BOTH
		else if ((_DIR_Mode == DIR_BIT_BOTH) && (state())) {
			if (!(_flags & 0x02)) {
				on();
				_flags |= 0x02;  // _State = 1;
			}
		}
		// off
		else if (!(state())) {
			// off();
		}

		// disable if time
		if (_currentInterval > 0 && millis() - _startTime >= _currentInterval) {
			off();
		}
		break;

	default:
		_mode = 1;

	}

}

void LED::on() {
	_startTime = millis();

	if (_flags & 0x01) { // usePWM bit prüfen
		analogWrite(_pin, _Brightness);
	}
	else {
		digitalWrite(_pin, HIGH);
	}
}

void LED::off() {
	_startTime = millis();
	digitalWrite(_pin, LOW);
}

void LED::newState(uint8_t state) {
	_newState = state;
}

void LED::newDirection(uint8_t dir) {
	_newDirection = dir;
}

bool LED::state() {
	return _lastState == 1;
}

void LED::SetPin(uint8_t pin) {
	_pin = pin;
	pinMode(_pin, OUTPUT);
	digitalWrite(_pin, _lastState);
}

void LED::SetPinPWM(uint8_t pin) {
	_flags |= 0x01; // usePWM bit setzen
	SetPin(pin);
}

void LED::SetBrigthness(uint8_t brightness) {
	if (brightness == 0)
		brightness = 1;

	_Brightness = brightness;
}

void LED::SetAutoOff(uint8_t delay) {
	_currentInterval = delay * 10;
}

void LED::SetFunction(uint8_t dir, uint8_t mode, uint8_t on, uint8_t off) {
	_DIR_Mode = dir - 1;

	uint16_t onTime_ = (uint16_t)on * 10;
	_OnTime = (onTime_ < on) ? 65535 : onTime_;

	uint16_t offTime_ = (uint16_t)off * 10;
	_OffTime = (offTime_ < off) ? 65535 : offTime_;
	_mode = mode;
}