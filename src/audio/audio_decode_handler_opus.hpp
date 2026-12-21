#ifndef AUDIO_DECODE_HANDLER_OPUS_HPP
#define AUDIO_DECODE_HANDLER_OPUS_HPP

#include <opus/opus.h>
#include <opus/opus_types.h>

#include "audio_decode_handler.hpp"


class AudioDecodeHandlerOpus : public AudioDecodeHandler {
    public:
        AudioDecodeHandlerOpus();
        virtual ~AudioDecodeHandlerOpus();
        
        virtual bool decodeFrame(const unsigned char *data, unsigned int numData, unsigned int frameNum, unsigned int timecode) override;
        virtual short *getPcmData() override;
        virtual unsigned int getPcmDataLen() override;
    private:
        const unsigned int FRAME_SIZE{4096};
        unsigned int pcmChannelSamples{0};
        opus_int16 *pcm{nullptr};

        OpusDecoder *decoder{nullptr};
};


#endif
