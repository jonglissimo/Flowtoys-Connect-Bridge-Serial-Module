#pragma once

// Owns the transports (serial, OSC, BLE), turns incoming messages into
// commands for the root component, and routes replies back to the client that
// sent the command. Parameter feedback goes to every transport.
//
// Addressed transparently: its children are "serial", "osc", "ble".
class CommunicationComponent : public Component
{
public:
    DeclareSingleton(CommunicationComponent);

    CommunicationComponent() : Component("comm")
    {
        instance = this;
        addressTransparent = true;
    }

    enum Source : uint8_t
    {
        SourceNone,
        SourceSerial,
        SourceOSC,
        SourceBLE
    };

#ifdef USE_SERIAL
    SerialComponent serial;
#endif
#ifdef USE_OSC
    OSCComponent osc;
#endif
#ifdef USE_BLE
    BLEComponent ble;
#endif

    Source currentSource = SourceNone;

    // Activity timestamps (ms), used by the status LEDs
    uint32_t timeAtLastSerial = 0;
    uint32_t timeAtLastOSC = 0;
    uint32_t timeAtLastBLE = 0;

    void setupInternal() override;

    // "<path>.<command> <arg>,<arg>" from a text transport
    void processLine(const String &line, Source source);
    void processMessage(const String &target, const String &command, const var *args, int numArgs, const String &rawArgs, Source source);

    // Reply to the client that sent the current command (serial if none).
    void reply(const String &path, const var *values, int numValues);

    // Send to every connected client.
    void broadcast(const String &path, const var *values, int numValues);
    void sendFeedback(Component *c, const ParamInfo *p);

    static void debug(const String &message);

private:
    static String formatLine(const String &path, const var *values, int numValues);
    void sendTo(Source source, const String &path, const var *values, int numValues);
};
