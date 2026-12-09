#pragma once

#ifndef BUTTON_COUNT
#define BUTTON_COUNT 2
#endif
#ifndef BUTTON_PINS
#define BUTTON_PINS {23, 22}
#endif

#define BUTTON_SHORTPRESS_TIME 500
#define BUTTON_LONGPRESS_TIME 500
#define BUTTON_VERYLONGPRESS_TIME 1500
#define BUTTON_MULTIPRESS_TIME 300
#define BUTTON_DEBOUNCE_TIME 20 // a new state must be stable this long (ms)

// Push buttons (active LOW, hardware pull-ups, short debounce).
// Events are sent as feedback, e.g. "buttons.event 0,longPress", and passed
// to the root component.
class ButtonsComponent : public Component
{
public:
    DeclareSingleton(ButtonsComponent);

    ButtonsComponent() : Component("buttons") { instance = this; }

    enum Event
    {
        Pressed,
        Released,
        ShortPress,
        LongPress,
        VeryLongPress,
        MultiPress
    };
    static const char *const eventNames[];

    const int pins[BUTTON_COUNT] = BUTTON_PINS;

    void setupInternal() override;
    void updateInternal() override;

    bool isDown(int index) const { return digitalRead(pins[index]) == LOW; }

private:
    bool pressed[BUTTON_COUNT] = {};
    bool rawDown[BUTTON_COUNT] = {};
    uint32_t timeAtRawChange[BUTTON_COUNT] = {};
    bool longPressed[BUTTON_COUNT] = {};
    bool veryLongPressed[BUTTON_COUNT] = {};
    uint32_t timeAtPress[BUTTON_COUNT] = {};
    int multiPressCount[BUTTON_COUNT] = {};

    void sendButtonEvent(int index, Event e, int count = 0);
};
