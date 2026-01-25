// PinConfig_Default.h
// Default Pin Configuration for ATtiny DecoderCore
// Can be overridden by project-specific PinConfig.h

#ifndef _PINCONFIG_DEFAULT_h
#define _PINCONFIG_DEFAULT_h

#ifndef DCC_PIN
#define DCC_PIN         2 
#endif

#ifndef DCC_PIN_INT
#define DCC_PIN_INT     PCINT2   // Interrupt number of the pin
#endif

#ifndef LED_PIN_FWD
#define LED_PIN_FWD     -1   // AUX 1
#endif

#ifndef LED_PIN_REV
#define LED_PIN_REV     -1   // AUX 2
#endif

#ifndef LED_PIN_AUX3
#define LED_PIN_AUX3    -1   // AUX 3
#endif

#ifndef LED_PIN_AUX4
#define LED_PIN_AUX4	-1	// AUX 4
#endif

#ifndef DCC_ACK_PIN
#define DCC_ACK_PIN     LED_PIN_FWD
#endif

#ifndef NUM_OUTPUTS
#define NUM_OUTPUTS		0
#endif

#endif // _PINCONFIG_DEFAULT_h