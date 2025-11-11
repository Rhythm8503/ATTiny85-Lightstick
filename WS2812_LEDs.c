/******************************************************************
                      || WS2812B Libraries||
******************************************************************/

#include "WS2812.h"

/******************************************************************
                        ||WS2812 LED Init||
******************************************************************/

void init_WS2812B() {
  strip.begin();           // INITIALIZE NeoPixel strip object (REQUIRED)
  strip.show();            // Turn OFF all pixels ASAP
  strip.setBrightness(LED_Brightness);
}

/******************************************************************
                      ||WS2812 LED Colors||
******************************************************************/

void ColorCycle(uint8_t Color, uint8_t Brightness) {


}

void AnimationSelection(uint8_t Song, uint8_t Brightness) {

}


