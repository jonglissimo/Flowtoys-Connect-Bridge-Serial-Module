#pragma once

// Small variant used for command arguments, parameter values and replies.
struct var
{
    enum Type : uint8_t
    {
        None,
        Int,
        Float,
        Str
    };

    Type type = None;
    int i = 0;
    float f = 0;
    String s;

    var() {}
    var(bool v) : type(Int), i(v ? 1 : 0), f(v ? 1 : 0) {}
    var(int v) : type(Int), i(v), f((float)v) {}
    var(long v) : type(Int), i((int)v), f((float)v) {} // int32_t on ESP32
    var(unsigned int v) : type(Int), i((int)v), f((float)v) {}
    var(unsigned long v) : type(Int), i((int)v), f((float)v) {} // uint32_t on ESP32
    var(float v) : type(Float), i((int)v), f(v) {}
    var(const char *v) : type(Str), s(v) {}
    var(const String &v) : type(Str), s(v) {}

    bool isNumber() const { return type == Int || type == Float; }

    int intValue() const
    {
        switch (type)
        {
        case Int: return i;
        case Float: return (int)roundf(f);
        case Str: return s.toInt();
        default: return 0;
        }
    }

    float floatValue() const
    {
        switch (type)
        {
        case Int: return (float)i;
        case Float: return f;
        case Str: return s.toFloat();
        default: return 0;
        }
    }

    bool boolValue() const
    {
        if (type == Str) return s.equalsIgnoreCase("true") || s.equalsIgnoreCase("on") || s.toInt() != 0;
        return floatValue() != 0;
    }

    String stringValue() const
    {
        switch (type)
        {
        case Int: return String(i);
        case Float:
        {
            String r = String(f, 3);
            // trim trailing zeros: 0.500 -> 0.5, 1.000 -> 1
            while (r.endsWith("0")) r.remove(r.length() - 1);
            if (r.endsWith(".")) r.remove(r.length() - 1);
            return r;
        }
        case Str: return s;
        default: return "";
        }
    }
};
