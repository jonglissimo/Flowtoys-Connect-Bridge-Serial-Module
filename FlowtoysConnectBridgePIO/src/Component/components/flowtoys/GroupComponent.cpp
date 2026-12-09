// ---------------------------------------------------------------- GroupComponent

void GroupComponent::configure(uint16_t groupID, bool publicGroup)
{
    id = groupID;
    isPublic = publicGroup;

    page = 1;
    mode = 1;
    adjust = false;
    hue = 0;
    saturation = 1;
    brightness = 1;
    speed = 0.5f;
    density = 0.5f;
    lfo = false;
    lfo1 = lfo2 = lfo3 = lfo4 = 0;

    active = false;
    needsRebuild = false;
    repeatCount = 0;

    memset(&packet, 0, sizeof(packet));
    packet.padding = 1;
    packet.groupID = swapGroupID(groupID);
}

void GroupComponent::setupInternal()
{
    addParam("page", ParamType::Int, &page, PNone, 1, 16);
    addParam("mode", ParamType::Int, &mode, PNone, 1, 64);
    addParam("adjust", ParamType::Bool, &adjust);
    addParam("hue", ParamType::Float, &hue, PNone, 0, 1);
    addParam("saturation", ParamType::Float, &saturation, PNone, 0, 1);
    addParam("brightness", ParamType::Float, &brightness, PNone, 0, 1);
    addParam("speed", ParamType::Float, &speed, PNone, 0, 1);
    addParam("density", ParamType::Float, &density, PNone, 0, 1);
    addParam("lfo", ParamType::Bool, &lfo);
    addParam("lfo1", ParamType::Float, &lfo1, PNone, 0, 1);
    addParam("lfo2", ParamType::Float, &lfo2, PNone, 0, 1);
    addParam("lfo3", ParamType::Float, &lfo3, PNone, 0, 1);
    addParam("lfo4", ParamType::Float, &lfo4, PNone, 0, 1);
    addParam("id", ParamType::Int, &id, PReadOnly);
}

void GroupComponent::onParamChanged(ParamInfo *p)
{
    if (p->ptr == &id) return;
    markChanged();
}

void GroupComponent::markChanged()
{
    needsRebuild = true;
    active = true;
}

bool GroupComponent::handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs)
{
    if (command.equalsIgnoreCase("pattern"))
    {
        if (numArgs < 2) replyError(command, "expects page,mode");
        else setPattern(args[0].intValue(), args[1].intValue());
        return true;
    }

    if (command.equalsIgnoreCase("color"))
    {
        if (numArgs < 3) replyError(command, "expects hue,saturation,brightness");
        else setColor(args[0].floatValue(), args[1].floatValue(), args[2].floatValue());
        return true;
    }

    if (command.equalsIgnoreCase("rgb"))
    {
        if (numArgs < 3) replyError(command, "expects r,g,b");
        else setRGB(args[0].floatValue(), args[1].floatValue(), args[2].floatValue());
        return true;
    }

    if (command.equalsIgnoreCase("wakeUp"))
    {
        wakeUp();
        return true;
    }

    if (command.equalsIgnoreCase("powerOff"))
    {
        powerOff();
        return true;
    }

    return false;
}

void GroupComponent::setPattern(int newPage, int newMode)
{
    set(page, newPage);
    set(mode, newMode);
    markChanged(); // re-send even if unchanged, the props may have been changed by a remote
}

void GroupComponent::setColor(float h, float s, float v)
{
    set(hue, h);
    set(saturation, s);
    set(brightness, v);
    set(adjust, true);
    markChanged();
}

void GroupComponent::setRGB(float r, float g, float b)
{
    float h, s, v;
    rgbToHsv(constrain(r, 0.f, 1.f), constrain(g, 0.f, 1.f), constrain(b, 0.f, 1.f), h, s, v);

    // Only flag a change when something differs, Art-Net sends the same
    // values many times per second.
    bool changed = false;
    changed |= set(page, 3); // solid colour: page 3, mode 8
    changed |= set(mode, 8);
    changed |= set(adjust, true);
    changed |= set(hue, h);
    changed |= set(saturation, s);
    changed |= set(brightness, v);
    (void)changed;
}

