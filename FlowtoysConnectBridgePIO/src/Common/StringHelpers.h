#pragma once

#define MAX_COMMAND_ARGS 16

namespace StringHelpers
{
    // "0.5" -> Float, "3" -> Int, anything else -> Str
    var parseToken(String s);

    // Splits a comma separated argument list. Returns the number of arguments.
    int splitArgs(const String &raw, var *out, int maxArgs);

    // "group3.brightness 0.5"  ->  target "group3", command "brightness", raw args "0.5"
    // "info"                   ->  target "",       command "info"
    void parseLine(const String &line, String &target, String &command, String &rawArgs);

    // "/group3/brightness" -> target "group3", command "brightness"
    void parseOSCAddress(const String &address, String &target, String &command);
}
