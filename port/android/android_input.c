/**
 * Android touch overlay's native side (SDL3).
 *
 * Java publishes six axes and fifteen buttons as atomics.  This file owns the
 * single SDL3 virtual gamepad they drive: attach/detach and every
 * SDL_SetJoystickVirtual* call happen from portAndroidInputPump(), which
 * input_pc.c runs on the game thread before the pad merge.  No SDL call is
 * made from the Android UI thread.
 *
 * The virtual pad has SDL_JOYSTICK_TYPE_GAMEPAD, so SDL3 synthesises a
 * standard gamepad mapping automatically (button/axis indices below follow
 * SDL_GAMEPAD_BUTTON_* / SDL_GAMEPAD_AXIS_* bit order).  That lets the
 * existing layout, deadzone, stick mode, twin-stick and rebinding code treat
 * touch exactly like a real pad.
 *
 * Build note: port/src/input_pc.c must stay in the Android target.  Physical
 * Retroid/Bluetooth/USB pads are still owned by that backend; this file only
 * adds the virtual controller and the hooks it calls.
 */
#include <jni.h>
#include <ultra64.h>
#include <SDL3/SDL.h>

#include "input_android.h"
#include "port_console.h"

unsigned int g_PortRaphnetPolls = 0;

/* Keep in step with AndroidInput.java and TouchControlsView.java. */
#define AINPUT_AXIS_LEFT_X        0
#define AINPUT_AXIS_LEFT_Y        1
#define AINPUT_AXIS_RIGHT_X       2
#define AINPUT_AXIS_RIGHT_Y       3
#define AINPUT_AXIS_TRIGGER_LEFT  4
#define AINPUT_AXIS_TRIGGER_RIGHT 5
#define AINPUT_AXIS_COUNT         6

#define AINPUT_BUTTON_A            0
#define AINPUT_BUTTON_B            1
#define AINPUT_BUTTON_X            2
#define AINPUT_BUTTON_Y            3
#define AINPUT_BUTTON_BACK         4
#define AINPUT_BUTTON_GUIDE        5
#define AINPUT_BUTTON_START        6
#define AINPUT_BUTTON_L3           7
#define AINPUT_BUTTON_R3           8
#define AINPUT_BUTTON_LB           9
#define AINPUT_BUTTON_RB          10
#define AINPUT_BUTTON_DPAD_UP     11
#define AINPUT_BUTTON_DPAD_DOWN   12
#define AINPUT_BUTTON_DPAD_LEFT   13
#define AINPUT_BUTTON_DPAD_RIGHT  14
#define AINPUT_BUTTON_COUNT       15

/* UI thread -> game thread.  GCC/Clang atomics keep this C11/NDK-clean. */
static volatile int s_WantActive;
static volatile int s_Axis[AINPUT_AXIS_COUNT] = {
    0, 0, 0, 0, -32768, -32768
};
static volatile unsigned int s_Buttons;

/* Game-thread only. */
static SDL_Joystick *s_Joy;
static SDL_Gamepad *s_Ctrl;
static SDL_JoystickID s_Instance; /* 0 = detached (SDL3 invalid ID is 0) */
static int s_Shutdown;
static Uint64 s_AttachRetryAt;
static Sint16 s_ShadowAxis[AINPUT_AXIS_COUNT];
static unsigned int s_ShadowButtons;

static int inputActive(void)
{
    return __atomic_load_n(&s_WantActive, __ATOMIC_ACQUIRE) != 0;
}

static void inputSetNeutral(void)
{
    int i;

    for (i = 0; i < AINPUT_AXIS_COUNT; i++)
    {
        s_ShadowAxis[i] = (Sint16) ((i >= AINPUT_AXIS_TRIGGER_LEFT) ? -32768 : 0);
        SDL_SetJoystickVirtualAxis(s_Joy, i, s_ShadowAxis[i]);
    }
    for (i = 0; i < AINPUT_BUTTON_COUNT; i++)
    {
        SDL_SetJoystickVirtualButton(s_Joy, i, false);
    }
    s_ShadowButtons = 0;
}

