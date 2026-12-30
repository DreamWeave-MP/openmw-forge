#include <SDL.h>
#include <SDL_syswm.h>
#include <cstdio>
#include <dlfcn.h>
#include <string_view>

bool checkXInput(SDL_Window* window)
{
    SDL_SysWMinfo info{};
    SDL_VERSION(&info.version);
    if (!SDL_GetWindowWMInfo(window, &info) || info.subsystem != SDL_SYSWM_X11)
        return false;

    void* xi = dlopen("libXi.so.6", RTLD_NOW | RTLD_NOLOAD);
    if (!xi)
        return std::fprintf(stderr, "SDL X11 did not load libXi.so.6 for XInput2\n"), false;

    // SDL already negotiated XInput on its connection. A second request
    // with a different version can return BadValue, so use a fresh one.
    void* x11 = dlopen("libX11.so.6", RTLD_NOW | RTLD_NOLOAD);
    const auto openDisplay = x11 ? reinterpret_cast<Display* (*)(const char*)>(dlsym(x11, "XOpenDisplay")) : nullptr;
    const auto closeDisplay = x11 ? reinterpret_cast<int (*)(Display*)>(dlsym(x11, "XCloseDisplay")) : nullptr;
    Display* display = openDisplay && closeDisplay ? openDisplay(nullptr) : nullptr;
    const auto queryVersion = reinterpret_cast<int (*)(Display*, int*, int*)>(dlsym(xi, "XIQueryVersion"));
    int major = 2;
    int minor = 0;
    const bool available = display && queryVersion && queryVersion(display, &major, &minor) == 0 && major >= 2;
    if (available)
        std::printf("PASS SDL XInput %d.%d\n", major, minor);
    else
        std::fprintf(stderr, "SDL X11 display does not provide XInput2\n");
    if (display)
        closeDisplay(display);
    if (x11)
        dlclose(x11);
    dlclose(xi);
    return available;
}

bool checkXcursor()
{
    void* cursor = dlopen("libXcursor.so.1", RTLD_NOW | RTLD_NOLOAD);
    if (!cursor)
        return std::fprintf(stderr, "SDL X11 did not load libXcursor.so.1\n"), false;
    dlclose(cursor);
    return true;
}

int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        return std::fprintf(stderr, "SDL video: %s\n", SDL_GetError()), 1;
    const char* driver = SDL_GetCurrentVideoDriver();
    auto window = SDL_CreateWindow("Forge probe", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        64, 64, SDL_WINDOW_HIDDEN);
    auto cursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_ARROW);
    const bool ready = driver && std::string_view(driver) == argv[1] && window && cursor;
    const bool okay = ready && (std::string_view(driver) != "x11" || (checkXInput(window) && checkXcursor()));
    if (!ready)
        std::fprintf(stderr, "SDL expected %s, got %s: %s\n", argv[1], driver ? driver : "none", SDL_GetError());
    if (okay)
        std::printf("PASS SDL %s window and cursor\n", driver);
    SDL_FreeCursor(cursor);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return okay ? 0 : 1;
}
