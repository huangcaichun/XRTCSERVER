/***************************************************************************
 * 
 * Copyright (c) str2num.com, Inc. All Rights Reserved
 * $Id$ 
 * 
 **************************************************************************/
 
 
 
/**
 * @file audio_send_stream_config.h
 * @author str2num
 * @version $Revision$ 
 * @brief 
 *  
 **/



#ifndef  __XRTCSERVER_AUDIO_AUDIO_SEND_STREAM_CONFIG_H_
#define  __XRTCSERVER_AUDIO_AUDIO_SEND_STREAM_CONFIG_H_

#include <system_wrappers/include/clock.h>

#include "base/event_loop.h"
#include "modules/rtp_rtcp/rtp_rtcp_config.h"

namespace xrtc {

class AudioSendStreamConfig {
public:
    EventLoop* el = nullptr;
    webrtc::Clock* clock = nullptr;
    struct Rtp {
        uint32_t local_ssrc = 0;
        uint32_t remote_ssrc = 0;
    } rtp;

    RtpRtcpModuleObserver* rtp_rtcp_module_observer = nullptr;
};

} // namespace xrtc

#endif  //__XRTCSERVER_AUDIO_AUDIO_SEND_STREAM_CONFIG_H_


