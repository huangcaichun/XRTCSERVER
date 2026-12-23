/***************************************************************************
 * 
 * Copyright (c) str2num.com, Inc. All Rights Reserved
 * $Id$ 
 * 
 **************************************************************************/
 
 
 
/**
 * @file audio_send_stream.cpp
 * @author str2num
 * @version $Revision$ 
 * @brief 
 *  
 **/

#include "audio/audio_send_stream.h"

namespace xrtc {

AudioSendStream::AudioSendStream(const AudioSendStreamConfig& config) :
    config_(config)
{
    RtpRtcpConfig rr_config;
    rr_config.el = config.el;
    rr_config.clock = config.clock;
    rr_config.local_media_ssrc = config.rtp.local_ssrc;
    rr_config.rtp_rtcp_module_observer = config.rtp_rtcp_module_observer;
    rr_config.audio = true;

    rtp_rtcp_ = std::make_unique<RtpRtcpImpl>(rr_config);
    rtp_rtcp_->SetRTCPStatus(webrtc::RtcpMode::kCompound);
    rtp_rtcp_->SetSendingStatus(true);
}

AudioSendStream::~AudioSendStream() {

}

void AudioSendStream::UpdateRtpStat(int64_t now_ms, const webrtc::RtpPacketToSend& packet) {
    rtp_rtcp_->UpdateRtpStat(now_ms, packet);
}

void AudioSendStream::SetSrInfo(uint32_t rtp_timestamp, webrtc::NtpTime ntp) {
    rtp_rtcp_->SetSrInfo(rtp_timestamp, ntp);
}

} // namespace xrtc


