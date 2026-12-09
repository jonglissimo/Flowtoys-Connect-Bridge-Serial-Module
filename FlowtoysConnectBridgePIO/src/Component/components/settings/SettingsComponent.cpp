ImplementSingleton(SettingsComponent);

void SettingsComponent::setupInternal()
{
    Settings::begin();

    deviceName = "Bridge-" + getDeviceID().substring(6);
    addParam("deviceName", ParamType::Str, &deviceName, PConfig);
}

bool SettingsComponent::handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs)
{
    if (command.equalsIgnoreCase("factoryReset"))
    {
        NDBG("clearing all settings");
        Settings::clear();
        RootComponent::instance->restart();
        return true;
    }
    return false;
}

String SettingsComponent::getDeviceID()
{
    // Factory MAC from eFuse (works before WiFi is started)
    uint64_t efuse = ESP.getEfuseMac();
    uint8_t mac[6];
    for (int i = 0; i < 6; i++) mac[i] = (efuse >> (8 * i)) & 0xff;
    char buf[13];
    snprintf(buf, sizeof(buf), "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return String(buf);
}
