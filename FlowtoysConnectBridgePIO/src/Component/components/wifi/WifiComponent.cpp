ImplementSingleton(WifiComponent);

const char *const WifiComponent::stateNames[WifiComponent::StateMax] = {"off", "connecting", "connected", "hotspot"};

void WifiComponent::setupInternal()
{
    addEnabledParam();
    addParam("ssid", ParamType::Str, &ssid, PConfig);
    addParam("pass", ParamType::Str, &pass, PConfig | PSecret);
    addEnumParam("state", &state, stateNames, StateMax, PFeedback | PReadOnly);
    addParam("ip", ParamType::Str, &ip, PFeedback | PReadOnly);
}

bool WifiComponent::initInternal()
{
    if (enabled) connect();
    return true;
}

void WifiComponent::connect()
{
    disconnect();

    NDBG("connecting to " + ssid);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.begin(ssid.c_str(), pass.c_str());

    timeAtConnect = millis();
    setState(Connecting);
}

void WifiComponent::startHotspot()
{
    String apName = "FlowConnect " + SettingsComponent::instance->deviceName;

    // Stop the station from retrying in the background: its scanning makes
    // the hotspot hop channels and drop clients.
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);
    WiFi.softAP(apName.c_str(), WIFI_HOTSPOT_PASSWORD);

    set(ip, WiFi.softAPIP().toString());
    NDBG("could not connect to " + ssid + ", hotspot \"" + apName + "\" at " + ip);
    setState(Hotspot);
}

void WifiComponent::disconnect()
{
    if (state == Off) return;
    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    set(ip, String(""));
    setState(Off);
}

void WifiComponent::updateInternal()
{
    // Reconnect shortly after ssid / pass changed, so setting both only
    // reconnects once.
    if (timeAtCredentialsChange != 0 && elapsed(timeAtCredentialsChange, 500))
    {
        timeAtCredentialsChange = 0;
        connect();
    }

    if (state == Connecting)
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            set(ip, WiFi.localIP().toString());
            NDBG("connected, IP " + ip);
            setState(Connected);
        }
        else if (elapsed(timeAtConnect, WIFI_CONNECT_TIMEOUT))
        {
            startHotspot();
        }
    }
    else if (state == Connected && WiFi.status() != WL_CONNECTED)
    {
        NDBG("connection lost, reconnecting");
        connect();
    }
}

void WifiComponent::onParamChanged(ParamInfo *p)
{
    if ((p->ptr == &ssid || p->ptr == &pass) && enabled) timeAtCredentialsChange = millis();
}

void WifiComponent::onEnabledChanged()
{
    if (enabled) connect();
    else disconnect();
}

bool WifiComponent::handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs)
{
    if (command.equalsIgnoreCase("connect"))
    {
        connect();
        return true;
    }
    return false;
}

void WifiComponent::setState(State s)
{
    bool wasUp = isNetworkUp();
    set(state, (int)s);
    if (wasUp != isNetworkUp()) RootComponent::instance->onNetworkChanged(isNetworkUp());
}
