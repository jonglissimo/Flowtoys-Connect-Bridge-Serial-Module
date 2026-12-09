const char *const RadioComponent::powerNames[RadioComponent::PowerCount] = {"min", "low", "high", "max"};

void RadioComponent::setupInternal()
{
    addParam("ok", ParamType::Bool, &ok, PFeedback | PReadOnly);
    addParam("failures", ParamType::Int, &failures, PFeedback | PReadOnly);
    addEnumParam("power", &power, powerNames, PowerCount, PConfig);
}

bool RadioComponent::initInternal()
{
    bool success = configure();
    set(ok, success);
    lastHealthCheck = lastReinitAttempt = millis();

    if (success)
    {
        NDBG("nRF24 ready");
    }
    else
    {
        NDBG("nRF24 not responding, will keep retrying");
    }
    return success;
}

bool RadioComponent::configure()
{
    radio.failureDetected = false;

    bool began = radio.begin();
    radio.setAutoAck(false);
    radio.setDataRate(RF24_250KBPS);
    radio.setChannel(RF_CHANNEL);
    radio.setAddressWidth(3);
    radio.setPayloadSize(sizeof(SyncPacket));
    radio.setCRCLength(RF24_CRC_16);
    radio.setPALevel((uint8_t)power);

    radio.stopListening();
    radio.openReadingPipe(1, address);
    radio.openWritingPipe(address);
    radio.startListening();

    return began && check();
}

bool RadioComponent::check()
{
    if (radio.failureDetected) return false;
    if (!radio.isChipConnected()) return false;
    if (radio.getChannel() != RF_CHANNEL) return false;
    if (radio.getDataRate() != RF24_250KBPS) return false;
    if (radio.getCRCLength() != RF24_CRC_16) return false;
    return true;
}

void RadioComponent::setFailed(const char *reason)
{
    if (!ok) return;
    set(failures, failures + 1);
    set(ok, false);
    reinitInterval = RF_REINIT_MIN_INTERVAL;
    lastReinitAttempt = millis();
    NDBG("radio failure: " + String(reason));
}

void RadioComponent::updateInternal()
{
    reads = 0;

    if (!ok)
    {
        if (!elapsed(lastReinitAttempt, reinitInterval)) return;
        lastReinitAttempt = millis();

        if (configure())
        {
            lastHealthCheck = millis();
            reinitInterval = RF_REINIT_MIN_INTERVAL;
            set(ok, true);
            NDBG("radio recovered");
        }
        else
        {
            reinitInterval = min<uint32_t>(reinitInterval * 2, RF_REINIT_MAX_INTERVAL);
        }
        return;
    }

    if (elapsed(lastHealthCheck, RF_HEALTH_CHECK_INTERVAL))
    {
        lastHealthCheck = millis();
        if (!check()) setFailed("configuration check failed");
    }
}

void RadioComponent::onParamChanged(ParamInfo *p)
{
    if (p->ptr == &power && ok) radio.setPALevel((uint8_t)power);
}

bool RadioComponent::handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs)
{
    if (command.equalsIgnoreCase("reinit"))
    {
        set(ok, configure());
        return true;
    }
    return false;
}

void RadioComponent::beginSend()
{
    radio.stopListening();
}

bool RadioComponent::write(const void *data, uint8_t size)
{
    if (!ok) return false;
    radio.write(data, size);
    if (radio.failureDetected)
    {
        // The write already blocked ~95ms; stop now instead of stalling again
        // for every other group.
        setFailed("write timeout");
        return false;
    }
    return true;
}

void RadioComponent::endSend()
{
    if (ok) radio.startListening();
}

bool RadioComponent::read(SyncPacket &packet)
{
    if (!ok || reads >= RF_MAX_READS_PER_UPDATE) return false;
    if (!radio.available()) return false;

    reads++;
    radio.read(&packet, sizeof(SyncPacket));
    timeAtLastReceive = millis();
    return true;
}
