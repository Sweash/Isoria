// SDL2 is the desktop transport for a single RGBA framebuffer. No game state
// crosses this boundary. Load the runtime at startup so the SDK isn't required.
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
static HMODULE sdl;
#define LOAD(name) GetProcAddress(sdl, name)
#else
#include <dlfcn.h>
static void *sdl;
#define LOAD(name) dlsym(sdl, name)
#endif

enum {
    WIDTH = 1280, HEIGHT = 800, PITCH = WIDTH * 4, BYTES = HEIGHT * PITCH,
    SCANCODES = 512, BUTTONS = 21,
    INIT_VIDEO = 0x20, INIT_GAMECONTROLLER = 0x2000,
    CENTER = 0x2fff0000, RESIZABLE = 0x20, HIGHDPI = 0x2000,
    FULLSCREEN = 0x1001, F11 = 68,
    RENDER_SOFTWARE = 1, RENDER_ACCELERATED = 2,
    ABGR8888 = 0x16762004, STREAMING = 1,
    QUIT = 0x100, WINDOW = 0x200, FOCUS_LOST = 13, WINDOW_CLOSE = 14,
    KEY_DOWN = 0x300, KEY_UP, MOTION = 0x400, MOUSE_DOWN, MOUSE_UP,
    BUTTON_DOWN = 0x651, BUTTON_UP, DEVICE_ADDED, DEVICE_REMOVED
};

// Stable SDL2 public event layouts (SDL_events.h), limited to fields consumed.
typedef union {
    uint32_t type;
    struct { uint32_t type, tick, id; uint8_t event; } window;
    struct { uint32_t type, tick, id; uint8_t state, repeat, pad[2]; int32_t code; } key;
    struct { uint32_t type, tick, id, mouse, buttons; int32_t x, y; } motion;
    struct { uint32_t type, tick, id, mouse; uint8_t button, state, clicks, pad; int32_t x, y; } mouse;
    struct { uint32_t type, tick; int32_t id; uint8_t button; } pad;
    uint64_t padding[7];
} Event;

#define SDL2_API(X) \
    X(void, SetMainReady, (void)) \
    X(int, Init, (uint32_t)) \
    X(void, Quit, (void)) \
    X(const char *, GetError, (void)) \
    X(void *, CreateWindow, (const char *, int, int, int, int, uint32_t)) \
    X(void, DestroyWindow, (void *)) \
    X(int, SetWindowFullscreen, (void *, uint32_t)) \
    X(int, SetHint, (const char *, const char *)) \
    X(void *, CreateRenderer, (void *, int, uint32_t)) \
    X(int, RenderSetLogicalSize, (void *, int, int)) \
    X(int, RenderClear, (void *)) \
    X(int, RenderCopy, (void *, void *, const void *, const void *)) \
    X(void, RenderPresent, (void *)) \
    X(void, DestroyRenderer, (void *)) \
    X(void *, CreateTexture, (void *, uint32_t, int, int, int)) \
    X(int, UpdateTexture, (void *, const void *, const void *, int)) \
    X(void, DestroyTexture, (void *)) \
    X(int, PollEvent, (Event *)) \
    X(int, NumJoysticks, (void)) \
    X(int, IsGameController, (int)) \
    X(void *, GameControllerOpen, (int)) \
    X(int, GameControllerGetAttached, (void *)) \
    X(int16_t, GameControllerGetAxis, (void *, int)) \
    X(uint8_t, GameControllerGetButton, (void *, int)) \
    X(void, GameControllerClose, (void *)) \
    X(void *, GameControllerGetJoystick, (void *)) \
    X(int32_t, JoystickInstanceID, (void *)) \
    X(uint64_t, GetPerformanceCounter, (void)) \
    X(uint64_t, GetPerformanceFrequency, (void)) \
    X(void, Delay, (uint32_t)) \
    X(void *, CreateRGBSurfaceFrom, (void *, int, int, int, int, uint32_t, uint32_t, uint32_t, uint32_t)) \
    X(void *, RWFromFile, (const char *, const char *)) \
    X(int, SaveBMP_RW, (void *, void *, int)) \
    X(void, FreeSurface, (void *))

#define DECLARE(result, name, args) static result (*sdl_##name) args;
SDL2_API(DECLARE)

