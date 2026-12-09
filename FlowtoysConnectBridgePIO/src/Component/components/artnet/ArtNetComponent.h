#pragma once

#define ARTNET_PORT 6454
#define ARTNET_MAX_UNIVERSES 3 // enough for 100 groups x 8 channels from any start channel
#define ARTNET_BUFFER_SIZE (ARTNET_MAX_UNIVERSES * 512)

// Art-Net receiver: drives Flowtoys groups from DMX channels.
//
// Groups use consecutive channel blocks starting at `universe` / `channel`
// (blocks may continue into the following universes):
//   layout rgb      3 channels per group: red, green, blue -> solid colour (page 3 / mode 8)
//   layout pattern  8 channels per group: page, mode, adjust (>=128 on), hue,
//                   saturation, brightness, speed, density
// `target` selects the private groups (group1, group2, ...) or the public
// groups (orange, green, aqua, blue, purple). `brightness` scales the result.
//
// Answers ArtPoll, so consoles and media servers can discover the bridge.
class ArtNetComponent : public Component
{
public:
    DeclareSingleton(ArtNetComponent);

    ArtNetComponent() : Component("artnet") { instance = this; }

    enum Layout
    {
        LayoutRGB,
        LayoutPattern,
        LayoutCount
    };
    static const char *const layoutNames[LayoutCount];

    enum Target
    {
        TargetPrivate,
        TargetPublic,
        TargetCount
    };
    static const char *const targetNames[TargetCount];

    int universe = 0;
    int channel = 1;
    int layout = LayoutRGB;
    int target = TargetPrivate;
    float brightness = 1;

    uint32_t timeAtLastPacket = 0;

    void setupInternal() override;
    void updateInternal() override;
    void onEnabledChanged() override;

    void onNetworkChanged(bool connected);

private:
    WiFiUDP udp;
    bool isListening = false;
    uint8_t buffer[ARTNET_BUFFER_SIZE];
    uint8_t packet[530];

    int channelsPerGroup() const { return layout == LayoutRGB ? 3 : 8; }
    int groupCount() const;
    GroupComponent *getGroup(int index) const;

    void handleDMX(int packetUniverse, const uint8_t *data, int length);
    void applyGroup(GroupComponent *g, const uint8_t *ch);
    void sendPollReply();
};
