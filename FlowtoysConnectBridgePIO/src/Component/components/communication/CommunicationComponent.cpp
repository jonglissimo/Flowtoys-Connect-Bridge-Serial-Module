ImplementSingleton(CommunicationComponent);

void CommunicationComponent::setupInternal()
{
#ifdef USE_SERIAL
    addChild(&serial);
#endif
#ifdef USE_OSC
    addChild(&osc);
#endif
#ifdef USE_BLE
    addChild(&ble);
#endif
}

void CommunicationComponent::processLine(const String &line, Source source)
{
    String target, command, rawArgs;
    StringHelpers::parseLine(line, target, command, rawArgs);
    if (command.length() == 0) return;

    var args[MAX_COMMAND_ARGS];
    int numArgs = StringHelpers::splitArgs(rawArgs, args, MAX_COMMAND_ARGS);

    processMessage(target, command, args, numArgs, rawArgs, source);
}

void CommunicationComponent::processMessage(const String &target, const String &command, const var *args, int numArgs, const String &rawArgs, Source source)
{
    switch (source)
    {
    case SourceSerial: timeAtLastSerial = millis(); break;
    case SourceOSC: timeAtLastOSC = millis(); break;
    case SourceBLE: timeAtLastBLE = millis(); break;
    default: break;
    }

    Source previous = currentSource;
    currentSource = source;
    RootComponent::instance->processCommand(target, command, args, numArgs, rawArgs);
    currentSource = previous;
}

String CommunicationComponent::formatLine(const String &path, const var *values, int numValues)
{
    String line = path;
    for (int i = 0; i < numValues; i++)
    {
        line += (i == 0 ? ' ' : ',');
        line += values[i].stringValue();
    }
    return line;
}

void CommunicationComponent::sendTo(Source source, const String &path, const var *values, int numValues)
{
    switch (source)
    {
#ifdef USE_SERIAL
    case SourceSerial: serial.send(formatLine(path, values, numValues)); break;
#endif
#ifdef USE_OSC
    case SourceOSC: osc.send(path, values, numValues); break;
#endif
#ifdef USE_BLE
    case SourceBLE: ble.send(formatLine(path, values, numValues)); break;
#endif
    default: break;
    }
}

void CommunicationComponent::reply(const String &path, const var *values, int numValues)
{
    sendTo(currentSource == SourceNone ? SourceSerial : currentSource, path, values, numValues);
}

void CommunicationComponent::broadcast(const String &path, const var *values, int numValues)
{
    sendTo(SourceSerial, path, values, numValues);
    sendTo(SourceOSC, path, values, numValues);
    sendTo(SourceBLE, path, values, numValues);
}

void CommunicationComponent::sendFeedback(Component *c, const ParamInfo *p)
{
    var v = p->has(PSecret) ? var("***") : p->get();
    broadcast(joinPath(c->getPath(), p->name), &v, 1);
}

void CommunicationComponent::debug(const String &message)
{
#ifdef USE_SERIAL
    Serial.println("# " + message);
#endif
}
