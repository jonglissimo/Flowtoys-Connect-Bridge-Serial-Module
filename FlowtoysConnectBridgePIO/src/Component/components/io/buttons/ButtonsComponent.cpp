ImplementSingleton(ButtonsComponent);

const char *const ButtonsComponent::eventNames[] = {"pressed", "released", "shortPress", "longPress", "veryLongPress", "multiPress"};

void ButtonsComponent::setupInternal()
{
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        pinMode(pins[i], INPUT);
        pressed[i] = false;
        timeAtPress[i] = millis();
    }
}

void ButtonsComponent::updateInternal()
{
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        bool raw = isDown(i);
        if (raw != rawDown[i])
        {
            rawDown[i] = raw;
            timeAtRawChange[i] = millis();
        }

        // Only accept a new state once it has been stable for the debounce time.
        bool down = elapsed(timeAtRawChange[i], BUTTON_DEBOUNCE_TIME) ? raw : pressed[i];

        if (down != pressed[i])
        {
            pressed[i] = down;
            longPressed[i] = false;
            veryLongPressed[i] = false;

            if (down)
            {
                timeAtPress[i] = millis();
                sendButtonEvent(i, Pressed);
                multiPressCount[i]++;
                if (multiPressCount[i] > 1) sendButtonEvent(i, MultiPress, multiPressCount[i]);
            }
            else
            {
                if (!elapsed(timeAtPress[i], BUTTON_SHORTPRESS_TIME)) sendButtonEvent(i, ShortPress);
                sendButtonEvent(i, Released);
            }
            continue;
        }

        if (pressed[i])
        {
            if (!longPressed[i] && elapsed(timeAtPress[i], BUTTON_LONGPRESS_TIME))
            {
                longPressed[i] = true;
                sendButtonEvent(i, LongPress);
            }
            if (!veryLongPressed[i] && elapsed(timeAtPress[i], BUTTON_VERYLONGPRESS_TIME))
            {
                veryLongPressed[i] = true;
                sendButtonEvent(i, VeryLongPress);
            }
        }

        if (elapsed(timeAtPress[i], BUTTON_MULTIPRESS_TIME)) multiPressCount[i] = 0;
    }
}

void ButtonsComponent::sendButtonEvent(int index, Event e, int count)
{
    var values[3] = {var(index), var(eventNames[e]), var(count)};
    if (CommunicationComponent::instance != nullptr)
        CommunicationComponent::instance->broadcast(joinPath(getPath(), "event"), values, e == MultiPress ? 3 : 2);

    RootComponent::instance->onButtonEvent(index, e, count);
}
