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
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>

#include <SDL3_ttf/SDL_ttf.h>

#include <webm/file_reader.h>
#include <webm/status.h>
#include <webm/webm_parser.h>

#include "audio/audio_decode_handler.hpp"
#include "read_handler.hpp"
#include "decode_handler_vpx.hpp"


using std::cout, std::string, std::ifstream;
using namespace webm;


const int DEFAULT_WIDTH = 1280;
const int DEFAULT_HEIGHT = 720;


int main(int argc, char **argv) {
    // Get file from arguments temporarily
    if (argc < 2 || argc > 3) {
        cout << "Usage:\n";
        cout << "\t./out\tvideo.webm\tshow_fps (optional)\n";
        return 0;
    }


    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        cout << "Failed to initialize SDL\n";
        cout << "Error: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_Window *window{nullptr};
    SDL_Renderer *renderer{nullptr};
    
    SDL_CreateWindowAndRenderer("WEBM Decoder", DEFAULT_WIDTH, DEFAULT_HEIGHT, 0, &window, &renderer);
    if (!window || !renderer) {
        cout << "Failed to create SDL window and renderer\n";
        cout << "Error: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_DisplayID displayId = SDL_GetDisplayForWindow(window);
    const SDL_DisplayMode *displayMode = SDL_GetCurrentDisplayMode(displayId);
    unsigned int displayWidth = displayMode -> w;
    unsigned int displayHeight = displayMode -> h;


    // Initialize file readers
    char *videoName = argv[1];
    FILE *video = fopen(videoName, "rb");
    if (!video) {
        cout << "Failed to open " << videoName << "\n";

        SDL_DestroyWindow(window);
        SDL_DestroyRenderer(renderer);
        return 1;
    }

    FileReader reader{video};
    ReadHandler callback{};
    WebmParser parser{};

    int videoFrames{0};
    int audioFrames{0};
    Status status{};


    unsigned long lastTime = SDL_GetTicks();
    SDL_Surface *frame{nullptr};
    unsigned int width{0};
    unsigned int height{0};

    TTF_TextEngine *textEngine{nullptr};
    TTF_Font *font{nullptr};
    if (argc >= 3) {
        TTF_Init();

        textEngine = TTF_CreateRendererTextEngine(renderer);
        font = TTF_OpenFont("thirdparty/font/font.ttf", 24);
        if (!font) {
            cout << "Failed to open font\n";
        }
    }

    SDL_AudioStream *audioStream{nullptr};

    // Counter to keep timecode sync
    short lastTimeCounter{0};
    short timeCounter{0};

    while (true) {
        unsigned long curTime = SDL_GetTicks();
        unsigned long deltaTime = curTime - lastTime;
        lastTime = curTime;

        // Wait until the timing is synced
        timeCounter += deltaTime;
        if (timeCounter < callback.getCurTimecode()) continue;
        timeCounter = callback.getCurTimecode();
        callback.getNextTimecode();


        status = parser.Feed(&callback, &reader);

        // Exit early if the video cannot be decoded
        if (videoFrames == 0 && audioFrames == 0) {
            if (callback.video_found) {
                Video videoElement = callback.video_track.video.value();
                unsigned int videoWidth = videoElement.display_width.value();
                unsigned int videoHeight = videoElement.display_height.value();

                // Frame buffer
                frame = SDL_CreateSurface(videoWidth, videoHeight, SDL_PIXELFORMAT_RGBA32);
                if (!frame) {
                    cout << "Failed to create frame\n";
                    cout << "Error: " << SDL_GetError() << "\n";
                    break;
                }

                // Find the largest dimensions which fit on the screen
                int divisor = 1;
                width = videoWidth;
                height = videoHeight;
    
                while (width > displayWidth || width > displayHeight) {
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
                if (callback.video_track.codec_id.is_present()) {
                    cout << "Perhaps the video is in an unsupported codec (" << callback.video_track.codec_id.value() << ")?\n";
                }
                break;
            } else {
                cout << "Initializing YUV to RGB lookup table...\n";
                
                DecodeHandlerVpx *decoderVpx = (DecodeHandlerVpx *) callback.decoder;
                decoderVpx -> initYuvToRgbLookup();

                // Fix time delay from initializing lookup table
                lastTime = SDL_GetTicks();
            }


            if (callback.audio_found) {
                Audio audioElement = callback.audio_track.audio.value();

                SDL_AudioSpec audioSpec = {SDL_AUDIO_S16LE, (int) audioElement.channels.value(), (int) audioElement.sampling_frequency.value()};
                audioStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audioSpec, NULL, NULL);
                SDL_ResumeAudioStreamDevice(audioStream);
                if (!audioStream) {
                    cout << "Failed to open audio device\n";
                    cout << "Error: " << SDL_GetError() << "\n";
                }
            }

            if (!callback.audioDecoder || !(callback.audioDecoder -> isInitialized)) {
                cout << "Failed to decode the audio's encoded data\n";
                if (callback.audio_track.codec_id.is_present()) {
                    cout << "Perhaps the video is in an unsupported codec (" << callback.audio_track.codec_id.value() << ")?\n";
                }
                break;
            }
        }


        if (frame && videoFrames < (int) callback.num_video_frames) {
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
                cout << "Error: " << SDL_GetError() << "\n";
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


            // Use the time counter if the framerate is limited, otherwise use deltatime
            unsigned int fpsDeltaTime = timeCounter - lastTimeCounter;
            if (fpsDeltaTime == 0) {
                fpsDeltaTime = deltaTime;
            }

            // FPS counter
            if (fpsDeltaTime > 0 && argc >= 3) {
                unsigned int fps = 1000 / fpsDeltaTime;
                lastTimeCounter = timeCounter;

                cout << fps << "\n";

                string fpsStr{};
                do {
                    fpsStr.insert(0, 1, (char) (fps % 10) + '0');
                    fps /= 10;
                } while (fps);

                TTF_Text *text = TTF_CreateText(textEngine, font, fpsStr.c_str(), fpsStr.length());
                TTF_SetTextColor(text, 0, 0, 0, 255);
                TTF_DrawRendererText(text, 5, 5);
                TTF_DestroyText(text);
            }

            SDL_RenderPresent(renderer);
            SDL_DestroyTexture(texture);

            // Clean up
            delete[] buf;
            videoFrames++;
        }

        if (audioStream && audioFrames < (int) callback.num_audio_frames) {
            // Get PCM
            AudioDecodeHandler *audioDecoder = callback.audioDecoder;

            if (!SDL_PutAudioStreamData(audioStream, audioDecoder -> getPcmData(), audioDecoder -> getPcmDataLen() * sizeof(short))) {
                cout << "Failed to output audio data\n";
                cout << "Error: " << SDL_GetError() << "\n";
            }

            audioFrames++;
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
    }


    if (textEngine) {
        TTF_DestroyRendererTextEngine(textEngine);
        TTF_CloseFont(font);
        TTF_Quit();
    }

    SDL_DestroySurface(frame);
    SDL_DestroyAudioStream(audioStream);


    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
