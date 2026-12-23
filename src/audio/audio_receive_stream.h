/***************************************************************************
 * 
 * Copyright (c) str2num.com, Inc. All Rights Reserved
 * $Id$ 
 * 
 **************************************************************************/
 
 
 
/**
 * @file audio_receive_stream.h
 * @author str2num
 * @version $Revision$ 
 * @brief 
 *  
 **/



#ifndef  __XRTCSERVER_AUDIO_AUDIO_RECEIVE_STREAM_H_
#define  __XRTCSERVER_AUDIO_AUDIO_RECEIVE_STREAM_H_

#include "modules/rtp_rtcp/receive_stat.h"
#include "audio/audio_receive_stream_config.h"
#include "audio/channel_receive.h"

namespace xrtc {

class AudioReceiveStream {
public:
    AudioReceiveStream(const AudioReceiveStreamConfig& config);
    ~AudioReceiveStream();
    
    void OnRtpPacket(const webrtc::RtpPacketReceived& packet);
    void DeliverRtcp(const uint8_t* data, size_t len);

private:
    AudioReceiveStreamConfig config_;
    std::unique_ptr<ReceiveStat> rtp_receive_stat_;
    std::unique_ptr<ChannelReceive> channel_receive_;
};

} // namespace xrtc

#endif  //__XRTCSERVER_AUDIO_AUDIO_RECEIVE_STREAM_H_


