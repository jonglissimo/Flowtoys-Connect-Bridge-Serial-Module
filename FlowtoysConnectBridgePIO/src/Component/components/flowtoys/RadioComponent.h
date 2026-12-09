#pragma once

#ifndef RF24_CE_PIN
#define RF24_CE_PIN 4
#endif
#ifndef RF24_CS_PIN
#define RF24_CS_PIN 33
#endif

#define RF_CHANNEL 2

// The nRF24 RX FIFO holds 3 payloads. Never read more than that per loop, so
// a radio that keeps reporting "data available" (e.g. MISO stuck low) cannot
// trap loop() forever.
#define RF_MAX_READS_PER_UPDATE 3

#define RF_HEALTH_CHECK_INTERVAL 1000
#define RF_REINIT_MIN_INTERVAL 500
#define RF_REINIT_MAX_INTERVAL 5000

// nRF24 radio with fault detection and automatic recovery.
//   rf.ok        (feedback) radio responds and is configured correctly
//   rf.failures  (feedback) number of detected failures since boot
//   rf.power     min|low|high|max (saved) transmit power
//   rf.reinit    re-initialise the radio now
class RadioComponent : public Component
{
public:
    RadioComponent() : Component("rf"), radio(RF24_CE_PIN, RF24_CS_PIN) {}

    enum Power
    {
        PowerMin,
        PowerLow,
        PowerHigh,
        PowerMax,
        PowerCount
    };
    static const char *const powerNames[PowerCount];

    bool ok = false;
    int failures = 0;
    int power = PowerMin;

    uint32_t timeAtLastReceive = 0;

    void setupInternal() override;
    bool initInternal() override;
    void updateInternal() override;
    void onParamChanged(ParamInfo *p) override;
    bool handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs) override;

    // Sending: call beginSend(), write() packets, then endSend().
    void beginSend();
    bool write(const void *data, uint8_t size);
    void endSend();

    bool read(SyncPacket &packet);

    // Reads back the configuration; false if the radio is missing,
    // badly connected or was reset (e.g. by a brownout).
    bool check();
    void setFailed(const char *reason);

private:
    RF24 radio;
    uint8_t address[5] = {0x01, 0x07, 0xf1, 0, 0};

    uint32_t lastHealthCheck = 0;
    uint32_t lastReinitAttempt = 0;
    uint32_t reinitInterval = RF_REINIT_MIN_INTERVAL;
    int reads = 0;

    bool configure();
};
