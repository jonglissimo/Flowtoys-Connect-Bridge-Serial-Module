ImplementSingleton(StatusLedsComponent);

void StatusLedsComponent::setupInternal()
{
    addParam("brightness", ParamType::Int, &brightness, PConfig, 0, 255);
}

bool StatusLedsComponent::initInternal()
{
    FastLED.addLeds<APA102, LED_DATA_PIN, LED_CLOCK_PIN, BGR>(leds, LED_COUNT).setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(brightness);
    FastLED.showColor(CRGB::Orange);
    return true;
}

void StatusLedsComponent::onParamChanged(ParamInfo *p)
{
    if (p->ptr == &brightness) FastLED.setBrightness(brightness);
}

float StatusLedsComponent::flash(uint32_t eventTime)
{
    if (eventTime == 0) return 0;
    uint32_t dt = millis() - eventTime;
    return dt >= LED_FLASH_MS ? 0.f : 1.f - dt / (float)LED_FLASH_MS;
}

void StatusLedsComponent::updateInternal()
{
    if (!elapsed(lastShowTime, LED_REFRESH_MS)) return;
    lastShowTime = millis();

    CRGB c[3] = {CRGB::Black, CRGB::Black, CRGB::Black};
    FlowtoysComponent *ft = FlowtoysComponent::instance;
    CommunicationComponent *comm = CommunicationComponent::instance;
    uint32_t rfTime = ft->rf.timeAtLastReceive;

    if (ft->sync.active)
    {
        c[0] = blend(CRGB::Blue, CRGB::Orange, (uint8_t)(flash(rfTime) * 255));
        c[1] = c[0];
    }
    else
    {
        uint32_t networkInput = comm->timeAtLastOSC;
#ifdef USE_WIFI
        switch (WifiComponent::instance->state)
        {
        case WifiComponent::Connecting: c[0] = CRGB::Yellow; break;
        case WifiComponent::Connected: c[0] = CRGB::Green; break;
        case WifiComponent::Hotspot: c[0] = CRGB::Purple; break;
        default: break;
        }
#endif
#ifdef USE_ARTNET
        networkInput = max(networkInput, ArtNetComponent::instance->timeAtLastPacket);
#endif
#ifdef USE_BLE
        if (comm->ble.enabled) c[1] = comm->ble.connected ? CRGB::Green : CRGB::Yellow;
#endif
        uint32_t textInput = max(comm->timeAtLastSerial, comm->timeAtLastBLE);

        c[0] = blend(c[0], CRGB::White, (uint8_t)(flash(networkInput) * 255));
        c[1] = blend(c[1], CRGB::White, (uint8_t)(flash(textInput) * 255));
        c[2] = blend(c[2], CRGB::White, (uint8_t)(flash(rfTime) * 255));
    }

    for (int i = 0; i < LED_COUNT && i < 3; i++) leds[i] = c[i];

    // Radio fault: blink the last LED red at 2Hz.
    if (!ft->rf.ok) leds[LED_COUNT - 1] = (millis() / 250) % 2 ? CRGB::Red : CRGB::Black;

    FastLED.show();
}

void StatusLedsComponent::fadeOut()
{
    for (int v = 255; v >= 0; v -= 3)
    {
        for (int i = 0; i < LED_COUNT; i++) leds[i] = CHSV(30, 255, v);
        FastLED.show();
        delay(5);
    }
    FastLED.clear(true);
}
