#pragma once

#define GROUP_REPEAT_COUNT 5       // times a changed packet is re-sent
#define GROUP_POWER_REPEAT_COUNT 10 // times a wake up / power off packet is re-sent

class RadioComponent;

// One Flowtoys group (a public colour group or a synced private group).
//
// Parameters (page / mode are 1-based, everything else 0..1):
//   page, mode, adjust, hue, saturation, brightness, speed, density,
//   lfo, lfo1..lfo4, id (read only)
// Commands:
//   pattern <page>,<mode>
//   color <hue>,<saturation>,<brightness>    sets the adjusts and enables adjust
//   rgb <r>,<g>,<b>                          solid colour pattern from RGB 0..1
//   wakeUp, powerOff
//
// A group only transmits after it received its first command, so booting the
// bridge does not override what the props are currently showing.
class GroupComponent : public Component
{
public:
    GroupComponent(const String &name = "group") : Component(name) {}

    int page = 1;
    int mode = 1;
    bool adjust = false;
    float hue = 0;
    float saturation = 1;
    float brightness = 1;
    float speed = 0.5f;
    float density = 0.5f;
    bool lfo = false;
    float lfo1 = 0;
    float lfo2 = 0;
    float lfo3 = 0;
    float lfo4 = 0;
    int id = 0;

    bool isPublic = false;
    bool active = false; // has been commanded, keeps transmitting

    void configure(uint16_t groupID, bool publicGroup);

    void setupInternal() override;
    void onParamChanged(ParamInfo *p) override;
    bool handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs) override;

    void setPattern(int newPage, int newMode);
    void setColor(float h, float s, float v);
    void setRGB(float r, float g, float b);
    void wakeUp();
    void powerOff();

    // Radio
    bool send(RadioComponent &radio, bool force);
    bool updateFromPacket(const SyncPacket &received);

    static void rgbToHsv(float r, float g, float b, float &h, float &s, float &v);

protected:
    SyncPacket packet;
    bool needsRebuild = false;
    int repeatCount = 0;

    void rebuildPacket();
    void markChanged();
};

// "all": setting a parameter or sending a command here applies it to every
// public and private group.
class AllGroupComponent : public GroupComponent
{
public:
    AllGroupComponent() : GroupComponent("all") {}

    bool handleCommandInternal(const String &command, const var *args, int numArgs, const String &rawArgs) override;
};

// "public": container for the five public colour groups.
class PublicGroupsComponent : public Component
{
public:
    static const int count = 5;
    static const char *const names[count];

    PublicGroupsComponent() : Component("public") {}

    GroupComponent groups[count];

    void setupInternal() override;
    GroupComponent *getByID(int groupID);
};
