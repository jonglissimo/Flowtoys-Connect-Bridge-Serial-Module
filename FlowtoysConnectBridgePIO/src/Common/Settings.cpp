Preferences Settings::prefs;
bool Settings::isOpen = false;

void Settings::begin()
{
    if (isOpen) return;
    isOpen = prefs.begin("bridge2", false);
}

String Settings::key(const String &path)
{
    // FNV-1a over the lower-case path
    uint32_t h = 2166136261u;
    for (unsigned int i = 0; i < path.length(); i++)
    {
        h ^= (uint8_t)tolower(path[i]);
        h *= 16777619u;
    }
    char buf[12];
    snprintf(buf, sizeof(buf), "p%08lx", (unsigned long)h);
    return String(buf);
}

void Settings::load(const String &path, ParamInfo &p)
{
    begin();
    String k = key(path);
    if (!prefs.isKey(k.c_str())) return;

    switch (p.type)
    {
    case ParamType::Bool: *(bool *)p.ptr = prefs.getBool(k.c_str()); break;
    case ParamType::Int:
    case ParamType::Enum: p.set(var(prefs.getInt(k.c_str()))); break;
    case ParamType::Float: p.set(var(prefs.getFloat(k.c_str()))); break;
    case ParamType::Str: *(String *)p.ptr = prefs.getString(k.c_str()); break;
    }
}

void Settings::save(const String &path, const ParamInfo &p)
{
    begin();
    String k = key(path);

    switch (p.type)
    {
    case ParamType::Bool: prefs.putBool(k.c_str(), *(bool *)p.ptr); break;
    case ParamType::Int:
    case ParamType::Enum: prefs.putInt(k.c_str(), *(int *)p.ptr); break;
    case ParamType::Float: prefs.putFloat(k.c_str(), *(float *)p.ptr); break;
    case ParamType::Str: prefs.putString(k.c_str(), *(String *)p.ptr); break;
    }
}

void Settings::clear()
{
    begin();
    prefs.clear();
}
