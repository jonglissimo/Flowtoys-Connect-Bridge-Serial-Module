void SyncComponent::setupInternal()
{
    addParam("active", ParamType::Bool, &active, PFeedback);
    addParam("timeout", ParamType::Float, &timeout, PNone, 0, 3600);
    addParam("groups", ParamType::Int, &groups, PFeedback | PReadOnly);
}

void SyncComponent::start(float timeoutSeconds)
{
    set(timeout, timeoutSeconds);
    timeAtStart = millis();
    set(active, true);
}

void SyncComponent::stop()
{
    set(active, false);
}

void SyncComponent::onParamChanged(ParamInfo *p)
{
    if (p->ptr == &active)
    {
        if (active)
        {
            timeAtStart = millis();
            NDBG("started" + (timeout > 0 ? ", timeout " + String(timeout) + "s" : String("")));
        }
        else
        {
            NDBG("stopped, " + String(groups) + " private groups");
        }
    }
}

void SyncComponent::updateInternal()
{
    if (active && timeout > 0 && elapsed(timeAtStart, (uint32_t)(timeout * 1000))) stop();
}

bool SyncComponent::handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs)
{
    if (command.equalsIgnoreCase("start"))
    {
        start(numArgs > 0 ? args[0].floatValue() : 0);
        return true;
    }

    if (command.equalsIgnoreCase("stop"))
    {
        stop();
        return true;
    }

    if (command.equalsIgnoreCase("clear"))
    {
        FlowtoysComponent::instance->clearPrivateGroups();
        return true;
    }

    if (command.equalsIgnoreCase("list"))
    {
        FlowtoysComponent *ft = FlowtoysComponent::instance;
        var ids[MAX_PRIVATE_GROUPS];
        for (int i = 0; i < ft->numPrivateGroups; i++) ids[i] = var(ft->privateGroups[i].id);
        reply("list", ids, ft->numPrivateGroups);
        return true;
    }

    return false;
}
