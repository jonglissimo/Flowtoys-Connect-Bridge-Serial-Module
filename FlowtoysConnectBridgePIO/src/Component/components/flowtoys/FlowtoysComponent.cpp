ImplementSingleton(FlowtoysComponent);

#define PRIVATE_GROUPS_KEY "ftGroups"

void FlowtoysComponent::setupInternal()
{
    addChild(&rf);
    addChild(&sync);
    addChild(&all);
    addChild(&publicGroups);

    loadPrivateGroups();
}

void FlowtoysComponent::updateInternal()
{
    if (!rf.ok) return; // the radio component retries on its own

    if (elapsed(timeAtLastSend, SEND_INTERVAL))
    {
        timeAtLastSend = millis();
        sendGroups(false);
    }

    if (rf.ok && elapsed(timeAtLastKeepAlive, KEEPALIVE_INTERVAL))
    {
        timeAtLastKeepAlive = millis();
        sendGroups(true);
    }

    if (rf.ok) receivePackets();
}

void FlowtoysComponent::sendGroups(bool force)
{
    rf.beginSend();
    bool ok = true;
    forEachGroup([&](GroupComponent *g) {
        if (ok) ok = g->send(rf, force);
    });
    rf.endSend();
}

void FlowtoysComponent::receivePackets()
{
    SyncPacket packet;
    while (rf.read(packet)) handlePacket(packet);
}

void FlowtoysComponent::handlePacket(SyncPacket &packet)
{
    uint16_t groupID = swapGroupID(packet.groupID);

    if (GroupComponent *g = publicGroups.getByID(groupID))
    {
        g->updateFromPacket(packet);
        return;
    }

    for (int i = 0; i < numPrivateGroups; i++)
    {
        if (privateGroups[i].id == groupID)
        {
            privateGroups[i].updateFromPacket(packet);
            return;
        }
    }

    // Unknown group: while syncing, a remote showing page 2 / mode 1 is added.
    if (!sync.active) return;
    if (packet.page != 1 || packet.mode != 0) return;
    if (groupID == 0 || groupID == 0xffff) return; // implausible id

    if (numPrivateGroups >= MAX_PRIVATE_GROUPS)
    {
        NDBG("maximum number of private groups reached");
        return;
    }

    // Make sure the packet did not come from a misbehaving radio before
    // storing anything in flash.
    if (!rf.check())
    {
        rf.setFailed("check before adding a group failed");
        return;
    }

    GroupComponent *g = addPrivateGroup(groupID);
    g->updateFromPacket(packet);
}

GroupComponent *FlowtoysComponent::addPrivateGroup(uint16_t groupID, bool save)
{
    GroupComponent *g = &privateGroups[numPrivateGroups];
    g->name = "group" + String(numPrivateGroups + 1);
    g->configure(groupID, false);
    numPrivateGroups++;
    addChild(g);

    sync.set(sync.groups, numPrivateGroups);
    if (save)
    {
        savePrivateGroups();
        NDBG("added " + g->name + " (id " + String(groupID) + ")");
    }
    return g;
}

void FlowtoysComponent::clearPrivateGroups()
{
    for (int i = 0; i < numPrivateGroups; i++) removeChild(&privateGroups[i]);
    numPrivateGroups = 0;
    sync.set(sync.groups, 0);
    savePrivateGroups();
    NDBG("private groups cleared");
}

void FlowtoysComponent::loadPrivateGroups()
{
    Settings::begin();

    uint16_t ids[MAX_PRIVATE_GROUPS];
    size_t len = Settings::prefs.getBytesLength(PRIVATE_GROUPS_KEY);
    if (len == 0 || len > sizeof(ids)) return;

    Settings::prefs.getBytes(PRIVATE_GROUPS_KEY, ids, len);
    int count = len / sizeof(uint16_t);
    for (int i = 0; i < count; i++) addPrivateGroup(ids[i], false);

    NDBG("loaded " + String(numPrivateGroups) + " private groups");
}

void FlowtoysComponent::savePrivateGroups()
{
    uint16_t ids[MAX_PRIVATE_GROUPS];
    for (int i = 0; i < numPrivateGroups; i++) ids[i] = (uint16_t)privateGroups[i].id;

    if (numPrivateGroups == 0) Settings::prefs.remove(PRIVATE_GROUPS_KEY);
    else Settings::prefs.putBytes(PRIVATE_GROUPS_KEY, ids, numPrivateGroups * sizeof(uint16_t));
}
