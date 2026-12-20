#ifndef AUDIO_DECODE_HANDLER_VORBIS_HPP
#define AUDIO_DECODE_HANDLER_VORBIS_HPP

#include <ogg/ogg.h>
#include <ogg/config_types.h>
#include <vorbis/codec.h>

#include "audio_decode_handler.hpp"


class AudioDecodeHandlerVorbis : public AudioDecodeHandler {
    public:
        AudioDecodeHandlerVorbis(unsigned char *initData, unsigned int len);
        virtual ~AudioDecodeHandlerVorbis();
        
        virtual bool decodeFrame(const unsigned char *data, unsigned int numData, unsigned int frameNum, unsigned int timecode) override;
        virtual short *getPcmData() override;
        virtual unsigned int getPcmDataLen() override;
    private:
        ogg_sync_state sync{};
        ogg_stream_state stream{};
        
        ogg_page page{};
        ogg_packet packet{};

        vorbis_info info{};
        vorbis_comment comment{};
        vorbis_dsp_state dsp_state{};
        vorbis_block block{};

        char *buffer{nullptr};

        ogg_int16_t *pcmData{nullptr};
        unsigned int pcmDataLen;
};


#endif
