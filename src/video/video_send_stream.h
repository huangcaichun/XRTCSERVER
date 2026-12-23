/***************************************************************************
 * 
 * Copyright (c) str2num.com, Inc. All Rights Reserved
 * $Id$ 
 * 
 **************************************************************************/
 
 
 
/**
 * @file video_send_stream.h
 * @author str2num
 * @version $Revision$ 
 * @brief 
 *  
 **/



#ifndef  __XRTCSERVER_VIDEO_VIDEO_SEND_STREAM_H_
#define  __XRTCSERVER_VIDEO_VIDEO_SEND_STREAM_H_

#include "video/video_send_stream_config.h"
#include "modules/rtp_rtcp/rtp_rtcp_impl.h"

namespace xrtc {

class VideoSendStream {
public:
    VideoSendStream(const VideoSendStreamConfig& config);
    ~VideoSendStream();
   
    void DeliverRtcp(const uint8_t* data, size_t len);
    void UpdateRtpStat(int64_t now_ms, const webrtc::RtpPacketToSend& packet);
    void SetSrInfo(uint32_t rtp_timestamp, webrtc::NtpTime ntp);
    std::unique_ptr<webrtc::RtpPacketToSend> BuildRtxPacket(
            const webrtc::RtpPacketToSend& packet);

private:
    VideoSendStreamConfig config_;
    std::unique_ptr<RtpRtcpImpl> rtp_rtcp_;
    uint16_t rtx_seq_ = 1000;
};

} // namespace xrtc


#endif  //__XRTCSERVER_VIDEO_VIDEO_SEND_STREAM_H_