static int inputAttach(void)
{
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);

    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = AINPUT_AXIS_COUNT;
    desc.nbuttons = AINPUT_BUTTON_COUNT;
    desc.nhats = 0;
    desc.vendor_id = 0x1209;
    desc.product_id = 0x4d54;
    desc.name = "Midas Touch";
    /* SDL3 assigns virtual button/axis indices in ascending mask bit order;
     * AINPUT_BUTTON_* and AINPUT_AXIS_* above match that order exactly. */
    desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_SOUTH)
                     | (1u << SDL_GAMEPAD_BUTTON_EAST)
                     | (1u << SDL_GAMEPAD_BUTTON_WEST)
                     | (1u << SDL_GAMEPAD_BUTTON_NORTH)
                     | (1u << SDL_GAMEPAD_BUTTON_BACK)
                     | (1u << SDL_GAMEPAD_BUTTON_GUIDE)
                     | (1u << SDL_GAMEPAD_BUTTON_START)
                     | (1u << SDL_GAMEPAD_BUTTON_LEFT_STICK)
                     | (1u << SDL_GAMEPAD_BUTTON_RIGHT_STICK)
                     | (1u << SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)
                     | (1u << SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)
                     | (1u << SDL_GAMEPAD_BUTTON_DPAD_UP)
                     | (1u << SDL_GAMEPAD_BUTTON_DPAD_DOWN)
                     | (1u << SDL_GAMEPAD_BUTTON_DPAD_LEFT)
                     | (1u << SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_LEFTX)
                   | (1u << SDL_GAMEPAD_AXIS_LEFTY)
                   | (1u << SDL_GAMEPAD_AXIS_RIGHTX)
                   | (1u << SDL_GAMEPAD_AXIS_RIGHTY)
                   | (1u << SDL_GAMEPAD_AXIS_LEFT_TRIGGER)
                   | (1u << SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);

    s_Instance = SDL_AttachVirtualJoystick(&desc);
    if (s_Instance == 0)
    {
        portConLogf("ge: input: touch virtual controller attach failed: %s\n",
                SDL_GetError());
        return 0;
    }
    s_Ctrl = SDL_OpenGamepad(s_Instance);
    if (s_Ctrl == NULL)
    {
        portConLogf("ge: input: touch virtual controller open failed: %s\n",
                SDL_GetError());
        SDL_DetachVirtualJoystick(s_Instance);
        s_Instance = 0;
        return 0;
    }
    s_Joy = SDL_OpenJoystick(s_Instance);
    if (s_Joy == NULL)
    {
        portConLogf("ge: input: touch virtual joystick open failed: %s\n",
                SDL_GetError());
        SDL_CloseGamepad(s_Ctrl);
        s_Ctrl = NULL;
        SDL_DetachVirtualJoystick(s_Instance);
        s_Instance = 0;
        return 0;
    }
    inputSetNeutral();
    SDL_UpdateJoysticks();
    portConLogf("ge: input: touch virtual controller attached (%s, id=%u)\n",
            SDL_GetGamepadName(s_Ctrl) ? SDL_GetGamepadName(s_Ctrl) : "Midas Touch",
            (unsigned) s_Instance);
    /* Let input_pc.c put it in a player slot (or keep it supplemental when a
     * physical pad already owns player 1). */
    portAndroidInputDevicesChanged();
    SDL_UpdateJoysticks();
    return 1;
}

static void inputDetach(void)
{
    if (s_Joy == NULL && s_Ctrl == NULL && s_Instance == 0)
    {
        return;
    }
    if (s_Instance != 0)
    {
        portAndroidInputForgetVirtual();
    }
    if (s_Ctrl != NULL)
    {
        SDL_CloseGamepad(s_Ctrl);
        s_Ctrl = NULL;
    }
    if (s_Joy != NULL)
    {
        SDL_CloseJoystick(s_Joy);
        s_Joy = NULL;
    }
    if (s_Instance != 0)
    {
        SDL_DetachVirtualJoystick(s_Instance);
        s_Instance = 0;
    }
    s_ShadowButtons = 0;
    portAndroidInputDevicesChanged();
}

void portAndroidInputInit(void)
{
    portAndroidInputReset();
    s_Shutdown = 0;
    s_AttachRetryAt = 0;
    portConLogf("ge: input: Android touch bridge ready (SDL3)\n");
}

void portAndroidInputPump(void)
{
    int i;
    unsigned int buttons;
    int axes[AINPUT_AXIS_COUNT];
    int changed = 0;

    if (s_Shutdown)
    {
        return;
    }
    if (!inputActive())
    {
        if (s_Joy != NULL || s_Instance != 0)
        {
            inputDetach();
        }
        return;
    }
    if (s_Joy == NULL)
    {
        const Uint64 now = SDL_GetTicks();

        if (s_AttachRetryAt != 0 && now < s_AttachRetryAt)
        {
            return;
        }
        s_AttachRetryAt = now + 1000u;
        if (!inputAttach())
        {
            return;
        }
        s_AttachRetryAt = 0;
        changed = 1;
    }

    for (i = 0; i < AINPUT_AXIS_COUNT; i++)
    {
        axes[i] = __atomic_load_n(&s_Axis[i], __ATOMIC_RELAXED);
        if (axes[i] < -32768) axes[i] = -32768;
        if (axes[i] > 32767) axes[i] = 32767;
    }
    buttons = __atomic_load_n(&s_Buttons, __ATOMIC_RELAXED);

    for (i = 0; i < AINPUT_AXIS_COUNT; i++)
    {
        if ((Sint16) axes[i] != s_ShadowAxis[i])
        {
            s_ShadowAxis[i] = (Sint16) axes[i];
            SDL_SetJoystickVirtualAxis(s_Joy, i, s_ShadowAxis[i]);
            changed = 1;
        }
    }
    if (buttons != s_ShadowButtons)
    {
        unsigned int diff = buttons ^ s_ShadowButtons;

        for (i = 0; i < AINPUT_BUTTON_COUNT; i++)
        {
            if (diff & (1u << i))
            {
                SDL_SetJoystickVirtualButton(s_Joy, i, (buttons & (1u << i)) != 0);
            }
        }
        s_ShadowButtons = buttons;
        changed = 1;
    }
    if (changed || portAndroidInputVirtualInSlot())
    {
        SDL_UpdateJoysticks();
    }
}

