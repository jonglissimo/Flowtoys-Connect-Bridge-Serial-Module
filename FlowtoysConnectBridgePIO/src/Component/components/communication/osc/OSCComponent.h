#pragma once

// OSC over UDP. The address is the command path with '/' instead of '.':
//   /group3/brightness 0.5     /public/orange/wakeUp     /info
// Replies and feedback are sent to the last client that sent a message, on
// `remotePort`. Advertised over mDNS as "<hostname>._osc._udp".
class OSCComponent : public Component
{
public:
    OSCComponent() : Component("osc") {}

    int port = 9000;
    int remotePort = 12000;
    String hostname = "flowtoysconnect";

    bool isListening = false;
    IPAddress remoteHost;
    bool hasRemote = false;

    void setupInternal() override;
    void updateInternal() override;
    void onParamChanged(ParamInfo *p) override;
    void onEnabledChanged() override;

    void onNetworkChanged(bool connected);
    void send(const String &path, const var *values, int numValues);

private:
    WiFiUDP udp;

    void startListening();
    void stopListening();
    void processMessage(OSCMessage &msg);
};
