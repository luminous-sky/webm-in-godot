#ifndef READ_HANDLER_HPP
#define READ_HANDLER_HPP

#include <string>
#include <queue>
#include <webm/callback.h>

#include "decode_handler.hpp"
#include "audio/audio_decode_handler.hpp"


using std::string, std::uint64_t;
using namespace webm;

class ReadHandler : public Callback {
    public:
        double video_len_ms{};
        unsigned int num_video_frames{};
        unsigned int num_audio_frames{};

        bool video_found{false};
        bool audio_found{false};
        TrackEntry video_track{};
        TrackEntry audio_track{};

        DecodeHandler *decoder{nullptr};
        AudioDecodeHandler *audioDecoder{nullptr};


        ReadHandler();
        virtual ~ReadHandler();

        virtual Status OnInfo(const ElementMetadata &metadata, const Info &info) override;
        virtual Status OnTrackEntry(const ElementMetadata &metadata, const TrackEntry &track_entry) override;

        virtual Status OnBlockBegin(const ElementMetadata &metadata, const Block &block, Action *action) override;
        virtual Status OnSimpleBlockBegin(const ElementMetadata &metadata, const SimpleBlock &simple_block, Action *action) override;

        virtual Status OnFrame(const FrameMetadata &metadata, Reader *reader, uint64_t *bytes_remaining) override;
        
        void processFrames(unsigned int num_frames, Action action);
        
        short getCurTimecode();
        short getNextTimecode();

        bool videoDecoded();
        bool audioDecoded();
    private:
        // If the scale is 1,000,000 ns, then the timecode is in ms
        short cur_timecode{0};
        std::queue<short> next_timecodes{};
        std::queue<short> next_timecodes_audio{};

        bool next_frame_video{false};
        bool next_frame_audio{false};
        bool next_frame_can_skip{false};

        bool decode_frames{false};
        unsigned int frames_left{0};

        bool blockDecoded{false};
        bool audioBlockDecoded{false};
        bool wasVideoDecoded{false};
        Status HandleBlockBegin(const Block &block);
};

#endif
