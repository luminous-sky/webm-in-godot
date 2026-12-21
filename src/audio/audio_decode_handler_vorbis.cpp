#include "audio_decode_handler_vorbis.hpp"

#include <algorithm>
#include <cstring>
#include <vector>

#include <ogg/config_types.h>
#include <ogg/ogg.h>
#include <vorbis/codec.h>

#include <cstdio>


unsigned char *findNextHeader(unsigned char *data, unsigned int numData, unsigned int *read) {
    const unsigned char header[] = "vorbis";

    for (int i = 0; i < numData-6; i++) {
        bool match = true;

        for (int j = 0; j < 6; j++) {
            if (data[j] != header[j]) {
                match = false;
                break;
            }
        }

        if (match) return data-1;
        data++;
        *read += 1;
    }

    return nullptr;
}

AudioDecodeHandlerVorbis::AudioDecodeHandlerVorbis(unsigned char *initData, unsigned int len) {
    vorbis_info_init(&info);
    vorbis_comment_init(&comment);

    unsigned int headerRead = 0;
    unsigned char *headerOne = findNextHeader(initData, len, &headerRead);
    if (!headerOne) {
        printf("Failed to find first vorbis header!\n");
    }

    printf("Header 1: ");
    for (int i = 0; i < 16; i++) {
        printf("%x ", headerOne[i]);
    }
    printf("\n");

    unsigned char *headerTwo = findNextHeader(headerOne+2, len-headerRead-2, &headerRead);
    if (!headerTwo) {
        printf("Failed to find second vorbis header!\n");
    }

    printf("Header 2: ");
    for (int i = 0; i < 16; i++) {
        printf("%x ", headerTwo[i]);
    }
    printf("\n");

    unsigned char *headerThree = findNextHeader(headerTwo+2, len-headerRead-2, &headerRead);
    if (!headerThree) {
        printf("Failed to find third vorbis header!\n");
    }

    printf("Header 3: ");
    for (int i = 0; i < 16; i++) {
        printf("%x ", headerThree[i]);
    }
    printf("\n");

    // Manually construct the three header packets
    packet.b_o_s = 1;
    packet.e_o_s = 0;
    packet.granulepos = 0;
    packet.packetno = 0;
    
    packet.packet = headerOne;
    packet.bytes = headerTwo - headerOne;
    vorbis_synthesis_headerin(&info, &comment, &packet);

    packet.packet = headerTwo;
    packet.bytes = headerThree - headerTwo;
    vorbis_synthesis_headerin(&info, &comment, &packet);

    packet.packet = headerThree;
    packet.bytes = initData+len - headerThree;
    vorbis_synthesis_headerin(&info, &comment, &packet);

    // Init decoder
    vorbis_synthesis_init(&dsp_state, &info);
    vorbis_block_init(&dsp_state, &block);

    isInitialized = true;
}


AudioDecodeHandlerVorbis::~AudioDecodeHandlerVorbis() {
    vorbis_block_clear(&block);
    vorbis_dsp_clear(&dsp_state);

    ogg_stream_clear(&stream);
    vorbis_comment_clear(&comment);
    vorbis_info_clear(&info);

    if (pcmData != nullptr) {
        delete[] pcmData;
        pcmData = nullptr;
        pcmDataLen = 0;
    }
}


bool AudioDecodeHandlerVorbis::decodeFrame(const unsigned char *data, unsigned int numData, unsigned int frameNum, unsigned int timecode) {
    // Decode PCM data
    packet.packet = (unsigned char *) data;
    packet.bytes = numData;
    packet.b_o_s = 0;
    packet.e_o_s = 0;
    packet.granulepos = timecode;
    packet.packetno = frameNum;

    int res = vorbis_synthesis(&block, &packet);
    if (res != 0) {
        printf("Failed to synthesize vorbis audio: %d\n", res);
    }

    // Holds PCM data for each sample
    std::vector<ogg_int16_t *> dataVec{};
    std::vector<unsigned int> dataLenVec{};
    unsigned int dataVecLen = 0;

    // Get normalized PCM data
    float **pcm;
    int samples;
    
    vorbis_synthesis_blockin(&dsp_state, &block);
    
    while ((samples = vorbis_synthesis_pcmout(&dsp_state, &pcm)) > 0) {
        ogg_int16_t *tempData = new ogg_int16_t[samples*info.channels];
        dataVec.push_back(tempData);
        dataLenVec.push_back(samples*info.channels);
        dataVecLen += samples*info.channels;

        for (int i = 0; i < info.channels; i++) {
            ogg_int16_t *channelData = tempData+i;
            float *channel = pcm[i];

            for (int data_i = 0; data_i < samples; data_i++) {
                // Use rounded values
                int val = 32767.0f * channel[data_i];
                
                // Prevent clipping (out-of-range data)
                val = std::clamp(val, -32768, 32767);

                *channelData = val;
                channelData += info.channels;
            }
        }

        vorbis_synthesis_read(&dsp_state, samples);
    }

    // No data needed to be parsed
    if (dataVecLen == 0) return true;

    // Concatenate data
    if (pcmData != nullptr) delete[] pcmData;
    pcmData = new ogg_int16_t[dataVecLen];
    pcmDataLen = dataVecLen;

    ogg_int16_t *pcmDataPtr = pcmData;
    for (int i = 0; i < dataVec.size(); i++) {
        ogg_int16_t *dataPart = dataVec.at(i);
        unsigned int partialLen = dataLenVec.at(i);

        memcpy(pcmDataPtr, dataPart, partialLen*sizeof(short));
        pcmDataPtr += partialLen;

        delete[] dataPart;
    }

    return true;
}


short *AudioDecodeHandlerVorbis::getPcmData() {
    return (short *) pcmData;
}

unsigned int AudioDecodeHandlerVorbis::getPcmDataLen() {
    return pcmDataLen;
}
