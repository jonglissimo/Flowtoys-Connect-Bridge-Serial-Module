#pragma once

// Device identity and persistent settings.
//   settings.deviceName <name>     name used for the hotspot, BLE and "info"
//   settings.factoryReset          clear every saved setting and restart
class SettingsComponent : public Component
{
public:
    DeclareSingleton(SettingsComponent);

    SettingsComponent() : Component("settings") { instance = this; }

    String deviceName;

    void setupInternal() override;
    bool handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs) override;

    static String getDeviceID();
};
