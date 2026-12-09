#define BLE_SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E" // UART service UUID
#define BLE_CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

namespace
{
    class BridgeServerCallbacks : public BLEServerCallbacks
    {
    public:
        BridgeServerCallbacks(BLEComponent *c) : component(c) {}
        BLEComponent *component;
        void onConnect(BLEServer *) override { component->onConnectionChanged(true); }
        void onDisconnect(BLEServer *) override { component->onConnectionChanged(false); }
    };

    class BridgeRxCallbacks : public BLECharacteristicCallbacks
    {
    public:
        BridgeRxCallbacks(BLEComponent *c) : component(c) {}
        BLEComponent *component;
        void onWrite(BLECharacteristic *characteristic) override { component->onWrite(String(characteristic->getValue().c_str())); }
    };
}

void BLEComponent::setupInternal()
{
    addEnabledParam();
    addParam("connected", ParamType::Bool, &connected, PFeedback | PReadOnly);
}

bool BLEComponent::initInternal()
{
    if (!enabled) return true;

    queue = xQueueCreate(BLE_QUEUE_LENGTH, sizeof(Message));

    String bleName = "FlowConnect " + SettingsComponent::instance->deviceName;
    BLEDevice::init(bleName.c_str());

    server = BLEDevice::createServer();
    server->setCallbacks(new BridgeServerCallbacks(this));

    BLEService *service = server->createService(BLE_SERVICE_UUID);

    txCharacteristic = service->createCharacteristic(BLE_CHARACTERISTIC_UUID_TX, BLECharacteristic::PROPERTY_NOTIFY);
    txCharacteristic->addDescriptor(new BLE2902());

    BLECharacteristic *rx = service->createCharacteristic(BLE_CHARACTERISTIC_UUID_RX, BLECharacteristic::PROPERTY_WRITE);
    rx->setCallbacks(new BridgeRxCallbacks(this));

    service->start();
    server->getAdvertising()->start();
    NDBG("advertising as " + bleName);
    return true;
}

void BLEComponent::onWrite(const String &text)
{
    if (queue == nullptr) return;
    Message m;
    strlcpy(m.text, text.c_str(), sizeof(m.text));
    xQueueSend(queue, &m, 0);
}

void BLEComponent::onConnectionChanged(bool isConnected)
{
    connectedFlag = isConnected;
}

void BLEComponent::updateInternal()
{
    if (queue == nullptr) return;

    Message m;
    while (xQueueReceive(queue, &m, 0) == pdTRUE)
    {
        // A write may contain several lines
        String text(m.text);
        int start = 0;
        while (start < (int)text.length())
        {
            int nl = text.indexOf('\n', start);
            String line = nl < 0 ? text.substring(start) : text.substring(start, nl);
            line.trim();
            if (line.length() > 0) CommunicationComponent::instance->processLine(line, CommunicationComponent::SourceBLE);
            if (nl < 0) break;
            start = nl + 1;
        }
    }

    if (connectedFlag != connected)
    {
        set(connected, (bool)connectedFlag);
        timeAtDisconnect = connected ? 0 : millis();
    }

    // Restart advertising shortly after a disconnect, without blocking loop().
    if (!connected && timeAtDisconnect != 0 && elapsed(timeAtDisconnect, 500))
    {
        server->startAdvertising();
        timeAtDisconnect = 0;
    }
}

void BLEComponent::send(const String &line)
{
    if (!connected || txCharacteristic == nullptr) return;
    String l = line + "\n";
    txCharacteristic->setValue((uint8_t *)l.c_str(), l.length());
    txCharacteristic->notify();
}