static bool load_sdl(void) {
#ifdef _WIN32
    sdl = LoadLibraryExW(L"SDL2.dll", NULL, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
#else
    sdl = dlopen("libSDL2-2.0.so.0", RTLD_NOW | RTLD_LOCAL);
#endif
    if (!sdl) {
        fprintf(stderr, "Isoria needs the SDL2 runtime (Linux libSDL2-2.0.so.0 or Windows SDL2.dll).\n");
        return false;
    }
#define BIND(result, name, args) \
    sdl_##name = (result (*) args) LOAD("SDL_" #name); \
    if (!sdl_##name) { fprintf(stderr, "Missing SDL_" #name "\n"); return false; }
    SDL2_API(BIND)
    return true;
}

static struct {
    void *window, *renderer, *texture, *pad;
    int32_t pad_id;
    int mx, my, drag_buttons;
    uint64_t last, deadline, hz, frames, limit;
    const char *capture;
    uint8_t *saved;
    bool stopped, fullscreen;
} host;

static void connect_controller(void) {
    if (host.pad && !sdl_GameControllerGetAttached(host.pad)) {
        sdl_GameControllerClose(host.pad);
        host.pad = NULL;
    }
    int count = sdl_NumJoysticks();
    for (int i = 0; !host.pad && i < count; ++i) {
        if (sdl_IsGameController(i)) {
            host.pad = sdl_GameControllerOpen(i);
            if (host.pad) host.pad_id = sdl_JoystickInstanceID(sdl_GameControllerGetJoystick(host.pad));
        }
    }
}

void isoria_close(void) {
    if (host.saved && host.frames) {
        void *surface = sdl_CreateRGBSurfaceFrom(host.saved, WIDTH, HEIGHT, 32, PITCH,
                                            0xff, 0xff00, 0xff0000, 0xff000000);
        void *dst = surface ? sdl_RWFromFile(host.capture, "wb") : NULL;
        if (!dst || sdl_SaveBMP_RW(surface, dst, 1) != 0)
            fprintf(stderr, "Isoria capture failed: %s\n", sdl_GetError());
        if (surface) sdl_FreeSurface(surface);
    }
    free(host.saved);
    if (host.pad) sdl_GameControllerClose(host.pad);
    if (host.texture) sdl_DestroyTexture(host.texture);
    if (host.renderer) sdl_DestroyRenderer(host.renderer);
    if (host.window) sdl_DestroyWindow(host.window);
    sdl_Quit();
    memset(&host, 0, sizeof host);
}

bool isoria_open(void) {
    if (!sdl && !load_sdl()) return false;
    sdl_SetMainReady();
    if (sdl_Init(INIT_VIDEO | INIT_GAMECONTROLLER) < 0) goto fail;
    host.window = sdl_CreateWindow("Isoria", CENTER, CENTER, WIDTH, HEIGHT, RESIZABLE | HIGHDPI);
    if (!host.window) goto fail;
    host.renderer = sdl_CreateRenderer(host.window, -1, RENDER_ACCELERATED);
    if (!host.renderer) host.renderer = sdl_CreateRenderer(host.window, -1, RENDER_SOFTWARE);
    if (!host.renderer || sdl_RenderSetLogicalSize(host.renderer, WIDTH, HEIGHT) != 0) goto fail;
    // Smooth scaling. Without it, a 1080p window doubles only some of the pixels.
    sdl_SetHint("SDL_RENDER_SCALE_QUALITY", "1");
    host.texture = sdl_CreateTexture(host.renderer, ABGR8888, STREAMING, WIDTH, HEIGHT);
    if (!host.texture) goto fail;
    connect_controller();
    host.mx = host.my = -1;
    const char *limit = getenv("ISORIA_FRAMES");
    host.limit = limit ? strtoull(limit, NULL, 10) : 0;
    host.capture = getenv("ISORIA_CAPTURE");
    if (host.capture && *host.capture) host.saved = malloc(BYTES);
    host.hz = sdl_GetPerformanceFrequency();
    host.last = host.deadline = sdl_GetPerformanceCounter();
    return true;
fail:
    fprintf(stderr, "Isoria window failed: %s\n", sdl_GetError());
    isoria_close();
    return false;
}

// Must match NativeSample in platform.blood.
typedef struct {
    int64_t mx, my, dx, dy;
    bool click, drag, lost, controller;
    double dt, lx, ly, rx, ry, lt;
} Sample;

static void button(uint8_t *bits, bool active) {
    if (active && !(*bits & 1)) *bits |= 3;
    if (!active && (*bits & 1)) *bits = (*bits & 2) | 4;
}

static double axis(int which) {
    int raw = sdl_GameControllerGetAxis(host.pad, which);
    return raw / (raw < 0 ? 32768.0 : 32767.0);
}

bool isoria_poll(Sample *sample, uint8_t *keys, size_t count) {
    if (!host.window || host.stopped || count < SCANCODES + BUTTONS ||
        (host.limit && host.frames >= host.limit)) return false;
    memset(sample, 0, sizeof *sample);
    uint64_t now = sdl_GetPerformanceCounter();
    sample->dt = host.frames ? (double)(now - host.last) / host.hz : 1.0 / 60;
    host.last = now;
    for (size_t i = 0; i < count; i++) keys[i] &= 1;
    Event e;
    while (sdl_PollEvent(&e)) {
        switch (e.type) {
        case QUIT: return false;
        case WINDOW:
            if (e.window.event == WINDOW_CLOSE) return false;
            if (e.window.event == FOCUS_LOST) {
                sample->lost = true;
                host.drag_buttons = 0;
                memset(keys, 0, count);
            }
            break;
        case KEY_UP:
        case KEY_DOWN:
            // F11 belongs to the window, so it never reaches the key bindings.
            if (e.key.code == F11) {
                if (e.type == KEY_DOWN && !e.key.repeat &&
                    sdl_SetWindowFullscreen(host.window, host.fullscreen ? 0 : FULLSCREEN) == 0)
                    host.fullscreen = !host.fullscreen;
                break;
            }
            if (!e.key.repeat && (unsigned)e.key.code < SCANCODES)
                button(keys + e.key.code, e.type == KEY_DOWN);
            break;
        case MOTION:
            // SDL converts event coordinates to our logical resolution, including
            // letterboxing and high-DPI scaling. Do not apply a second transform.
            sample->dx += e.motion.x - host.mx;
            sample->dy += e.motion.y - host.my;
            host.mx = e.motion.x;
            host.my = e.motion.y;
            break;
        case MOUSE_DOWN:
        case MOUSE_UP:
            host.mx = e.mouse.x;
            host.my = e.mouse.y;
            if (e.mouse.button == 1 && e.type == MOUSE_DOWN) {
                sample->click = true;
                sample->mx = host.mx;
                sample->my = host.my;
            } else if (e.mouse.button == 2 || e.mouse.button == 3) {
                int bit = 1 << e.mouse.button;
                if (e.type == MOUSE_DOWN) {
                    host.drag_buttons |= bit;
                    sample->dx = sample->dy = 0;
                } else host.drag_buttons &= ~bit;
            }
            break;
        case DEVICE_ADDED:
        case DEVICE_REMOVED:
            connect_controller();
            break;
        case BUTTON_UP:
        case BUTTON_DOWN:
            if (host.pad && e.pad.id == host.pad_id && e.pad.button < BUTTONS)
                button(keys + SCANCODES + e.pad.button, e.type == BUTTON_DOWN);
            break;
        }
    }
    if (!sample->click) {
        sample->mx = host.mx;
        sample->my = host.my;
    }
    sample->drag = host.drag_buttons != 0;
    sample->controller = host.pad != NULL;
    for (int i = 0; i < BUTTONS; i++)
        button(keys + SCANCODES + i, host.pad && sdl_GameControllerGetButton(host.pad, i));
    if (host.pad) {
        sample->lx = axis(0);
        sample->ly = axis(1);
        sample->rx = axis(2);
        sample->ry = axis(3);
        sample->lt = axis(4);
    }
    return true;
}

void isoria_present(const uint8_t *rgba, size_t size) {
    if (size != BYTES || !host.texture ||
        sdl_UpdateTexture(host.texture, NULL, rgba, PITCH) != 0 ||
        sdl_RenderClear(host.renderer) != 0 ||
        sdl_RenderCopy(host.renderer, host.texture, NULL, NULL) != 0) {
        fprintf(stderr, "Isoria presentation failed: %s\n", size != BYTES ? "expected 1280x800 RGBA" : sdl_GetError());
        host.stopped = true;
        return;
    }
    if (host.saved) memcpy(host.saved, rgba, BYTES);
    sdl_RenderPresent(host.renderer);
    host.frames++;

    // A soft 60 Hz cap independent of the display's refresh rate. Rebase the
    // deadline after a long frame rather than repeatedly trying to catch up.
    host.deadline += host.hz / 60;
    uint64_t now = sdl_GetPerformanceCounter();
    if (now < host.deadline) {
        uint64_t ms = ((host.deadline - now) * 1000 + host.hz / 2) / host.hz;
        if (ms) sdl_Delay((uint32_t)ms);
    } else if (now - host.deadline > host.hz / 60) host.deadline = now;
}