void portAndroidInputShutdown(void)
{
    if (s_Shutdown)
    {
        return;
    }
    s_Shutdown = 1;
    __atomic_store_n(&s_WantActive, 0, __ATOMIC_RELEASE);
    if (SDL_WasInit(SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD))
    {
        inputDetach();
    }
    s_Joy = NULL;
    s_Ctrl = NULL;
    s_Instance = 0;
}

void portAndroidInputReset(void)
{
    int i;

    for (i = 0; i < AINPUT_AXIS_COUNT; i++)
    {
        __atomic_store_n(&s_Axis[i], (i >= AINPUT_AXIS_TRIGGER_LEFT) ? -32768 : 0,
                __ATOMIC_RELAXED);
    }
    __atomic_store_n(&s_Buttons, 0u, __ATOMIC_RELAXED);
}

SDL_JoystickID portAndroidInputVirtualID(void)
{
    return s_Instance;
}

SDL_Gamepad *portAndroidInputVirtualController(void)
{
    return s_Ctrl;
}

SDL_Joystick *portAndroidInputVirtualJoystick(void)
{
    return s_Joy;
}

int portAndroidInputAxisValue(int axis)
{
    if (axis < 0 || axis >= AINPUT_AXIS_COUNT)
    {
        return 0;
    }
    return __atomic_load_n(&s_Axis[axis], __ATOMIC_RELAXED);
}

unsigned int portAndroidInputButtonMask(void)
{
    return __atomic_load_n(&s_Buttons, __ATOMIC_RELAXED);
}

/* ---- raphnet HID backend is not built for Android ------------------------
 * input_pc.c / input_assign.c still call this interface.  Weak definitions
 * keep the Android link self-contained; physical pads arrive through SDL3.
 */
#if defined(__ANDROID__)
__attribute__((weak)) s32 portRaphnetAvailable(void) { return 0; }
__attribute__((weak)) const char *portRaphnetName(void) { return "raphnet (unavailable on Android)"; }
__attribute__((weak)) s32 portRaphnetPoll(s32 chan, u16 *btn, s8 *x, s8 *y)
{
    (void) chan;
    (void) btn;
    (void) x;
    (void) y;
    return 0;
}
__attribute__((weak)) s32 portRaphnetPeek(s32 chan) { (void) chan; return 0; }
__attribute__((weak)) void portRaphnetProbeMode(void) { }
__attribute__((weak)) s32 portRaphnetRumble(s32 chan, s32 on)
{
    (void) chan;
    (void) on;
    return 0;
}
#endif

/* ---- JNI: UI thread only touches atomics -------------------------------- */

JNIEXPORT void JNICALL
Java_org_midas_android_AndroidInput_setAxisNative(JNIEnv *env, jclass cls, jint axis, jfloat value)
{
    int v;

    (void) env;
    (void) cls;
    if (axis < 0 || axis >= AINPUT_AXIS_COUNT)
    {
        return;
    }
    if (value != value)   /* NaN from a stray Java call */
    {
        value = 0.0f;
    }
    if (axis >= AINPUT_AXIS_TRIGGER_LEFT)
    {
        if (value < 0.0f) value = 0.0f;
        if (value > 1.0f) value = 1.0f;
        v = -32768 + (int) (value * 65535.0f + 0.5f);
    }
    else
    {
        if (value < -1.0f) value = -1.0f;
        if (value > 1.0f) value = 1.0f;
        v = (int) (value * 32767.0f);
    }
    __atomic_store_n(&s_Axis[axis], v, __ATOMIC_RELAXED);
}

JNIEXPORT void JNICALL
Java_org_midas_android_AndroidInput_setButtonNative(JNIEnv *env, jclass cls, jint button, jboolean pressed)
{
    (void) env;
    (void) cls;
    if (button < 0 || button >= AINPUT_BUTTON_COUNT)
    {
        return;
    }
    if (pressed)
    {
        __atomic_fetch_or(&s_Buttons, 1u << button, __ATOMIC_RELAXED);
    }
    else
    {
        __atomic_fetch_and(&s_Buttons, ~(1u << button), __ATOMIC_RELAXED);
    }
}

JNIEXPORT void JNICALL
Java_org_midas_android_AndroidInput_resetNative(JNIEnv *env, jclass cls)
{
    (void) env;
    (void) cls;
    portAndroidInputReset();
}

JNIEXPORT void JNICALL
Java_org_midas_android_AndroidInput_setTouchActiveNative(JNIEnv *env, jclass cls, jboolean active)
{
    (void) env;
    (void) cls;
    if (!active) portAndroidInputReset();
    __atomic_store_n(&s_WantActive, active ? 1 : 0, __ATOMIC_RELEASE);
}
