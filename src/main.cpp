#include <iostream>
#include <cstdio>
#include <string>

#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <webm/file_reader.h>
#include <webm/status.h>
#include <webm/webm_parser.h>

#include "read_handler.hpp"
#include "decode_handler_vpx.hpp"


using std::cout, std::string, std::ifstream;
using namespace webm;


const int DEFAULT_WIDTH = 1280;
const int DEFAULT_HEIGHT = 720;


int main(int argc, char **argv) {
    // Get file from arguments temporarily
    if (argc != 2) {
        cout << "Usage:\n";
        cout << "\t./out\tvideo.webm\n";
        return 0;
    }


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

    SDL_DisplayID displayId = SDL_GetDisplayForWindow(window);
    const SDL_DisplayMode *displayMode = SDL_GetCurrentDisplayMode(displayId);


    // Initialize file readers
    char *videoName = argv[1];
    FILE *video = fopen(videoName, "rb");
    if (!video) {
        cout << "Failed to open " << videoName << "\n";
        return 1;
    }

    FileReader reader{video};
    ReadHandler callback{};
    WebmParser parser{};

    int count = 0;
    Status status{};

    SDL_Surface *frame{nullptr};
    int width{0};
    int height{0};

    while (true) {
        status = parser.Feed(&callback, &reader);

        // Exit early if the video cannot be decoded
        if (count == 0) {
            if (callback.video_found) {
                Video videoElement = callback.video_track.video.value();
                unsigned int videoWidth = videoElement.display_width.value();
                unsigned int videoHeight = videoElement.display_height.value();

                // Frame buffer
                frame = SDL_CreateSurface(videoWidth, videoHeight, SDL_PIXELFORMAT_RGBA32);
                if (!frame) {
                    cout << "Failed to create frame\n";
                    break;
                }

                // Find the largest dimensions which fit on the screen
                int divisor = 1;
                width = videoWidth;
                height = videoHeight;
    
                while (width > displayMode -> w || width > displayMode -> h) {
                    divisor++;
                    width = videoWidth / divisor;
                    height = videoHeight / divisor;
                }
    
                // Update window
                SDL_SetWindowSize(window, width, height);
                SDL_SyncWindow(window);
            }

            if (!callback.decoder || !(callback.decoder -> isInitialized)) {
                cout << "Failed to decode the video's encoded data.\n";
                break;
            }

            if (!callback.audioDecoder || !(callback.audioDecoder -> isInitialized)) {
                cout << "Failed to decode the audio's encoded data.\n";
                break;
            }
        }


        if (frame) {
            // Get frame
            DecodeHandlerVpx *decoderVpx = (DecodeHandlerVpx *) callback.decoder;
            decoderVpx -> dequeueNextFrame();

            unsigned int bufSize = 0;
            unsigned int bufWidth = 0;
            unsigned int bufHeight = 0;
            const unsigned char *buf = decoderVpx -> imgToRgbBuf(
                decoderVpx -> getLastFrame(),
                &bufSize, &bufWidth, &bufHeight
            );

            // Draw onto surface
            unsigned char *pixels = (unsigned char *) frame -> pixels;
            if (!pixels) {
                cout << "Failed to get pixels of SDL surface\n";
                break;
            }

            for (unsigned int y = 0; y < bufHeight; y++) {
                const unsigned char *bufRow = buf + (y * 4*bufWidth);
                unsigned char *pixelRow = pixels + (y * (frame -> pitch));
                memcpy(pixelRow, bufRow, 4*bufWidth);
            }

            SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, frame);

            // Draw to screen
            SDL_RenderTexture(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);
            SDL_DestroyTexture(texture);

            // Clean up
            delete[] buf;
            count++;
        }

        // Keep window open
        bool exiting = false;
        SDL_Event event{};

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    exiting = true;
                    break;
            }
        }

        if (exiting) break;
        if (!status.ok() || status.completed_ok()) break;
    }

    if (!status.ok()) {
        cout << "Failed to parse file (" << status.code << ")\n";
        return 1;
    }

    SDL_DestroySurface(frame);


    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
