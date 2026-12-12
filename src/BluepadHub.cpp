//
// Copyright (c) Dmitry Akulov. All rights reserved.
//
// Repository info:     https://github.com/pink0D/M5Bluepad
// Contact information: pink0D.github@gmail.com
//
// Licensed under the MIT license. See LICENSE file in the project root for details.
//

#include "BluepadHub.h"

#include <esp_timer.h>
#include <esp_mac.h>

// global instance
bluepadhub::BluepadHub BluepadHub;


namespace bluepadhub {

  void BluepadHub::setProfile(Profile* _profile) {
    if (profile != nullptr) {
      Serial.println("WARNING: profile was already set");
    }
    if (_profile != nullptr) {
      profile = _profile;
      Serial.println("BluepadHub profile updated");
    }
  }

  void BluepadHub::setDeepSleep(DeepSleep* _deepSleep) {
    deepSleep = _deepSleep;
    if (_deepSleep != nullptr) {
      Serial.println("BluepadHub deep sleep updated");
    }
  }
  
  void BluepadHub::begin() {

    Serial.begin(115200);

    uint8_t wifi_mac[6];
    esp_read_mac(wifi_mac, ESP_MAC_WIFI_STA);

    char str_mac[32];
    sprintf(str_mac, "%02X:%02X:%02X:%02X:%02X:%02X", wifi_mac[0], wifi_mac[1], wifi_mac[2], 
                                                      wifi_mac[3], wifi_mac[4], wifi_mac[5]);    

    Serial.print("WiFi MAC: ");
    Serial.println(str_mac);

    if (profile == nullptr) {
      Serial.println("WARNING: Profile was not set");
      profile = new Profile(false);
    }

    profile->beforeSetup();

    profile->setup();

    if (statusIndicator == nullptr) {
      Serial.println("WARNING: StatusIndicator was not set");
      statusIndicator = new StatusIndicator();
    }

    time_idle_wait = profile->idleTimeout * 1000;
   
    BP32.setup([](BluepadController* ctl) { ::BluepadHub.onConnectedController(ctl); },
               [](BluepadController* ctl) { ::BluepadHub.onDisconnectedController(ctl); });

    BP32.enableVirtualDevice(false);

    auto initialStatusPattern = StatusIndicator::StatusPattern::Idle;

    if (profile->forgetBluetoothDevices) {
      BP32.forgetBluetoothKeys();
      BP32.enableNewBluetoothConnections(true);
      initialStatusPattern = StatusIndicator::StatusPattern::Pairing;
    } else {
      BP32.enableNewBluetoothConnections(false); // pairing disabled by default
    }

    statusIndicator->setStatusPattern(initialStatusPattern);

    Serial.println("BluepadHub::begin completed");

    profile->afterSetup();
    profile->failsafe();

    if (profile->enablePairingAfterStartup) {
      enablePairing();
    }
  };

  void BluepadHub::update() {
    vTaskDelay(1);

    // always update Bluepad32 data
    bool controllerUpdated = BP32.update();

    long time_now = esp_timer_get_time();

    // stop motors if controller is not sending updates (possible out of range) and controllerTimeout is enabled
    if ( (time_controller_update > 0) && (profile->controllerTimeout > 0) && (time_now > time_controller_update + profile->controllerTimeout*1000) ) {
      Serial.println("Controller timeout");
      time_controller_update = 0;
      
      profile->failsafe();
    }

    // idle timeout 
    if (time_now > time_idle_wait) {

      if (!idle_timeout_handled) {

        Serial.println("Idle timeout");

        if (profile->controllerAutoDisconnect)
          disconnectController();

        profile->idleTimer();
         
        idle_timeout_handled = true;
      }

    }

    // check low battery state
    bool lowBattery = profile->isLowBatteryState();

    // check fault state
    if (profile->isFaultState()) {
      time_fault_wait = time_now + profile->faultTimeout * 1000;
    }

    if (time_now < time_fault_wait) {  

      profile->failsafe();
      statusIndicator->setErrorStatus();       
      return; // no controller processing in fault state

    } else {
      statusIndicator->clearErrorStatus();
    }

    if (lowBattery) {
      
      profile->failsafe();
      statusIndicator->setWarningStatus();  
      OutputFilter::resetIdleState(); // reset idle state so timeout can be triggered later
      
      return; // no controller processing in low battery mode

    } else {
      statusIndicator->clearWarningStatus();
    }

    // process controller input and update output
    if (controllerUpdated)
    {
      if (bp32Controller && bp32Controller->isConnected() && bp32Controller->hasData()) {
        if (bp32Controller->isGamepad()) {

          OutputFilter::resetIdleState();

          profile->processBluepadController(bp32Controller); 
          profile->afterProcessBluepadController();

          time_controller_update = time_now; 

          // reset idle timeout if any outputs where updated
          if (!OutputFilter::isIdleState()) {
            time_idle_wait = time_now + profile->idleTimeout * 1000;
            idle_timeout_handled = false;
          }

        }
        else {
          Serial.println("BP32: disconecting controller since it is not a gamepad");
          disconnectController();
        }
      }
    } else {
      // vTaskDelay(100);
    }

    // XBox controllers might not send updates continiously, 
    // profile->update() is called even if there was no data from controller
    profile->update();

  }

