// 
// 
// 

#include "DecoderCoreConfig.h"
#include "CVConfig_Default.h"

#include <NmraDcc.h>
#include <arduino.h>

#if USE_DEFAULT_CVCONFIG==1

// Default CV Values Table
const CVPair FactoryDefaultCVs[] PROGMEM = {
    // The CV Below defines the Short DCC Address
    {CV_MULTIFUNCTION_PRIMARY_ADDRESS, DEFAULT_DECODER_ADDRESS},

    { CV_VERSION_ID, DECODER_VERSION },		// Version
    { CV_MANUFACTURER_ID, 13 },            // Public and DIY decoders

    // These two CVs define the Long DCC Address
    {CV_MULTIFUNCTION_EXTENDED_ADDRESS_MSB, 0},
    {CV_MULTIFUNCTION_EXTENDED_ADDRESS_LSB, DEFAULT_DECODER_ADDRESS},

    // ONLY uncomment 1 CV_29_CONFIG line below as approprate
    //  {CV_29_CONFIG,                                      0}, // Short Address 14 Speed Steps
    {CV_29_CONFIG,                       CV29_F0_LOCATION}, // Short Address 28/128 Speed Steps
    //  {CV_29_CONFIG, CV29_EXT_ADDRESSING | CV29_F0_LOCATION}, // Long  Address 28/128 Speed Steps  

};


const uint8_t FactoryDefaultCVsCount = sizeof(FactoryDefaultCVs) / sizeof(CVPair);

#endif// Default CV Values Table
