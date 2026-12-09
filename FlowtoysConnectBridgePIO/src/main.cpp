#include "UnityIncludes.h"

RootComponent root;

void setup()
{
    root.setup();
    root.init();

#ifdef USE_LOOP_WATCHDOG
    // Reboot if loop() ever stops returning (default task watchdog timeout, 5 s).
    enableLoopWDT();
#endif

    DBG("Bridge is ready");
}

void loop()
{
    root.update();
}