void GroupComponent::wakeUp()
{
    active = true;
    packet.padding++;
    packet.wakeup = 1;
    packet.poweroff = 0;
    repeatCount = GROUP_POWER_REPEAT_COUNT;
}

void GroupComponent::powerOff()
{
    active = true;
    packet.padding++;
    packet.wakeup = 0;
    packet.poweroff = 1;
    repeatCount = GROUP_POWER_REPEAT_COUNT;
}

static uint8_t toByte(float v) { return (uint8_t)constrain((int)roundf(v * 255), 0, 255); }

void GroupComponent::rebuildPacket()
{
    packet.padding++;

    packet.page = (uint8_t)(page - 1);
    packet.mode = (uint8_t)(mode - 1);
    packet.wakeup = 0;
    packet.poweroff = 0;
    packet.adjust_active = 0;

    packet.hue_active = adjust;
    packet.sat_active = adjust;
    packet.val_active = adjust;
    packet.speed_active = adjust;
    packet.density_active = adjust;
    packet.lfo_active = lfo;

    packet.global_hue = toByte(hue);
    packet.global_sat = toByte(saturation);
    packet.global_val = toByte(brightness);
    packet.global_speed = toByte(speed);
    packet.global_density = toByte(density);
    packet.lfo[0] = toByte(lfo1);
    packet.lfo[1] = toByte(lfo2);
    packet.lfo[2] = toByte(lfo3);
    packet.lfo[3] = toByte(lfo4);

    needsRebuild = false;
    repeatCount = GROUP_REPEAT_COUNT;
}

bool GroupComponent::send(RadioComponent &radio, bool force)
{
    if (!active || id <= 0) return true;
    if (needsRebuild) rebuildPacket();
    if (repeatCount == 0 && !force) return true;

    bool ok = radio.write(&packet, sizeof(SyncPacket));
    if (!force && repeatCount > 0) repeatCount--;
    return ok;
}

bool GroupComponent::updateFromPacket(const SyncPacket &received)
{
    // Follow the sequence number of other remotes on this group, so our next
    // packet is not ignored by the props.
    if (packet.padding == received.padding) return false;
    packet.padding = max(packet.padding, received.padding);
    return true;
}

void GroupComponent::rgbToHsv(float r, float g, float b, float &h, float &s, float &v)
{
    float mx = max(r, max(g, b));
    float mn = min(r, min(g, b));
    float d = mx - mn;

    v = mx;
    s = mx <= 0 ? 0 : d / mx;

    if (d <= 0) h = 0;
    else if (mx == r) h = fmodf((g - b) / d + 6, 6);
    else if (mx == g) h = (b - r) / d + 2;
    else h = (r - g) / d + 4;
    h /= 6;
}

// ---------------------------------------------------------------- AllGroupComponent

bool AllGroupComponent::handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs)
{
    ParamInfo *p = getParam(command);
    if (p != nullptr && p->ptr == &id) return false; // query only

    // Setting a parameter: store it here (so it can be queried) and apply it
    // to every group, even if "all" already had this value.
    if (p != nullptr && numArgs > 0)
    {
        p->set(args[0]);
        String paramName(p->name);
        var value = p->get();
        FlowtoysComponent::instance->forEachGroup([&](GroupComponent *g) { g->setParam(g->getParam(paramName), value); });
        return true;
    }

    if (p == nullptr && !command.equalsIgnoreCase("params"))
    {
        bool handled = false;
        FlowtoysComponent::instance->forEachGroup([&](GroupComponent *g) { handled |= g->handleCommandInternal(command, args, numArgs, rawArgs); });
        return handled;
    }

    return false;
}

// ---------------------------------------------------------------- PublicGroupsComponent

const char *const PublicGroupsComponent::names[PublicGroupsComponent::count] = {"orange", "green", "aqua", "blue", "purple"};

void PublicGroupsComponent::setupInternal()
{
    for (int i = 0; i < count; i++)
    {
        groups[i].name = names[i];
        groups[i].configure(i + 1, true);
        addChild(&groups[i]);
    }
}

GroupComponent *PublicGroupsComponent::getByID(int groupID)
{
    if (groupID < 1 || groupID > count) return nullptr;
    return &groups[groupID - 1];
}
