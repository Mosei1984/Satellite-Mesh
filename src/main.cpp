#include <Arduino.h>
#include "scheduler.h"

void setup(){
  Serial.begin(115200);
  delay(50);
  Serial.println("\n=== SATELLITE BOOT ===");
  schedulerSetup();
}

void loop(){
  // Der Scheduler macht exakt EIN Duty-Cycle und versetzt den ESP in Deep-Sleep.
  // Im Normalfall sollten wir hier nie landen – Fallback für Entwicklungsmodus.
  schedulerLoop();
  delay(1000);
}
