// Single translation unit, see UnityIncludes.h.
// platformio: build_src_filter = +<UnityIncludes.cpp>

#include "UnityIncludes.h"

#include "Common/Parameter.cpp"
#include "Common/Settings.cpp"
#include "Common/StringHelpers.cpp"

#include "Component/Component.cpp"

#include "Component/components/settings/SettingsComponent.cpp"

#ifdef USE_SERIAL
#include "Component/components/communication/serial/SerialComponent.cpp"
#endif
#ifdef USE_OSC
#include "Component/components/communication/osc/OSCComponent.cpp"
#endif
#ifdef USE_BLE
#include "Component/components/communication/ble/BLEComponent.cpp"
#endif
#include "Component/components/communication/CommunicationComponent.cpp"

#ifdef USE_WIFI
#include "Component/components/wifi/WifiComponent.cpp"
#endif

#include "Component/components/flowtoys/GroupComponent.cpp"
#include "Component/components/flowtoys/RadioComponent.cpp"
#include "Component/components/flowtoys/SyncComponent.cpp"
#include "Component/components/flowtoys/FlowtoysComponent.cpp"

#ifdef USE_ARTNET
#include "Component/components/artnet/ArtNetComponent.cpp"
#endif
#ifdef USE_BUTTONS
#include "Component/components/io/buttons/ButtonsComponent.cpp"
#endif
#ifdef USE_STATUS_LEDS
#include "Component/components/statusleds/StatusLedsComponent.cpp"
#endif

#include "RootComponent.cpp"
#include "main.cpp"
