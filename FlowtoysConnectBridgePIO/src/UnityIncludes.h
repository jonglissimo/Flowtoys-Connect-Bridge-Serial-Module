#pragma once

// Unity build (as in BLIP): every header is included here in dependency
// order, and UnityIncludes.cpp includes every implementation file, so the
// whole firmware is a single translation unit. Components are compiled in or
// out with the USE_xxx flags from configs/components.ini.

#include <Arduino.h>
#include <vector>
#include <functional>
#include <Preferences.h>
#include <SPI.h>
#include <esp_sleep.h>

#ifdef USE_WIFI
#include <WiFi.h>
#include <WiFiUdp.h>
#endif

#ifdef USE_OSC
#ifndef USE_WIFI
#error "USE_OSC needs USE_WIFI"
#endif
#include <ESPmDNS.h>
#include <OSCMessage.h>
#endif

#ifdef USE_ARTNET
#ifndef USE_WIFI
#error "USE_ARTNET needs USE_WIFI"
#endif
#endif

#ifdef USE_BLE
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#endif

#ifdef USE_STATUS_LEDS
#include <FastLED.h>
#endif

#include "nRF24L01.h"
#include "RF24.h"

// Common
#include "Common/Helpers.h"
#include "Common/var.h"
#include "Common/Parameter.h"
#include "Common/Settings.h"
#include "Common/StringHelpers.h"

// Component base
#include "Component/Component.h"

// Components
#include "Component/components/settings/SettingsComponent.h"

#ifdef USE_SERIAL
#include "Component/components/communication/serial/SerialComponent.h"
#endif
#ifdef USE_OSC
#include "Component/components/communication/osc/OSCComponent.h"
#endif
#ifdef USE_BLE
#include "Component/components/communication/ble/BLEComponent.h"
#endif
#include "Component/components/communication/CommunicationComponent.h"

#ifdef USE_WIFI
#include "Component/components/wifi/WifiComponent.h"
#endif

#include "Component/components/flowtoys/SyncPacket.h"
#include "Component/components/flowtoys/GroupComponent.h"
#include "Component/components/flowtoys/RadioComponent.h"
#include "Component/components/flowtoys/SyncComponent.h"
#include "Component/components/flowtoys/FlowtoysComponent.h"

#ifdef USE_ARTNET
#include "Component/components/artnet/ArtNetComponent.h"
#endif
#ifdef USE_BUTTONS
#include "Component/components/io/buttons/ButtonsComponent.h"
#endif
#ifdef USE_STATUS_LEDS
#include "Component/components/statusleds/StatusLedsComponent.h"
#endif

#include "RootComponent.h"
