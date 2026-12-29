//
// Copyright (c) Dmitry Akulov. All rights reserved.
//
// Repository info:     https://github.com/pink0D/M5Bluepad
// Contact information: pink0D.github@gmail.com
//
// Licensed under the MIT license. See LICENSE file in the project root for details.
//

#pragma once

#include <Arduino.h>
#include <esp32-hal-rmt.h>

#include "BluepadHub.h"

namespace bluepadhub {

  class NeoPixelStatusIndicator : public StatusIndicator {
    public:

      NeoPixelStatusIndicator() = default;

      virtual void begin(int16_t pin, bool setBluepadHubStatusIndicator = true);
      virtual void clear();

      virtual void showStatusPattern();
      virtual void showEventPattern();

      void setBrightness(uint8_t _ledBrightness);

    private:
      void setLedColor(unsigned long color);
      void setLedColor(uint8_t r, uint8_t g, uint8_t b);

      void encodeByte(uint8_t val, int& index);

      uint8_t ledBrightness = 255;

      rmt_obj_t* rmt_send = NULL;
      rmt_data_t led_data[24]; // 24 bits for 1 LED
};  
  
}
