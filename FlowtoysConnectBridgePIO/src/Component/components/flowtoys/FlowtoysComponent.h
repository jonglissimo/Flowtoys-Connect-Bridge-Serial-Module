#pragma once

#define MAX_PRIVATE_GROUPS 100
#define SEND_INTERVAL 30         // ms between transmissions of changed groups
#define KEEPALIVE_INTERVAL 1000  // ms between re-sending the state of every active group

// Everything Flowtoys: the radio, sync, and the groups. Addressed
// transparently, so its children are top-level paths:
//   rf, sync, all, public.<colour>, group1 .. groupN
class FlowtoysComponent : public Component
{
public:
    DeclareSingleton(FlowtoysComponent);

    FlowtoysComponent() : Component("flowtoys")
    {
        instance = this;
        addressTransparent = true;
    }

    RadioComponent rf;
    SyncComponent sync;
    AllGroupComponent all;
    PublicGroupsComponent publicGroups;

    GroupComponent privateGroups[MAX_PRIVATE_GROUPS];
    int numPrivateGroups = 0;

    void setupInternal() override;
    void updateInternal() override;

    // Every public and private group (not "all").
    template <class F>
    void forEachGroup(F fn)
    {
        for (int i = 0; i < PublicGroupsComponent::count; i++) fn(&publicGroups.groups[i]);
        for (int i = 0; i < numPrivateGroups; i++) fn(&privateGroups[i]);
    }

    GroupComponent *addPrivateGroup(uint16_t groupID, bool save = true);
    void clearPrivateGroups();

private:
    uint32_t timeAtLastSend = 0;
    uint32_t timeAtLastKeepAlive = 0;

    void sendGroups(bool force);
    void receivePackets();
    void handlePacket(SyncPacket &packet);

    void loadPrivateGroups();
    void savePrivateGroups();
};
