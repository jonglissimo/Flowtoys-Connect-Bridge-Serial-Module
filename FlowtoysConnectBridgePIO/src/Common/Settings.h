#pragma once

// Persistent storage (NVS) for config parameters. Keys are derived from the
// parameter path ("wifi.ssid") with a hash, because NVS keys are limited to
// 15 characters.
class Settings
{
public:
    static Preferences prefs;
    static bool isOpen;

    static void begin();
    static String key(const String &path);

    static void load(const String &path, ParamInfo &p);
    static void save(const String &path, const ParamInfo &p);
    static void clear();
};
