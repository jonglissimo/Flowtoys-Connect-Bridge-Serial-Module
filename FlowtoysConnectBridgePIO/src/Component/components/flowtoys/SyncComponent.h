#pragma once

// Learning private groups from existing Flowtoys remotes: while syncing, any
// unknown group sending page 2 / mode 1 is added as the next "groupN".
//   sync.start [timeout seconds]    sync.stop    sync.clear    sync.list
//   sync.active (feedback)          sync.groups  (feedback, number of private groups)
class SyncComponent : public Component
{
public:
    SyncComponent() : Component("sync") {}

    bool active = false;
    float timeout = 0;
    int groups = 0;

    void setupInternal() override;
    void updateInternal() override;
    void onParamChanged(ParamInfo *p) override;
    bool handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs) override;

    void start(float timeoutSeconds);
    void stop();

private:
    uint32_t timeAtStart = 0;
};
