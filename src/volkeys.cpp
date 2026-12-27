/*****************************************************************************
 * volkeys.cpp - Keyboard volume up/down keys on Windows 98/Me.
 *****************************************************************************
 * See volkeys.h. VKD calls HotKeyPressed at interrupt time, so it only counts;
 * the topology miniport collects the count and changes the volume.
 */

#include "volkeys.h"
#include "registry.h"

// Second byte of the E0-prefixed scancodes
#define SCAN_VOLUME_UP		0x30
#define SCAN_VOLUME_DOWN	0x2E

// VKD_Define_Hot_Key parameters
#define VKD_EXTENDED_KEY	1		// AH: only with the E0 prefix
#define VKD_CALL_ON_PRESS	0x01	// CL
#define VKD_CALL_ON_REPEAT	0x04	// CL

// VxD service call: INT 20h followed by the service number and the device ID.
// The VMM replaces it with a direct call the first time it runs.
#define VKD_DEVICE_ID		0x0D
#define VKD_DEFINE_HOT_KEY	0x01
#define VKD_REMOVE_HOT_KEY	0x02

#define VKD_CALL(Service) \
	__asm _emit 0xCD \
	__asm _emit 0x20 \
	__asm _emit Service \
	__asm _emit 0x00 \
	__asm _emit VKD_DEVICE_ID \
	__asm _emit 0x00

static LONG g_Steps = 0;
static ULONG g_UpKey = 0;		// VKD hot key handles, 0 = not registered
static ULONG g_DownKey = 0;

#pragma code_seg()

// Called by VKD with EDX = the reference data given to DefineHotKey: +1 or -1.
// VKD saves all registers around the call.
static __declspec(naked) void HotKeyPressed(void)
{
	__asm {
		lock add dword ptr [g_Steps], edx
		ret
	}
}

// Returns the hot key handle, 0 on failure.
static ULONG DefineHotKey(UCHAR ScanCode, LONG Step)
{
	ULONG Handle = 0;

	// The compiler does not see that this is a call, so keep its registers.
	__asm {
		pushad
		mov al, ScanCode
		mov ah, VKD_EXTENDED_KEY
		xor ebx, ebx			// any shift state
		mov cl, VKD_CALL_ON_PRESS or VKD_CALL_ON_REPEAT
		mov esi, offset HotKeyPressed
		mov edx, Step
		xor edi, edi			// no notification time limit
		VKD_CALL(VKD_DEFINE_HOT_KEY)
		jc failed
		mov Handle, eax
	failed:
		popad
	}
	return Handle;
}

static VOID RemoveHotKey(ULONG Handle)
{
	// The compiler does not see that this is a call, so keep its registers.
	__asm {
		pushad
		mov eax, Handle
		VKD_CALL(VKD_REMOVE_HOT_KEY)
		popad
	}
}

BOOLEAN VolumeKeys::Hook(void)
{
	if (Registry::isWin2kOrLater) {
		return FALSE;
	}

	g_Steps = 0;
	g_UpKey = DefineHotKey(SCAN_VOLUME_UP, 1);
	g_DownKey = DefineHotKey(SCAN_VOLUME_DOWN, -1);
	if (g_UpKey == 0 || g_DownKey == 0) {
		Unhook();
		return FALSE;
	}
	return TRUE;
}

VOID VolumeKeys::Unhook(void)
{
	if (g_UpKey != 0) {
		RemoveHotKey(g_UpKey);
		g_UpKey = 0;
	}
	if (g_DownKey != 0) {
		RemoveHotKey(g_DownKey);
		g_DownKey = 0;
	}
}

LONG VolumeKeys::TakeSteps(void)
{
	return InterlockedExchange(&g_Steps, 0);
}
