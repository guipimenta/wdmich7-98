/*****************************************************************************
 * volkeys.h - Keyboard volume up/down keys on Windows 98/Me.
 *****************************************************************************
 * On the ThinkPad T61 the firmware only handles mute. Volume up and down reach
 * the PC as plain keyboard scancodes (E0 30 and E0 2E), which Windows 98 drops
 * because it has no virtual keys for them. The keyboard VxD (VKD) can watch for
 * them instead: they are registered as system-wide hot keys.
 */

#ifndef _VOLKEYS_H_
#define _VOLKEYS_H_

#include "portcls.h"

namespace VolumeKeys {
	// Registers the hot keys. FALSE on Windows 2000/XP, which have no VxDs, or
	// if VKD refuses. Call at PASSIVE_LEVEL.
	BOOLEAN Hook(void);

	// Removes the hot keys. Must be called before the driver is unloaded.
	VOID Unhook(void);

	// Key presses (and auto-repeats) since the last call: up minus down.
	LONG TakeSteps(void);
}

#endif // _VOLKEYS_H_
