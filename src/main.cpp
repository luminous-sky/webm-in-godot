#include <iostream>

#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_events.h>


using std::cout;


const int DEFAULT_WIDTH = 480;
const int DEFAULT_HEIGHT = 360;


int main(int argc, char **argv) {
    // Get file from arguments temporarily
    if (argc != 2) {
        cout << "Usage:\n";
        cout << "\t./out\tvideo.webm\n";
        return 0;
    }

    char *video = argv[1];


    if (!SDL_Init(SDL_INIT_VIDEO)) {
        cout << "Failed to initialize SDL\n";
        return 1;
    }

    SDL_Window *window{nullptr};
    SDL_Renderer *renderer{nullptr};
    
    SDL_CreateWindowAndRenderer("WEBM Decoder", DEFAULT_WIDTH, DEFAULT_HEIGHT, 0, &window, &renderer);
    if (!window || !renderer) {
        cout << "Failed to create SDL window and renderer\n";
        return 1;
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);

    
    // Keep window open
    bool exiting = false;
    SDL_Event event{};

    while (true) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    exiting = true;
                    break;
            }

            if (exiting) break;
        }

        if (exiting) break;
    }


    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
