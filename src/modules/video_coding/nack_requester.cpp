/***************************************************************************
 * 
 * Copyright (c) 2022 str2num.com, Inc. All Rights Reserved
 * $Id$ 
 * 
 **************************************************************************/
 
 
 
/**
 * @file nack_requester.cpp
 * @author str2num
 * @version $Revision$ 
 * @brief 
 *  
 **/

#include <rtc_base/logging.h>

#include "modules/video_coding/nack_requester.h"

namespace xrtc {

namespace {

const int kMaxPacketAge = 10000;
const int kMaxNackPackets = 1000;
const int kDefaultRttMs = 100;
const int kMaxNackRetries = 10;
const int kMaxReorderedPackets = 128;
const int kNumReorderingBuckets = 10;
const int kDefaultSendNackDelayMs = 0;
const int kUpdateIntervalMs = 20;

void nack_timer_cb(EventLoop* /*el*/, TimerWatcher* /*w*/, void* data) {
    NackRequester* nack = (NackRequester*)data;
    nack->ProcessNacks();
}

} // namespace

NackRequester::NackInfo::NackInfo()
	: seq_num(0), send_at_seq_num(0), sent_at_time(-1), retries(0) {}

NackRequester::NackInfo::NackInfo(uint16_t seq_num,
		uint16_t send_at_seq_num,
		int64_t created_at_time)
	: seq_num(seq_num),
	send_at_seq_num(send_at_seq_num),
	created_at_time(created_at_time),
	sent_at_time(-1),
	retries(0) {}

NackRequester::NackRequester(webrtc::Clock* clock, EventLoop* el) :
    clock_(clock),
    el_(el),
    reordering_histogram_(kNumReorderingBuckets, kMaxReorderedPackets),
    rtt_ms_(kDefaultRttMs)
{
    nack_timer_ = el_->CreateTimer(nack_timer_cb, this, true);
    el_->StartTimer(nack_timer_, kUpdateIntervalMs * 1000);
}

NackRequester::~NackRequester() {
    if (nack_timer_) {
        el_->DeleteTimer(nack_timer_);
        nack_timer_ = nullptr;
    }
}

void NackRequester::ClearUpTo(uint16_t seq_num) {
	// Called via RtpVideoStreamReceiver2::FrameContinuous on the network thread.
	nack_list_.erase(nack_list_.begin(), nack_list_.lower_bound(seq_num));
	keyframe_list_.erase(keyframe_list_.begin(),
			keyframe_list_.lower_bound(seq_num));
	recovered_list_.erase(recovered_list_.begin(),
			recovered_list_.lower_bound(seq_num));
}

void NackRequester::UpdateRtt(int64_t rtt_ms) { 
    rtt_ms_ = rtt_ms;
    //RTC_LOG(LS_WARNING) << "===========nack rtt: " << rtt_ms_;
}

void NackRequester::ProcessNacks() {
	std::vector<uint16_t> nack_batch = GetNackBatch(kTimeOnly);
	if (!nack_batch.empty()) {
		// This batch of NACKs is triggered externally; there is no external
		// initiator who can batch them with other feedback messages.
		SignalNackSend(nack_batch);
	} 
}

std::vector<uint16_t> NackRequester::GetNackBatch(NackFilterOptions options) {
    bool consider_seq_num = options != kTimeOnly;
    bool consider_timestamp = options != kSeqNumOnly;
    webrtc::Timestamp now = clock_->CurrentTime();
    std::vector<uint16_t> nack_batch;
    auto it = nack_list_.begin();

	while (it != nack_list_.end()) {
        webrtc::TimeDelta resend_delay = webrtc::TimeDelta::Millis(rtt_ms_);
		/*
        if (backoff_settings_) {
			resend_delay =
				std::max(resend_delay, backoff_settings_->min_retry_interval);
			if (it->second.retries > 1) {
				TimeDelta exponential_backoff =
					std::min(TimeDelta::Millis(rtt_ms_), backoff_settings_->max_rtt) *
					std::pow(backoff_settings_->base, it->second.retries - 1);
				resend_delay = std::max(resend_delay, exponential_backoff);
			}
		}
        */

		bool delay_timed_out =
			now.ms() - it->second.created_at_time >= send_nack_delay_ms_;
		// 判断基于定时触发nack的条件是否满足
		// 保证上一次的重传有充分的时间, 两次重传的间隔设置为rtt时间
		bool nack_on_rtt_passed = now.ms() - it->second.sent_at_time >= resend_delay.ms();
		// 判断基于丢包触发nack的条件是否满足
		bool nack_on_seq_num_passed = it->second.sent_at_time == -1 && 
			webrtc::AheadOrAt(newest_seq_num_, it->second.send_at_seq_num);
		if (delay_timed_out && ((consider_seq_num && nack_on_seq_num_passed) ||
					(consider_timestamp && nack_on_rtt_passed))) {
			nack_batch.emplace_back(it->second.seq_num);
			++it->second.retries;
			it->second.sent_at_time = now.ms();
			if (it->second.retries >= kMaxNackRetries) {
				RTC_LOG(LS_WARNING) << "Sequence number " << it->second.seq_num
					<< " removed from NACK list due to max retries.";
				it = nack_list_.erase(it);
			} else {
				++it;
			}
			continue;
		}
		++it; 
	}

    return nack_batch;
}

int NackRequester::OnReceivedPacket(uint16_t seq_num, bool is_keyframe) {
    return OnReceivedPacket(seq_num, is_keyframe, false);
}

int NackRequester::OnReceivedPacket(uint16_t seq_num, bool is_keyframe, bool is_recovered) {
    
    //RTC_LOG(LS_WARNING) << "============nack_module, seq_num: " << seq_num
    //    << ", is_keyframe: " << is_keyframe
    //    << ", is_recovered: " << is_recovered;
    
    
    // TODO(philipel): When the packet includes information whether it is
    //                 retransmitted or not, use that value instead. For
    //                 now set it to true, which will cause the reordering
    //                 statistics to never be updated.
    bool is_retransmitted = true;

    if (!initialized_) {
        newest_seq_num_ = seq_num;
        if (is_keyframe) {
            keyframe_list_.insert(seq_num);
        }
        initialized_ = true;
        return 0;
    }

    if (seq_num == newest_seq_num_) {
        return 0;
    }

	// 如果当前的seq_num比我们已经收到最新包的seq_num还要旧
    // 有可能是一个乱序的包，也有可能是一个重传的包
    // webrtc::AheadOf(8, 2) == 1
    // webrtc::AheadOf(65510, 2) == 0
    
    /*uint16_t a = 8;
    uint16_t b = 2;
    RTC_LOG(LS_WARNING) << "==========webrtc::AheadOf(8, 2) = " << webrtc::AheadOf(a, b);
    a = 65510;
    RTC_LOG(LS_WARNING) << "==========webrtc::AheadOf(65510, 2) = " << webrtc::AheadOf(a, b);
    */

	if (webrtc::AheadOf(newest_seq_num_, seq_num)) {
		// 判断seq_num是否已经在等待重传的列表里面
		// 如果存在, 需要删除掉, 不需要再重传了
		// An out of order packet has been received.
		auto nack_list_it = nack_list_.find(seq_num);
		int nacks_sent_for_packet = 0;
		if (nack_list_it != nack_list_.end()) {
			nacks_sent_for_packet = nack_list_it->second.retries;
			nack_list_.erase(nack_list_it);
		}
        
        if (!is_retransmitted) {
            UpdateReorderingStatistics(seq_num);
        }
		
        return nacks_sent_for_packet;
	}

    if (is_keyframe) {
        keyframe_list_.insert(seq_num);
    }

	// 避免keyframe_list_长度越来越大, 也需要清理
	// 如果keyframe_list_中的seq_num已经比较旧了, 可以清理掉
	// And remove old ones so we don't accumulate keyframes.
    auto it = keyframe_list_.lower_bound(seq_num - kMaxPacketAge);
    if (it != keyframe_list_.begin()) {
        keyframe_list_.erase(keyframe_list_.begin(), it); 
    }

	if (is_recovered) {
		recovered_list_.insert(seq_num);

		// Remove old ones so we don't accumulate recovered packets.
		auto it = recovered_list_.lower_bound(seq_num - kMaxPacketAge);
		if (it != recovered_list_.begin()) {
			recovered_list_.erase(recovered_list_.begin(), it);
        }

		// Do not send nack for packets recovered by FEC or RTX.
		return 0;
	}

    AddPacketsToNack(newest_seq_num_ + 1, seq_num);
    newest_seq_num_ = seq_num;

	// Are there any nacks that are waiting for this seq_num.
	std::vector<uint16_t> nack_batch = GetNackBatch(kSeqNumOnly);
	if (!nack_batch.empty()) {
		SignalNackSend(nack_batch);
	}
	
	return 0;
}

void NackRequester::AddPacketsToNack(uint16_t seq_num_start, uint16_t seq_num_end) {
	// 清理时间比较久的seq_num
	// 实现了比当前最新的seq_num小于kMaxPacketAge=10000的清理
	// Remove old packets.
	auto it = nack_list_.lower_bound(seq_num_end - kMaxPacketAge);
	nack_list_.erase(nack_list_.begin(), it);

	// 判断添加完新的seq_num之后, nack_list是否超过限制
	// 1. 计算当前新添加seq_num的个数
	// If the nack list is too large, remove packets from the nack list until
	// the latest first packet of a keyframe. If the list is still too large,
	// clear it and request a keyframe.
	uint16_t num_new_nacks = webrtc::ForwardDiff(seq_num_start, seq_num_end);
	// 2. 判断是否超过限制
	if (nack_list_.size() + num_new_nacks > kMaxNackPackets) {
		// 超过了限制, 需要清理
		while (RemovePacketsUntilKeyFrame() &&
			nack_list_.size() + num_new_nacks > kMaxNackPackets) {
		}
		// 尽最大努力清理, 但是仍然无法满足要求, 放弃重传, 直接请求关键帧
		if (nack_list_.size() + num_new_nacks > kMaxNackPackets) {
			nack_list_.clear();
			RTC_LOG(LS_WARNING) << "NACK list full, clearing NACK"
				" list and requesting keyframe.";
			// TODO: 直接请求关键帧, 放弃重传请求
			//keyframe_request_sender_->RequestKeyFrame();
			return;
		}
	}

	for (uint16_t seq_num = seq_num_start; seq_num != seq_num_end; ++seq_num) {
		// Do not send nack for packets that are already recovered by FEC or RTX
        if (recovered_list_.find(seq_num) != recovered_list_.end()) {
            continue;
        }
        NackInfo nack_info(seq_num, seq_num + WaitNumberOfPackets(0.5), 
			clock_->TimeInMilliseconds());
        nack_list_[seq_num] = nack_info;
    }
}

int NackRequester::WaitNumberOfPackets(float probability) const {
	// Called on worker_thread_;
	if (reordering_histogram_.NumValues() == 0) {
		return 0;
	}
	return reordering_histogram_.InverseCdf(probability);
}

bool NackRequester::RemovePacketsUntilKeyFrame() {
	// Called on worker_thread_.
	while (!keyframe_list_.empty()) {
		auto it = nack_list_.lower_bound(*keyframe_list_.begin());
		if (it != nack_list_.begin()) {
			// We have found a keyframe that actually is newer than at least one
			// packet in the nack list.
			nack_list_.erase(nack_list_.begin(), it);
			return true;
		}
		// 由于keyframe_list.begin()指向的seq_num比较旧, 没有清理掉nack_list中的
		// 任何seq_num, 清理掉这个seq_num, 继续下一个keyframe_list元素的清理
		// If this keyframe is so old it does not remove any packets from the list,
		// remove it from the list of keyframes and try the next keyframe.
		keyframe_list_.erase(keyframe_list_.begin());
	}
	return false;
}

void NackRequester::UpdateReorderingStatistics(uint16_t seq_num) {
	uint16_t diff = webrtc::ReverseDiff(newest_seq_num_, seq_num);
	reordering_histogram_.Add(diff);
}

} // namespace xrtc


