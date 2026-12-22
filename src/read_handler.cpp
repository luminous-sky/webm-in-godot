#include <webm/callback.h>
#include <webm/element.h>
#include <webm/id.h>
#include <webm/dom_types.h>
#include <webm/status.h>
#include <vector>

#include "audio/audio_decode_handler_vorbis.hpp"
#include "audio/audio_decode_handler_opus.hpp"
#include "decode_handler_vpx.hpp"
#include "read_handler.hpp"


using namespace webm;


ReadHandler::ReadHandler() {}
ReadHandler::~ReadHandler() {
    if (decoder != nullptr) delete decoder;
    if (audioDecoder != nullptr) delete audioDecoder;
}


Status ReadHandler::OnInfo(const ElementMetadata &metadata, const Info &info) {
    video_len_ms = info.duration.value();
    return Status(Status::kOkCompleted);
}

Status ReadHandler::OnTrackEntry(const ElementMetadata &metadata, const TrackEntry &track_entry) {
    Element<Video> videoElement = track_entry.video;
    if (!video_found && videoElement.is_present()) {
        video_track = track_entry;
        video_found = true;

        if (video_track.codec_id.value() == "V_VP8") {
            decoder = new DecodeHandlerVpx(VP8);
        } else if (video_track.codec_id.value() == "V_VP9") {
            decoder = new DecodeHandlerVpx(VP9);
        }
    }

    Element<Audio> audioElement = track_entry.audio;
    if (!audio_found && audioElement.is_present()) {
        audio_track = track_entry;
        audio_found = true;
                
        if (audio_track.codec_id.value() == "A_VORBIS") {
            std::vector<unsigned char> audio_track_data = audio_track.codec_private.value();
            audioDecoder = new AudioDecodeHandlerVorbis(
                (unsigned char *) audio_track_data.data(), audio_track_data.size()
            );
        } else if (audio_track.codec_id.value() == "A_OPUS") {
            unsigned int sampleRate = (unsigned int) audioElement.value().sampling_frequency.value();
            unsigned int channels = audioElement.value().channels.value();

            audioDecoder = new AudioDecodeHandlerOpus(
                sampleRate, channels
            );
        }
    }

    return Status(Status::kOkCompleted);
}


bool ReadHandler::videoDecoded() {
    return wasVideoDecoded;
}

bool ReadHandler::audioDecoded() {
    return (!wasVideoDecoded);
}

Status ReadHandler::HandleBlockBegin(const Block &block) {
    // Wait to decode the next frame
    if ((blockDecoded || audioBlockDecoded) && !frames_left) {
        wasVideoDecoded = blockDecoded;
        blockDecoded = false;
        audioBlockDecoded = false;
        return Status(Status::kOkPartial);
    }

    next_frame_video = false;
    next_frame_audio = false;
    
    if (video_found) {
        if (block.track_number == video_track.track_number.value()) {
            next_frame_video = true;
            next_timecodes.push(block.timecode);
            return Status(Status::kOkCompleted);
        }
    }
    
    if (audio_found) {
        if (block.track_number == audio_track.track_number.value()) {
            next_frame_audio = true;
            next_timecodes_audio.push(block.timecode);
            return Status(Status::kOkCompleted);
        }
    }
    
    // At least one track must have been found
    return Status(Status::kInvalidElementValue);
}

Status ReadHandler::OnBlockBegin(const ElementMetadata &metadata, const Block &block, Action *action) {
    next_frame_can_skip = false;
    return HandleBlockBegin(block);
}

Status ReadHandler::OnSimpleBlockBegin(const ElementMetadata &metadata, const SimpleBlock &simple_block, Action *action) {
    next_frame_can_skip = simple_block.is_discardable;
    return HandleBlockBegin(simple_block);
}


Status ReadHandler::OnFrame(const FrameMetadata &metadata, Reader *reader, uint64_t *bytes_remaining) {    
    // After pausing, the first "frame" can have 0 bytes
    if (*bytes_remaining == 0) return Status(Status::kOkCompleted);
    
    if (next_frame_video) {
        num_video_frames++;
        
        if (frames_left) {
            frames_left--;
        }

        if (decoder && decoder -> isInitialized && (!next_frame_can_skip || decode_frames)) {
            unsigned int bufLen = *bytes_remaining;
            unsigned char *buf = new unsigned char[bufLen];
            unsigned char *cur = buf;
            
            uint64_t dataRead = 0;
            Status readerStatus;
            do {
                readerStatus = reader -> Read(*bytes_remaining, cur, &dataRead);
                if (readerStatus.code == Status::kEndOfFile) {
                    delete[] buf;
                    frames_left = 0;
                    return Status(Status::kOkCompleted);
                }

                *bytes_remaining -= dataRead;
                cur += dataRead;
            } while (readerStatus.code == Status::kOkPartial);

            const unsigned char *data = buf;
            decoder -> queueFrame(data, bufLen);
            delete[] buf;

            blockDecoded = true;
            return Status(Status::kOkCompleted);
        }
    }
    
    if (next_frame_audio) {
        num_audio_frames++;

        // Read data
        unsigned int bufLen = *bytes_remaining;
        unsigned char *buf = new unsigned char[bufLen];
        unsigned char *cur = buf;
            
        uint64_t dataRead = 0;
        Status readerStatus;
        do {
            readerStatus = reader -> Read(*bytes_remaining, cur, &dataRead);
            if (readerStatus.code == Status::kEndOfFile) {
                delete[] buf;
                frames_left = 0;
                return Status(Status::kOkCompleted);
            }

            *bytes_remaining -= dataRead;
            cur += dataRead;
        } while (readerStatus.code == Status::kOkPartial);

        // Write data
        const unsigned char *data = buf;
        if (audioDecoder) {
            audioDecoder -> decodeFrame(data, bufLen, num_audio_frames, next_timecodes_audio.back());
        }
        delete[] buf;
        
        audioBlockDecoded = true;
        return Status(Status::kOkCompleted);
    }
    
    return Skip(reader, bytes_remaining);
}


void ReadHandler::processFrames(unsigned int num_frames, Action action) {
    frames_left = num_frames;
    decode_frames = (action == Action::kRead);
}


// Updated when getNextTimecode() is called
short ReadHandler::getCurTimecode() {
    return cur_timecode;
}

short ReadHandler::getNextTimecode() {
    if (next_timecodes.empty()) return 0;

    short timecode = next_timecodes.front();
    next_timecodes.pop();

    cur_timecode = timecode;
    return timecode;
}
