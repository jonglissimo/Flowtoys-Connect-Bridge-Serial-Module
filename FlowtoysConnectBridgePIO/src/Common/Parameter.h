#pragma once

enum class ParamType : uint8_t
{
    Bool,
    Int,
    Float,
    Str,
    Enum
};

enum ParamFlag : uint8_t
{
    PNone = 0,
    PConfig = 1 << 0,   // saved to flash and restored at boot
    PFeedback = 1 << 1, // changes are sent to connected clients
    PReadOnly = 1 << 2, // can be queried but not set by commands
    PSecret = 1 << 3    // value is never sent back (e.g. passwords)
};

// Describes a member variable of a component that can be read and written
// by name, e.g. "group3.brightness 0.5".
struct ParamInfo
{
    const char *name;
    ParamType type;
    void *ptr;
    uint8_t flags = PNone;
    float vMin = 0;
    float vMax = 0;
    const char *const *options = nullptr;
    uint8_t numOptions = 0;

    bool has(uint8_t flag) const { return (flags & flag) != 0; }
    bool hasRange() const { return vMax > vMin; }

    var get() const;

    // Writes the value (clamped to the range / options). Returns true if it changed.
    bool set(const var &v);

    String rangeString() const;
};
