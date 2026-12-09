void OSCComponent::setupInternal()
{
    addEnabledParam();
    addParam("port", ParamType::Int, &port, PConfig, 1, 65535);
    addParam("remotePort", ParamType::Int, &remotePort, PConfig, 1, 65535);
    addParam("hostname", ParamType::Str, &hostname, PConfig);
}

void OSCComponent::onNetworkChanged(bool connected)
{
    if (connected && enabled) startListening();
    else stopListening();
}

void OSCComponent::onEnabledChanged()
{
    onNetworkChanged(enabled && WifiComponent::instance != nullptr && WifiComponent::instance->isNetworkUp());
}

void OSCComponent::onParamChanged(ParamInfo *p)
{
    if ((p->ptr == &port || p->ptr == &hostname) && isListening)
    {
        stopListening();
        startListening();
    }
}

void OSCComponent::startListening()
{
    stopListening();
    udp.begin(port);

    MDNS.end();
    if (MDNS.begin(hostname.c_str()))
    {
        MDNS.addService("_osc", "_udp", port);
        NDBG("listening on port " + String(port) + ", mDNS " + hostname + ".local");
    }
    else
    {
        NDBG("listening on port " + String(port) + " (mDNS failed)");
    }

    isListening = true;
}

void OSCComponent::stopListening()
{
    if (!isListening) return;
    udp.stop();
    isListening = false;
}

void OSCComponent::updateInternal()
{
    if (!isListening) return;

    // Handle everything that arrived since the last loop.
    for (int n = 0; n < 16; n++)
    {
        int size = udp.parsePacket();
        if (size <= 0) break;

        remoteHost = udp.remoteIP();
        hasRemote = true;

        OSCMessage msg;
        while (size--) msg.fill(udp.read());

        if (msg.hasError())
        {
            NDBG("invalid OSC message");
            continue;
        }

        processMessage(msg);
    }
}

void OSCComponent::processMessage(OSCMessage &msg)
{
    char addr[128];
    int len = msg.getAddress(addr, 0, sizeof(addr) - 1);
    addr[constrain(len, 0, (int)sizeof(addr) - 1)] = 0;

    String target, command;
    StringHelpers::parseOSCAddress(String(addr), target, command);

    var args[MAX_COMMAND_ARGS];
    int numArgs = min(msg.size(), MAX_COMMAND_ARGS);
    for (int i = 0; i < numArgs; i++)
    {
        if (msg.isInt(i)) args[i] = var((int)msg.getInt(i));
        else if (msg.isFloat(i)) args[i] = var(msg.getFloat(i));
        else if (msg.isBoolean(i)) args[i] = var(msg.getBoolean(i));
        else if (msg.isString(i))
        {
            char s[128];
            msg.getString(i, s, sizeof(s));
            s[sizeof(s) - 1] = 0;
            args[i] = var(s);
        }
    }

    // Text parameters use the first argument as a whole.
    String raw = numArgs > 0 ? args[0].stringValue() : String("");

    CommunicationComponent::instance->processMessage(target, command, args, numArgs, raw, CommunicationComponent::SourceOSC);
}

void OSCComponent::send(const String &path, const var *values, int numValues)
{
    if (!isListening || !hasRemote) return;

    String address = "/" + path;
    address.replace('.', '/');

    OSCMessage msg(address.c_str());
    for (int i = 0; i < numValues; i++)
    {
        switch (values[i].type)
        {
        case var::Int: msg.add((int32_t)values[i].i); break;
        case var::Float: msg.add(values[i].f); break;
        case var::Str: msg.add(values[i].s.c_str()); break;
        default: break;
        }
    }

    udp.beginPacket(remoteHost, remotePort);
    msg.send(udp);
    udp.endPacket();
}