  void BluepadHub::onConnectedController(BluepadController* ctl) {

    if (bp32Controller == nullptr) {

      ControllerProperties properties = ctl->getProperties();
      Serial.printf("BP32: controller connected: %s, VID=0x%04x, PID=0x%04x\n", ctl->getModelName().c_str(), properties.vendor_id, properties.product_id);
      
      bp32Controller = ctl;
      time_idle_wait = esp_timer_get_time() + profile->idleTimeout * 1000;
      idle_timeout_handled = false;
      
      BP32.enableNewBluetoothConnections(false); // exit pairing mode after connection

      String model = ctl->getModelName();
      model.toLowerCase();

      // disable controller timeouts for XBox Controllers
      if (model.indexOf("xbox") > -1)
        profile->controllerTimeout = 0;
      
      statusIndicator->setStatusPattern(StatusIndicator::StatusPattern::Connected);

    } else {
      Serial.println("BP32: refusing new connection since another controller is already connected");
      ctl->disconnect();
    }
  }

  void BluepadHub::onDisconnectedController(BluepadController* ctl) {
      if (bp32Controller == ctl) {
          Serial.println("BP32: Controller disconnected");
          bp32Controller = nullptr;
      } else {
          Serial.println("BP32: Unknown controller disconnected");
      }

      profile->failsafe();
      statusIndicator->setStatusPattern(StatusIndicator::StatusPattern::Idle);

      if (profile->rebootAfterControllerDisconnect) {
        esp_restart();
      }
  }

  void BluepadHub::disconnectController() {
    if (bp32Controller != nullptr) {
      
      bp32Controller->disconnect();
      bp32Controller = nullptr;
      Serial.println("BP32: Controller disconnected");

      statusIndicator->setStatusPattern(StatusIndicator::StatusPattern::Idle);

      vTaskDelayMillis(100); // delay to ensure BT communication is completed before power off

      profile->failsafe();

      if (profile->rebootAfterControllerDisconnect) {
        esp_restart();
      }
    }
  }

  bool BluepadHub::isControllerConnected() {
    
    return bp32Controller != nullptr;
  }

  void BluepadHub::enablePairing() {
    Serial.println("BluepadHub::enablePairing");

    BP32.enableNewBluetoothConnections(true);
    
    statusIndicator->setStatusPattern(StatusIndicator::StatusPattern::Pairing);
  }

  void BluepadHub::resetPairing() {
    Serial.println("BluepadHub::resetPairing");

    disconnectController();
    BP32.forgetBluetoothKeys();

    statusIndicator->setEventPattern(StatusIndicator::EventPattern::Reset);
  }

  void BluepadHub::startDeepSleep() {

    if (isDeepSleepEnabled()) {   

      statusIndicator->setPowerOffStatus();
      statusIndicator->stop();
      disconnectController();  
      profile->failsafe();  
        
      vTaskDelayMillis(100);
      deepSleep->startDeepSleep();    
    } else {
      Serial.println("WARNING: deep sleep was not initialized");
    }
  }  
}

      