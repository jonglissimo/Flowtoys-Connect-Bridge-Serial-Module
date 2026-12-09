#pragma once

#ifndef LED_COUNT
#define LED_COUNT 2
#endif
#ifndef LED_DATA_PIN
#define LED_DATA_PIN 25
#endif
#ifndef LED_CLOCK_PIN
#define LED_CLOCK_PIN 26
#endif

#define LED_REFRESH_MS 20
#define LED_FLASH_MS 300

// APA102 status LEDs.
//   LED 1: network (yellow connecting, green connected, purple hotspot),
//          flashes white on OSC / Art-Net input
//   LED 2: BLE state, flashes white on serial / BLE input
//   LED 3: flashes white on received radio packets
// While syncing LEDs 1 and 2 are blue, flashing orange on radio packets.
// A radio fault blinks the last LED red.
//   leds.brightness 0..255 (saved)
class StatusLedsComponent : public Component
{
public:
    DeclareSingleton(StatusLedsComponent);

    StatusLedsComponent() : Component("leds") { instance = this; }

    int brightness = 20;

    void setupInternal() override;
    bool initInternal() override;
    void updateInternal() override;
    void onParamChanged(ParamInfo *p) override;

    // Fade all LEDs out (used before sleeping).
    void fadeOut();

private:
    CRGB leds[LED_COUNT];
    uint32_t lastShowTime = 0;

    static float flash(uint32_t eventTime);
};
