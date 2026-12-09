ImplementSingleton(RootComponent);

void RootComponent::setupInternal()
{
#ifdef PERIPHERAL_POWER_PIN
    // Drive the daughter board MOSFET LOW. Not enabled for any board: on REV-A1
    // this broke the button inputs (see configs/boards.ini).
    pinMode(PERIPHERAL_POWER_PIN, OUTPUT);
    digitalWrite(PERIPHERAL_POWER_PIN, LOW);
#endif
#ifdef KEEP_PIN12_OUTPUT
    // Kept from the original firmware. GPIO12 is a strapping pin, verify what it is wired to.
    pinMode(12, OUTPUT);
#endif

    // Order matters: communication first so debug output works during setup.
    addChild(&comm);
    addChild(&settings);
#ifdef USE_BUTTONS
    addChild(&buttons);
#endif
#ifdef USE_STATUS_LEDS
    addChild(&leds);
#endif
#ifdef USE_WIFI
    addChild(&wifi);
#endif
    addChild(&flowtoys);
#ifdef USE_ARTNET
    addChild(&artnet);
#endif
}

bool RootComponent::initInternal()
{
#ifdef USE_BUTTONS
    // Power button: the bridge only starts while button 1 is held. Otherwise
    // go back to deep sleep and check again in a second.
    if (!buttons.isDown(0))
    {
        DBG("Button not pressed, sleep.");
        sleep(false);
    }
#endif

    sendInfo();
    return true;
}

// ---------------------------------------------------------------- Component registry

void RootComponent::registerComponent(Component *c)
{
    if (instance == nullptr || c == instance) return;
    for (auto existing : instance->allComponents)
        if (existing == c) return;
    instance->allComponents.push_back(c);
}

void RootComponent::unregisterComponent(Component *c)
{
    if (instance == nullptr) return;
    auto &all = instance->allComponents;
    for (size_t i = 0; i < all.size(); i++)
    {
        if (all[i] != c) continue;
        all.erase(all.begin() + i);
        break;
    }
    for (auto child : c->children) unregisterComponent(child);
}

Component *RootComponent::findComponent(const String &path)
{
    if (path.length() == 0 || path.equalsIgnoreCase("root")) return this;
    for (auto c : allComponents)
        if (path.equalsIgnoreCase(c->getPath())) return c;
    return nullptr;
}

void RootComponent::processCommand(const String &target, const String &command, const var *args, int numArgs, const String &rawArgs)
{
    Component *c = findComponent(target);
    if (c == nullptr)
    {
        var values[2] = {var(target), var("unknown target")};
        comm.reply("error", values, 2);
        return;
    }

    if (!c->handleCommand(command, args, numArgs, rawArgs)) c->replyError(command, "unknown command");
}

// ---------------------------------------------------------------- Commands

bool RootComponent::handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs)
{
    if (command.equalsIgnoreCase("info"))
    {
        sendInfo();
        return true;
    }

    if (command.equalsIgnoreCase("restart"))
    {
        restart();
        return true;
    }

    if (command.equalsIgnoreCase("sleep"))
    {
        sleep(true);
        return true;
    }

    return false;
}

void RootComponent::sendInfo()
{
    var values[4] = {var(settings.deviceName), var(BRIDGE_VERSION), var(BOARD_NAME), var(SettingsComponent::getDeviceID())};
    reply("info", values, 4);
}

// ---------------------------------------------------------------- Events

void RootComponent::onNetworkChanged(bool up)
{
#ifdef USE_OSC
    comm.osc.onNetworkChanged(up);
#endif
#ifdef USE_ARTNET
    artnet.onNetworkChanged(up);
#endif
}

void RootComponent::onButtonEvent(int index, int event, int count)
{
#ifdef USE_BUTTONS
    // Holding any button switches the bridge off (as in the original firmware).
    // Ignored during the first seconds, while the button held to switch the
    // bridge on may still be down.
    if (event == ButtonsComponent::VeryLongPress && millis() > 3000) sleep(true);
#endif
}

// ---------------------------------------------------------------- Power

void RootComponent::restart()
{
    DBG("Restarting");
    delay(200);
    ESP.restart();
}

void RootComponent::sleep(bool animate)
{
#ifdef USE_STATUS_LEDS
    if (animate && leds.isInit) leds.fadeOut();
#endif

    // Wake up every second to check whether the power button is held.
    esp_sleep_enable_timer_wakeup(1000000ULL);
    esp_deep_sleep_start();
}
