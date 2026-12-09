#pragma once

// Top of the component tree. Owns every top-level component, finds the target
// of incoming commands by path and handles the device-level commands:
//   info       -> "info <deviceName>,<version>,<board>,<deviceID>"
//   restart    sleep
class RootComponent : public Component
{
public:
    DeclareSingleton(RootComponent);

    RootComponent() : Component("root") { instance = this; }

    SettingsComponent settings;
    CommunicationComponent comm;
#ifdef USE_WIFI
    WifiComponent wifi;
#endif
    FlowtoysComponent flowtoys;
#ifdef USE_ARTNET
    ArtNetComponent artnet;
#endif
#ifdef USE_BUTTONS
    ButtonsComponent buttons;
#endif
#ifdef USE_STATUS_LEDS
    StatusLedsComponent leds;
#endif

    std::vector<Component *> allComponents;

    void setupInternal() override;
    bool initInternal() override;
    bool handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs) override;

    static void registerComponent(Component *c);
    static void unregisterComponent(Component *c);
    Component *findComponent(const String &path);

    void processCommand(const String &target, const String &command, const var *args, int numArgs, const String &rawArgs);

    void onNetworkChanged(bool up);
    void onButtonEvent(int index, int event, int count);

    void sendInfo();
    void restart();
    void sleep(bool animate);
};
