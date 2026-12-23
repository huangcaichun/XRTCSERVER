/***************************************************************************
 * 
 * Copyright (c) str2num.com, Inc. All Rights Reserved
 * $Id$ 
 * 
 **************************************************************************/
 
 
 
/**
 * @file conf.cpp
 * @author str2num
 * @version $Revision$ 
 * @brief 
 *  
 **/

#include "base/conf.h"

#include <stdio.h>
#include <iostream>

#include <yaml-cpp/yaml.h>

namespace xrtc {

int LoadGeneralConf(const char* filename, GeneralConf* conf) {
    if (!filename || !conf) {
        fprintf(stderr, "filename or conf is nullptr\n");
        return -1;
    }

    conf->log_dir = "./log";
    conf->log_name = "undefined";
    conf->log_level = "info";
    conf->log_to_stderr = false;
    
    YAML::Node config = YAML::LoadFile(filename);
  
    try {
        conf->log_dir = config["log"]["log_dir"].as<std::string>();
        conf->log_name = config["log"]["log_name"].as<std::string>();
        conf->log_level = config["log"]["log_level"].as<std::string>();
        conf->log_to_stderr = config["log"]["log_to_stderr"].as<bool>();
        conf->public_ip = config["ice"]["public_ip"].as<std::string>();
        conf->ice_min_port = config["ice"]["min_port"].as<int>();
        conf->ice_max_port = config["ice"]["max_port"].as<int>();
        conf->rtcp_report_timer_interval = 
            config["rtp_rtcp"]["rtcp_report_timer_interval"].as<int>();
    } catch (const YAML::Exception& e) {
        fprintf(stderr, "catch a YAML::Exception, line: %d, column: %d"
                ", error:%s\n", e.mark.line + 1, e.mark.column + 1, e.msg.c_str());
        return -1;
    }

    return 0;
}

/*
int LoadGeneralConf(const char* filename, GeneralConf* conf) {
    if (!filename || !conf) {
        fprintf(stderr, "filename or conf is nullptr\n");
        return -1;
    }

    // 先给默认值
    conf->log_dir = "./log";
    conf->log_name = "undefined";
    conf->log_level = "info";
    conf->log_to_stderr = false;
    conf->public_ip = "";
    conf->ice_min_port = 0;
    conf->ice_max_port = 0;
    conf->rtcp_report_timer_interval = 500;

    YAML::Node config;
    try {
        config = YAML::LoadFile(filename);   // ← 挪进 try
    } catch (const YAML::Exception& e) {
        fprintf(stderr, "parse %s failed, line:%d col:%d error:%s\n",
                filename, e.mark.line + 1, e.mark.column + 1, e.msg.c_str());
        return -1;
    }

    // 小工具：取不到就保留默认值并打警告，而不是整体失败
    auto get = [&](const YAML::Node& parent, const char* key,
                   const char* path, auto& out) {
        try {
            auto n = parent[key];
            if (!n || !n.IsDefined()) {
                fprintf(stderr, "warn: '%s' not found, use default\n", path);
                return;
            }
            out = n.as<std::decay_t<decltype(out)>>();
        } catch (const YAML::Exception& e) {
            fprintf(stderr, "warn: '%s' bad value (%s), use default\n",
                    path, e.msg.c_str());
        }
    };

    auto log = config["log"];
    get(log, "log_dir",       "log.log_dir",       conf->log_dir);
    get(log, "log_name",      "log.log_name",      conf->log_name);
    get(log, "log_level",     "log.log_level",     conf->log_level);
    get(log, "log_to_stderr", "log.log_to_stderr", conf->log_to_stderr);

    auto ice = config["ice"];
    get(ice, "public_ip", "ice.public_ip", conf->public_ip);
    get(ice, "min_port",  "ice.min_port",  conf->ice_min_port);
    get(ice, "max_port",  "ice.max_port",  conf->ice_max_port);

    auto rr = config["rtp_rtcp"];
    get(rr, "rtcp_report_timer_interval",
        "rtp_rtcp.rtcp_report_timer_interval", conf->rtcp_report_timer_interval);

    // 必填项校验：public_ip 为空就报错退出
    if (conf->public_ip.empty()) {
        fprintf(stderr, "error: ice.public_ip is required\n");
        return -1;
    }

    return 0;
}*/

} // namespace xrtc


















