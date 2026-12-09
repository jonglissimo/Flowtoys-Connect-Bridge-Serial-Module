ImplementSingleton(ArtNetComponent);

const char *const ArtNetComponent::layoutNames[ArtNetComponent::LayoutCount] = {"rgb", "pattern"};
const char *const ArtNetComponent::targetNames[ArtNetComponent::TargetCount] = {"private", "public"};

#define ARTNET_OP_POLL 0x2000
#define ARTNET_OP_POLL_REPLY 0x2100
#define ARTNET_OP_DMX 0x5000

void ArtNetComponent::setupInternal()
{
    addEnabledParam();
    addParam("universe", ParamType::Int, &universe, PConfig, 0, 32767);
    addParam("channel", ParamType::Int, &channel, PConfig, 1, 512);
    addEnumParam("layout", &layout, layoutNames, LayoutCount, PConfig);
    addEnumParam("target", &target, targetNames, TargetCount, PConfig);
    addParam("brightness", ParamType::Float, &brightness, PConfig, 0, 1);

    memset(buffer, 0, sizeof(buffer));
}

void ArtNetComponent::onNetworkChanged(bool connected)
{
    if (connected && enabled && !isListening)
    {
        udp.begin(ARTNET_PORT);
        isListening = true;
        NDBG("listening on port " + String(ARTNET_PORT) + ", universe " + String(universe) + ", channel " + String(channel));
    }
    else if ((!connected || !enabled) && isListening)
    {
        udp.stop();
        isListening = false;
    }
}

void ArtNetComponent::onEnabledChanged()
{
    onNetworkChanged(WifiComponent::instance != nullptr && WifiComponent::instance->isNetworkUp());
}

int ArtNetComponent::groupCount() const
{
    if (target == TargetPublic) return PublicGroupsComponent::count;
    return FlowtoysComponent::instance->numPrivateGroups;
}

GroupComponent *ArtNetComponent::getGroup(int index) const
{
    if (index < 0 || index >= groupCount()) return nullptr;
    FlowtoysComponent *ft = FlowtoysComponent::instance;
    return target == TargetPublic ? &ft->publicGroups.groups[index] : &ft->privateGroups[index];
}

void ArtNetComponent::updateInternal()
{
    if (!isListening) return;

    for (int n = 0; n < 8; n++) // everything that arrived since the last loop
    {
        int size = udp.parsePacket();
        if (size <= 0) break;

        int len = udp.read(packet, sizeof(packet));
        if (len < 12 || memcmp(packet, "Art-Net\0", 8) != 0) continue;

        uint16_t opCode = packet[8] | (packet[9] << 8);

        if (opCode == ARTNET_OP_POLL)
        {
            sendPollReply();
        }
        else if (opCode == ARTNET_OP_DMX && len >= 18)
        {
            int packetUniverse = packet[14] | ((packet[15] & 0x7f) << 8);
            int dmxLength = (packet[16] << 8) | packet[17];
            dmxLength = min(dmxLength, min(len - 18, 512));
            handleDMX(packetUniverse, packet + 18, dmxLength);
        }
    }
}

void ArtNetComponent::handleDMX(int packetUniverse, const uint8_t *data, int length)
{
    int universeIndex = packetUniverse - universe;
    if (universeIndex < 0 || universeIndex >= ARTNET_MAX_UNIVERSES) return;

    timeAtLastPacket = millis();

    // Channels are addressed as one continuous range across the universes.
    int universeStart = universeIndex * 512;
    memcpy(buffer + universeStart, data, length);

    int width = channelsPerGroup();
    int first = channel - 1;
    int count = groupCount();

    for (int i = 0; i < count; i++)
    {
        int start = first + i * width;
        if (start + width > ARTNET_BUFFER_SIZE) break;
        if (start + width <= universeStart || start >= universeStart + length) continue; // not in this universe

        applyGroup(getGroup(i), buffer + start);
    }
}

void ArtNetComponent::applyGroup(GroupComponent *g, const uint8_t *ch)
{
    if (g == nullptr) return;

    if (layout == LayoutRGB)
    {
        g->setRGB(ch[0] / 255.f * brightness, ch[1] / 255.f * brightness, ch[2] / 255.f * brightness);
        return;
    }

    // Pattern layout. Values are only applied when they change, so a console
    // sending the same frame continuously does not flood the radio.
    g->set(g->page, (int)max<uint8_t>(ch[0], 1));
    g->set(g->mode, (int)max<uint8_t>(ch[1], 1));
    g->set(g->adjust, ch[2] >= 128);
    g->set(g->hue, ch[3] / 255.f);
    g->set(g->saturation, ch[4] / 255.f);
    g->set(g->brightness, ch[5] / 255.f * brightness);
    g->set(g->speed, ch[6] / 255.f);
    g->set(g->density, ch[7] / 255.f);
}

void ArtNetComponent::sendPollReply()
{
    uint8_t r[239];
    memset(r, 0, sizeof(r));

    IPAddress ip = WifiComponent::instance->state == WifiComponent::Hotspot ? WiFi.softAPIP() : WiFi.localIP();
    uint8_t mac[6];
    WiFi.macAddress(mac);

    memcpy(r, "Art-Net\0", 8);
    r[8] = ARTNET_OP_POLL_REPLY & 0xff;
    r[9] = ARTNET_OP_POLL_REPLY >> 8;
    for (int i = 0; i < 4; i++) r[10 + i] = ip[i];
    r[14] = ARTNET_PORT & 0xff;
    r[15] = ARTNET_PORT >> 8;
    r[16] = 2; // firmware version
    r[17] = 0;
    r[18] = (universe >> 8) & 0x7f; // NetSwitch
    r[19] = (universe >> 4) & 0x0f; // SubSwitch
    r[23] = 0xd0;                   // Status1: indicators normal, configured from network

    strlcpy((char *)r + 26, "Flowtoys Bridge", 18);
    String longName = "FlowConnect " + SettingsComponent::instance->deviceName;
    strlcpy((char *)r + 44, longName.c_str(), 64);
    String report = "#0001 [" + String(groupCount()) + "] groups, layout " + layoutNames[layout];
    strlcpy((char *)r + 108, report.c_str(), 64);

    r[173] = 1;                 // NumPorts
    r[174] = 0x80;              // PortTypes[0]: outputs DMX512 from Art-Net
    r[182] = 0x80;              // GoodOutput[0]: data is being output
    r[190] = universe & 0x0f;   // SwOut[0]
    r[200] = 0x00;              // Style: StNode
    memcpy(r + 201, mac, 6);
    for (int i = 0; i < 4; i++) r[207 + i] = ip[i]; // BindIp
    r[211] = 1;    // BindIndex
    r[212] = 0x08; // Status2: supports 15-bit port addresses

    udp.beginPacket(udp.remoteIP(), ARTNET_PORT);
    udp.write(r, sizeof(r));
    udp.endPacket();
}
