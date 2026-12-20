#ifndef AUDIO_DECODE_HANDLER_HPP
#define AUDIO_DECODE_HANDLER_HPP

// Abstract class
class AudioDecodeHandler {
    public:
        bool isInitialized{false};

        virtual ~AudioDecodeHandler() = default;

        virtual bool decodeFrame(const unsigned char *data, unsigned int numData, unsigned int frameNum, unsigned int timecode) = 0;
        virtual short *getPcmData() = 0;
        virtual unsigned int getPcmDataLen() = 0;
};

#endif