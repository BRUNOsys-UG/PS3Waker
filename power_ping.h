// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <atomic>
#include "ping/ping_sock.h"
#include "lwip/ip_addr.h"

// Only the Arduino loop creates/deletes sessions; the SDK ping task reports
// completion via atomics. An in-flight session is drained even after an IP or
// network change, but its result is discarded. Never touches Bluetooth.
class PowerPing {
 public:
  bool running() const {return handle_!=nullptr;}
  void invalidate(){discard_=true;}
  bool begin(const char *ip){
    if(running())return false;
    esp_ping_config_t cfg=ESP_PING_DEFAULT_CONFIG();
    if(!ipaddr_aton(ip,&cfg.target_addr))return false;
    cfg.count=1;cfg.timeout_ms=1000;cfg.interval_ms=1000;
    esp_ping_callbacks_t callbacks{};
    callbacks.on_ping_success=success;
    callbacks.on_ping_timeout=timeout;
    callbacks.on_ping_end=end;
    callbacks.cb_args=this;
    result_.store(PowerMonitor::Result::Error);
    done_.store(false);discard_=false;
    if(esp_ping_new_session(&cfg,&callbacks,&handle_)!=ESP_OK){handle_=nullptr;return false;}
    if(esp_ping_start(handle_)!=ESP_OK){
      esp_ping_delete_session(handle_);handle_=nullptr;return false;
    }
    return true;
  }
  bool take(PowerMonitor::Result &result){
    if(!running()||!done_.load())return false;
    // The session has completed its only ping; deletion is legal at this point.
    if(esp_ping_delete_session(handle_)!=ESP_OK)return false;
    handle_=nullptr;
    if(discard_)return false;
    result=result_.load();return true;
  }
 private:
  static void success(esp_ping_handle_t,void *arg){
    static_cast<PowerPing*>(arg)->result_.store(PowerMonitor::Result::Reply);
  }
  static void timeout(esp_ping_handle_t,void *arg){
    static_cast<PowerPing*>(arg)->result_.store(PowerMonitor::Result::Timeout);
  }
  static void end(esp_ping_handle_t,void *arg){
    static_cast<PowerPing*>(arg)->done_.store(true);
  }
  esp_ping_handle_t handle_=nullptr;
  std::atomic<PowerMonitor::Result> result_{PowerMonitor::Result::Error};
  std::atomic<bool> done_{false};
  bool discard_=false;
};
