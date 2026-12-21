#include "audio_decode_handler_opus.hpp"

#include <opus/opus.h>
#include <opus/opus_types.h>

#include <cstdio>


AudioDecodeHandlerOpus::AudioDecodeHandlerOpus(unsigned int initSampleRate, unsigned int initChannels) {
    int error = 0;

    sampleRate = initSampleRate;
    channels = initChannels;

    decoder = opus_decoder_create(sampleRate, channels, &error);
    if (error) {
        printf("Error when creating OPUS decoder (%d)!\n", error);
    }

    pcm = new opus_int16[FRAME_SIZE * channels * sizeof(opus_int16)];

    isInitialized = true;
}


AudioDecodeHandlerOpus::~AudioDecodeHandlerOpus() {
    if (decoder) {
        opus_decoder_destroy(decoder);
        decoder = nullptr;
    }

    if (pcm) {
        delete[] pcm;
        pcm = nullptr;
    }
}


bool AudioDecodeHandlerOpus::decodeFrame(const unsigned char *data, unsigned int numData, unsigned int frameNum, unsigned int timecode) {
    pcmChannelSamples = opus_decode(decoder, data, numData, pcm, FRAME_SIZE, false);
    if (pcmChannelSamples < 0) {
        printf("Error when decoding OPUS audio!\n");
    }

    return true;
}

short *AudioDecodeHandlerOpus::getPcmData() {
    return (short *) pcm;
}

unsigned int AudioDecodeHandlerOpus::getPcmDataLen() {
    return pcmChannelSamples * channels;
}
