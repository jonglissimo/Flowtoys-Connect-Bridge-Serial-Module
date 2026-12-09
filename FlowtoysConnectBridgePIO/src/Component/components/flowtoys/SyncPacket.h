#pragma once

// Flowtoys Connect radio packet (nRF24, 250 kbps, channel 2, 3 byte address).
#pragma pack(push, 1) // keep the exact over-the-air layout
struct SyncPacket
{
    uint16_t groupID; // byte-swapped group id
    uint32_t padding; // sequence number, props apply a packet when it changes
    uint8_t lfo[4];
    uint8_t global_hue;
    uint8_t global_sat;
    uint8_t global_val;
    uint8_t global_speed;
    uint8_t global_density;
    uint8_t lfo_active : 1;
    uint8_t hue_active : 1;
    uint8_t sat_active : 1;
    uint8_t val_active : 1;
    uint8_t speed_active : 1;
    uint8_t density_active : 1;
    uint8_t reserved[2];
    uint8_t page; // 0-based
    uint8_t mode; // 0-based
    uint8_t adjust_active : 1;
    uint8_t wakeup : 1;
    uint8_t poweroff : 1;
    uint8_t force_reload : 1;
    uint8_t save : 1;
    uint8_t _delete : 1;
    uint8_t alternate : 1;
};
#pragma pack(pop)

static_assert(sizeof(SyncPacket) <= 32, "SyncPacket must fit in one nRF24 payload");

inline uint16_t swapGroupID(uint16_t id) { return (uint16_t)(((id & 0xff) << 8) | ((id >> 8) & 0xff)); }
