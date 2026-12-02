#pragma once

enum display_message { NEXT_SCENE = 1, RGB_CHANGE, BT_PROFILE, OUTPUT, DISPLAY_MSG_CAPS_LOCK };

#include <stdbool.h>
bool display_uses_ble(void);
