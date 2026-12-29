#include <SDL.h>
#include <cstdio>
#include <string_view>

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
    const bool okay = driver && std::string_view(driver) == argv[1] && window && cursor;
    if (!okay)
        std::fprintf(stderr, "SDL expected %s, got %s: %s\n", argv[1], driver ? driver : "none", SDL_GetError());
    else
        std::printf("PASS SDL %s window and cursor\n", driver);
    SDL_FreeCursor(cursor);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return okay ? 0 : 1;
}
