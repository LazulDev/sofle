#pragma once

enum display_message { NEXT_SCENE = 1, RGB_CHANGE, BT_PROFILE, OUTPUT, DISPLAY_MSG_CAPS_LOCK, SIG_UPDATE };

enum display_signal { SIG_UNKNOWN, SIG_USB, SIG_BT, SIG_BT_OFFLINE, SIG_BT_OPEN };

enum display_signal display_current_signal(void);
