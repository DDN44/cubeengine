#include <stdio.h>
#include <SDL3/SDL.h>
#include "render.h"

int run = 1;

int main() {
    SDL_Window* window = SDL_CreateWindow("game", 1920, 1080, 0);

    init_render(window);

    while(run)
    {
        SDL_Event event;
        SDL_PollEvent(&event);

        if(event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        {
            run = 0;
        }

        render_draw(window);
    }
    return 0;
}