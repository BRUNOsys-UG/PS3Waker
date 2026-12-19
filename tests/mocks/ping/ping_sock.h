#pragma once
#include "lwip/ip_addr.h"
using esp_ping_handle_t=void*;
constexpr int ESP_OK=0;
struct esp_ping_config_t { ip_addr_t target_addr; unsigned count=0,timeout_ms=0,interval_ms=0; };
#define ESP_PING_DEFAULT_CONFIG() esp_ping_config_t{}
struct esp_ping_callbacks_t {
  void (*on_ping_success)(esp_ping_handle_t,void*)=nullptr;
  void (*on_ping_timeout)(esp_ping_handle_t,void*)=nullptr;
  void (*on_ping_end)(esp_ping_handle_t,void*)=nullptr;
  void *cb_args=nullptr;
};
inline esp_ping_callbacks_t mockCallbacks;
inline bool mockRunning=false, mockStartFail=false, mockCreateFail=false;
inline int esp_ping_new_session(const esp_ping_config_t *c,const esp_ping_callbacks_t *cb,esp_ping_handle_t *out){
  if(mockCreateFail)return -1;
  if(c->count!=1||c->timeout_ms!=1000||c->interval_ms!=1000||mockRunning)return -1;
  mockCallbacks=*cb;*out=&mockCallbacks;return ESP_OK;
}
inline int esp_ping_start(esp_ping_handle_t){if(mockStartFail)return -1;mockRunning=true;return ESP_OK;}
inline int esp_ping_delete_session(esp_ping_handle_t){if(mockRunning)return -1;return ESP_OK;}
inline void mockFinish(bool reply){
  auto h=&mockCallbacks;auto a=mockCallbacks.cb_args;
  (reply?mockCallbacks.on_ping_success:mockCallbacks.on_ping_timeout)(h,a);
  mockRunning=false;mockCallbacks.on_ping_end(h,a);
}
