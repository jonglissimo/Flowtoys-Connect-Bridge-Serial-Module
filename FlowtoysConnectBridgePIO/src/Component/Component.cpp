void Component::setup()
{
    if (isSetup) return;

    setupInternal();
    isSetup = true;
    RootComponent::registerComponent(this);

    for (auto c : children) c->setup();
}

void Component::init()
{
    if (isInit) return;

    if (!initInternal()) NDBG("init failed");
    isInit = true;

    for (auto c : children) c->init();
}

void Component::update()
{
    if (!enabled) return;

    updateInternal();
    for (size_t i = 0; i < children.size(); i++) children[i]->update();
}

Component *Component::addChild(Component *c)
{
    c->parent = this;
    children.push_back(c);

    if (isSetup)
    {
        // Added at runtime (e.g. a newly synced group)
        if (c->isSetup) RootComponent::registerComponent(c);
        else c->setup();
        if (isInit) c->init();
    }

    return c;
}

void Component::removeChild(Component *c)
{
    for (size_t i = 0; i < children.size(); i++)
    {
        if (children[i] != c) continue;
        children.erase(children.begin() + i);
        RootComponent::unregisterComponent(c);
        c->parent = nullptr;
        return;
    }
}

// ---------------------------------------------------------------- Parameters

ParamInfo *Component::addParam(const char *pName, ParamType type, void *ptr, uint8_t flags, float vMin, float vMax)
{
    ParamInfo p;
    p.name = pName;
    p.type = type;
    p.ptr = ptr;
    p.flags = flags;
    p.vMin = vMin;
    p.vMax = vMax;
    params.push_back(p);

    ParamInfo *added = &params.back();
    if (added->has(PConfig)) Settings::load(joinPath(getPath(), pName), *added);
    return added;
}

ParamInfo *Component::addEnumParam(const char *pName, int *ptr, const char *const *options, uint8_t numOptions, uint8_t flags)
{
    ParamInfo p;
    p.name = pName;
    p.type = ParamType::Enum;
    p.ptr = ptr;
    p.flags = flags;
    p.options = options;
    p.numOptions = numOptions;
    params.push_back(p);

    ParamInfo *added = &params.back();
    if (added->has(PConfig)) Settings::load(joinPath(getPath(), pName), *added);
    return added;
}

ParamInfo *Component::addEnabledParam()
{
    return addParam("enabled", ParamType::Bool, &enabled, PConfig);
}

ParamInfo *Component::getParam(const String &pName)
{
    for (auto &p : params)
        if (pName.equalsIgnoreCase(p.name)) return &p;
    return nullptr;
}

ParamInfo *Component::getParamForMember(const void *ptr)
{
    for (auto &p : params)
        if (p.ptr == ptr) return &p;
    return nullptr;
}

bool Component::setParam(ParamInfo *p, const var &v)
{
    if (p == nullptr || !p->set(v)) return false;

    if (p->has(PConfig)) Settings::save(joinPath(getPath(), p->name), *p);
    if (p->ptr == &enabled) onEnabledChanged();

    onParamChanged(p);

    if (p->has(PFeedback) && CommunicationComponent::instance != nullptr)
        CommunicationComponent::instance->sendFeedback(this, p);

    return true;
}

// ---------------------------------------------------------------- Commands

bool Component::handleCommand(const String &command, const var *args, int numArgs, const String &rawArgs)
{
    if (handleCommandInternal(command, args, numArgs, rawArgs)) return true;

    // "<path>.params" lists all parameters with value and range
    if (command.equalsIgnoreCase("params"))
    {
        for (auto &p : params)
        {
            var values[2] = {p.has(PSecret) ? var("***") : p.get(), var(p.rangeString() + (p.has(PReadOnly) ? " (read only)" : ""))};
            reply(p.name, values, 2);
        }
        for (auto c : children)
            reply("child", var(c->getPath()));
        return true;
    }

    ParamInfo *p = getParam(command);
    if (p == nullptr) return false;

    if (numArgs == 0) // query
    {
        reply(p->name, p->has(PSecret) ? var("***") : p->get());
        return true;
    }

    if (p->has(PReadOnly))
    {
        replyError(p->name, "read only");
        return true;
    }

    // Text parameters take the whole argument string, so commas are allowed.
    setParam(p, p->type == ParamType::Str ? var(rawArgs) : args[0]);
    return true;
}

String Component::getPath() const
{
    if (parent == nullptr) return ""; // root

    const Component *p = parent;
    while (p != nullptr && p->addressTransparent) p = p->parent;
    return joinPath(p != nullptr ? p->getPath() : String(""), name);
}

void Component::reply(const String &command, const var *values, int numValues)
{
    if (CommunicationComponent::instance == nullptr) return;
    CommunicationComponent::instance->reply(joinPath(getPath(), command), values, numValues);
}

void Component::replyError(const String &command, const String &reason)
{
    var values[2] = {var(joinPath(getPath(), command)), var(reason)};
    if (CommunicationComponent::instance != nullptr) CommunicationComponent::instance->reply("error", values, 2);
}
