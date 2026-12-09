#pragma once

// Base class of everything in the firmware (BLIP style).
//
// Components form a tree under RootComponent. Each one has a path
// ("wifi", "public.orange", "group3"), named parameters that can be read and
// written with commands ("group3.brightness 0.5", or just "group3.brightness"
// to query), and its own commands ("group3.wakeUp").
//
// Lifecycle: setup() registers params and children, init() starts hardware,
// update() runs every loop.
class Component
{
public:
    Component(const String &name) : name(name) {}
    virtual ~Component() {}

    String name;
    Component *parent = nullptr;
    std::vector<Component *> children;
    std::vector<ParamInfo> params;

    bool enabled = true;
    bool isSetup = false;
    bool isInit = false;

    // Children of a transparent component are addressed as if they were
    // children of its parent (e.g. "flowtoys" keeps "group3" at top level).
    bool addressTransparent = false;

    void setup();
    void init();
    void update();

    virtual void setupInternal() {}
    virtual bool initInternal() { return true; }
    virtual void updateInternal() {}
    virtual void onEnabledChanged() {}

    Component *addChild(Component *c);
    void removeChild(Component *c);

    // ---- Parameters
    ParamInfo *addParam(const char *name, ParamType type, void *ptr, uint8_t flags = PNone, float vMin = 0, float vMax = 0);
    ParamInfo *addEnumParam(const char *name, int *ptr, const char *const *options, uint8_t numOptions, uint8_t flags = PNone);
    ParamInfo *addEnabledParam(); // "enabled", saved in config

    ParamInfo *getParam(const String &name);
    // Separate name on purpose: as an overload of getParam, a `const char *`
    // name would silently pick the pointer version.
    ParamInfo *getParamForMember(const void *ptr);

    // Set a parameter: clamp, save if config, notify, send feedback.
    // Returns true if the value changed.
    bool setParam(ParamInfo *p, const var &v);

    // Set a member that is registered as a parameter, e.g. set(brightness, 0.5f).
    template <class T>
    bool set(T &member, const typename TypeIdentity<T>::type &value)
    {
        ParamInfo *p = getParamForMember(&member);
        if (p == nullptr)
        {
            bool changed = !(member == value);
            member = value;
            return changed;
        }
        return setParam(p, var(value));
    }

    virtual void onParamChanged(ParamInfo *p) {}

    // ---- Commands
    // Returns false if the command is unknown for this component.
    bool handleCommand(const String &command, const var *args, int numArgs, const String &rawArgs);
    virtual bool handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs) { return false; }

    String getPath() const;

    // Replies to the client that sent the current command.
    void reply(const String &command, const var *values, int numValues);
    void reply(const String &command, const var &value) { reply(command, &value, 1); }
    void replyError(const String &command, const String &reason);
};
