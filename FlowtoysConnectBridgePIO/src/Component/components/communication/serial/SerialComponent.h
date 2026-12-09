#pragma once

#define SERIAL_BUFFER_SIZE 512

// USB serial, 115200 baud, one command per line:
//   <path>.<command> <arg1>,<arg2>,...
// Replies use the same format; debug output lines start with "# ".
class SerialComponent : public Component
{
public:
    SerialComponent() : Component("serial") {}

    void setupInternal() override;
    void updateInternal() override;

    void send(const String &line);

private:
    char buffer[SERIAL_BUFFER_SIZE];
    int bufferIndex = 0;
    bool overflowed = false;
};
