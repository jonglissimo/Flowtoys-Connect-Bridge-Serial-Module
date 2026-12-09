void SerialComponent::setupInternal()
{
    Serial.begin(115200);
    bufferIndex = 0;
    overflowed = false;
}

void SerialComponent::updateInternal()
{
    while (Serial.available())
    {
        int c = Serial.read();
        if (c < 0) break;
        if (c == '\r') continue;

        if (c == '\n')
        {
            buffer[bufferIndex] = 0;
            if (overflowed) DBG("Serial line too long, ignored");
            else if (bufferIndex > 0) CommunicationComponent::instance->processLine(String(buffer), CommunicationComponent::SourceSerial);
            bufferIndex = 0;
            overflowed = false;
        }
        else if (bufferIndex < SERIAL_BUFFER_SIZE - 1)
        {
            buffer[bufferIndex++] = (char)c;
        }
        else
        {
            overflowed = true;
        }
    }
}

void SerialComponent::send(const String &line)
{
    Serial.println(line);
}
