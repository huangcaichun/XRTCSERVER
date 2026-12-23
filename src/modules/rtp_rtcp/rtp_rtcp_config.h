/***************************************************************************
 * 
 * Copyright (c) str2num.com, Inc. All Rights Reserved
 * $Id$ 
 * 
 **************************************************************************/
 
 
 
/**
 * @file rtp_rtcp_config.h
 * @author str2num
 * @version $Revision$ 
 * @brief 
 *  
 **/



#ifndef  __XRTCSERVER_MODULES_RTP_RTCP_RTP_RTCP_CONFIG_H_
#define  __XRTCSERVER_MODULES_RTP_RTCP_RTP_RTCP_CONFIG_H_

#include <system_wrappers/include/clock.h>
#include <modules/rtp_rtcp/source/rtp_packet_received.h>

#include "base/event_loop.h"
#include "modules/rtp_rtcp/receive_stat.h"
#include "modules/video_coding/rtp_frame_object.h"

namespace xrtc {

class RtpRtcpModuleObserver {
public:
    virtual ~RtpRtcpModuleObserver() {}

    virtual void OnRtpPacket(webrtc::MediaType media_type,
            const webrtc::RtpPacketReceived& packet) = 0;
    virtual void OnLocalRtcpPacket(webrtc::MediaType media_type,
            const uint8_t* data, size_t len) = 0;
    virtual void OnFrame(std::unique_ptr<RtpFrameObject> frame) = 0;
    virtual void OnSrInfo(webrtc::MediaType media_type,
            uint32_t rtp_timestamp, webrtc::NtpTime ntp) = 0;
    virtual void OnNackReceived(webrtc::MediaType media_type,
            const std::vector<uint16_t>& nack_list) = 0;
    virtual void OnRttUpdate(int64_t rtt_ms) = 0;
};

struct RtpRtcpConfig {
    EventLoop* el = nullptr;
    webrtc::Clock* clock = nullptr;
    bool audio = false;
    uint32_t local_media_ssrc = 0;
    uint32_t rtx_send_ssrc = 0;
    ReceiveStat* receive_stat = nullptr;
    absl::optional<uint32_t> rtcp_report_interval_ms;
    RtpRtcpModuleObserver* rtp_rtcp_module_observer = nullptr;
    int request_pli_interval_ms = 0;
    bool enable_xr = false;
};

} // namespace xrtc

#endif  //__XRTCSERVER_MODULES_RTP_RTCP_RTP_RTCP_CONFIG_H_


