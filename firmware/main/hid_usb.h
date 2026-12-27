// S22 ga ulanadigan USB qurilma: klaviatura, sichqoncha va sensorli ekran.
#pragma once
#include "actions.h"

void hidStart();
poko::HidSink &hidSink();
int hidState();  // 0: ulanmagan, 1: ishlayapti, 2: S22 uxlayapti
