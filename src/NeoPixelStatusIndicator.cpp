//
// Copyright (c) Dmitry Akulov. All rights reserved.
//
// Repository info:     https://github.com/pink0D/M5Bluepad
// Contact information: pink0D.github@gmail.com
//
// Licensed under the MIT license. See LICENSE file in the project root for details.
//

#include "NeoPixelStatusIndicator.h"
#include "BluepadHub.h"

namespace bluepadhub {

  void NeoPixelStatusIndicator::begin(int16_t pin, bool setBluepadHubStatusIndicator) {

    rmt_send = rmtInit(pin, RMT_TX_MODE, RMT_MEM_64);
    rmtSetTick(rmt_send, 100); // 1 tick = 100ns

    StatusIndicator::begin(setBluepadHubStatusIndicator);
  }

  void NeoPixelStatusIndicator::setBrightness(uint8_t _ledBrightness) {
    ledBrightness = _ledBrightness;
  }

  void NeoPixelStatusIndicator::clear() {
    setLedColor(0);
  }

  void NeoPixelStatusIndicator::encodeByte(uint8_t val, int& index) {
    for (int bit = 7; bit >= 0; bit--) {
      if (val & (1 << bit)) {
        led_data[index].level0 = 1;
        led_data[index].duration0 = 8; // 800ns HIGH
        led_data[index].level1 = 0;
        led_data[index].duration1 = 5; // 500ns LOW
      } else {
        led_data[index].level0 = 1;
        led_data[index].duration0 = 4; // 400ns HIGH
        led_data[index].level1 = 0;
        led_data[index].duration1 = 8; // 800ns LOW
      }
      index++;
    }
  }

  void NeoPixelStatusIndicator::setLedColor(unsigned long color) {

    uint8_t r = (color >> 16) & 0xFF;
    uint8_t g = (color >> 8)  & 0xFF;
    uint8_t b = color & 0xFF;

    setLedColor(r, g, b);
  }

  void NeoPixelStatusIndicator::setLedColor(uint8_t r, uint8_t g, uint8_t b) {  
      
    if (statusPattern == StatusPattern::PowerOff) {
      r = g = b = 0;
    }

    uint8_t scaledR = (r * ledBrightness) / 255;
    uint8_t scaledG = (g * ledBrightness) / 255;
    uint8_t scaledB = (b * ledBrightness) / 255;    

    int idx = 0;
    encodeByte(scaledG, idx); // Green first
    encodeByte(scaledR, idx); // Red second
    encodeByte(scaledB, idx); // Blue third

    rmtWriteBlocking(rmt_send, led_data, 24);
    delayMicroseconds(60); // Latch signal
  }

  void NeoPixelStatusIndicator::showStatusPattern() {

    if (statusPattern == StatusPattern::PowerOff) {
      setLedColor(0);  
      patternDelayMillis(100);
    }

    if (statusPattern == StatusPattern::Idle) {
      setLedColor(0x00FF00);  
      patternDelayMillis(100);
    }

    if (statusPattern == StatusPattern::Charging) {
      for (int i=0; i<255; i+=25) {
        setLedColor(i << 8);  
        vTaskDelayMillis(100);  
      }
      patternDelayMillis(500);
    }
    
    if (statusPattern == StatusPattern::Error) {
      setLedColor(0xFF0000);  
      vTaskDelayMillis(500);
      setLedColor(0);  
      patternDelayMillis(500);   
    }

    if (statusPattern == StatusPattern::Warning) {
      setLedColor(0xFFA500);  
      vTaskDelayMillis(500);
      setLedColor(0);  
      patternDelayMillis(500);   
    }

    if (statusPattern == StatusPattern::Pairing) {
      setLedColor(0x0000FF);  
      vTaskDelayMillis(500);
      setLedColor(0);  
      patternDelayMillis(500);   
    }

    if (statusPattern == StatusPattern::Connected) {
      setLedColor(0x0000FF);  
      patternDelayMillis(100);
    }
  }

  void NeoPixelStatusIndicator::showEventPattern() {

    if (eventPattern == EventPattern::Reset) {
      for (int i=0; i<5; i++) {
        setLedColor(0xFFFFFF);  
        vTaskDelayMillis(250);
        setLedColor(0);  
        vTaskDelayMillis(250);
      }
    }

    if (eventPattern == EventPattern::Select) {
      setLedColor(0xFFFFFF);  
      vTaskDelayMillis(250);
      setLedColor(0);  
      vTaskDelayMillis(250);
    }

    if (eventPattern == EventPattern::Success) {
      for (int i=0; i<3; i++) {
        setLedColor(0x00FF00);  
        vTaskDelayMillis(250);
        setLedColor(0);  
        vTaskDelayMillis(250);
      }
    }

    if (eventPattern == EventPattern::Error) {
      for (int i=0; i<3; i++) {
        setLedColor(0xFF0000);  
        vTaskDelayMillis(250);
        setLedColor(0);  
        vTaskDelayMillis(250);
      }
    }

    if (eventPattern == EventPattern::Warning) {
      for (int i=0; i<3; i++) {
        setLedColor(0xFFA500);  
        vTaskDelayMillis(250);
        setLedColor(0);  
        vTaskDelayMillis(250);
      }
    }

    if (eventPattern == EventPattern::Info) {
      for (int i=0; i<3; i++) {
        setLedColor(0xCC33FF);  
        vTaskDelayMillis(250);
        setLedColor(0);  
        vTaskDelayMillis(250);
      }
    }

    if (eventPattern == EventPattern::WiFi_STA) {
      for (int i=0; i<2; i++) {
        setLedColor(0xCC33FF);  
        vTaskDelayMillis(200);
        setLedColor(0);  
        vTaskDelayMillis(200);
      }
      setLedColor(0x0000FF);  
      vTaskDelayMillis(200);
      setLedColor(0);  
      vTaskDelayMillis(200);
    }

    if (eventPattern == EventPattern::WiFi_AP) {
      for (int i=0; i<2; i++) {
        setLedColor(0xCC33FF);  
        vTaskDelayMillis(200);
        setLedColor(0);  
        vTaskDelayMillis(200);
      }
      setLedColor(0x00FF00);  
      vTaskDelayMillis(200);
      setLedColor(0);  
      vTaskDelayMillis(200);
    }

  }

}