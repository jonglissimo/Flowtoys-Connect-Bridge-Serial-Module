#pragma once

#define BLE_MESSAGE_SIZE 128
#define BLE_QUEUE_LENGTH 8

// Nordic UART style BLE service using the serial text format. Received lines
// are queued from the Bluetooth task and processed in loop(); replies are sent
// as notifications on the TX characteristic.
class BLEComponent : public Component
{
public:
    BLEComponent() : Component("ble") {}

    bool connected = false;

    void setupInternal() override;
    bool initInternal() override;
    void updateInternal() override;

    void send(const String &line);

    // Called from the BLE task
    void onWrite(const String &text);
    void onConnectionChanged(bool isConnected);

private:
    struct Message
    {
        char text[BLE_MESSAGE_SIZE];
    };

    BLEServer *server = nullptr;
    BLECharacteristic *txCharacteristic = nullptr;
    QueueHandle_t queue = nullptr;
    volatile bool connectedFlag = false;
    uint32_t timeAtDisconnect = 0;
};
