#pragma once

#define WIFI_CONNECT_TIMEOUT 8000
#define WIFI_HOTSPOT_PASSWORD "findyourflow"

// Connects to the configured network; if that fails, opens its own hotspot
// "FlowConnect <deviceName>". Changing ssid / pass reconnects automatically.
//   wifi.ssid, wifi.pass, wifi.enabled          (saved)
//   wifi.state  off|connecting|connected|hotspot (feedback)
//   wifi.ip                                       (feedback)
//   wifi.connect                                  reconnect now
class WifiComponent : public Component
{
public:
    DeclareSingleton(WifiComponent);

    WifiComponent() : Component("wifi") { instance = this; }

    enum State
    {
        Off,
        Connecting,
        Connected,
        Hotspot,
        StateMax
    };
    static const char *const stateNames[StateMax];

    String ssid = "flowspace";
    String pass = "flowarts";
    int state = Off;
    String ip;

    void setupInternal() override;
    bool initInternal() override;
    void updateInternal() override;
    void onParamChanged(ParamInfo *p) override;
    void onEnabledChanged() override;
    bool handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs) override;

    bool isNetworkUp() const { return state == Connected || state == Hotspot; }

    void connect();
    void startHotspot();
    void disconnect();

private:
    uint32_t timeAtConnect = 0;
    uint32_t timeAtCredentialsChange = 0;

    void setState(State s);
};
