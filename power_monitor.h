// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <cstring>

struct PowerMonitorConfig {
  uint32_t version=1;
  char ip[16]={};
  uint8_t validated=0;
  uint8_t reserved[3]={};
};

// Accept only canonical unicast IPv4 literals (or empty to disable).
inline bool validPowerIp(const char *s) {
  if(!s || !*s) return s!=nullptr;
  unsigned octets[4]={};
  for(unsigned i=0;i<4;++i) {
    unsigned digits=0;
    while(*s>='0'&&*s<='9') {
      if(digits&&octets[i]==0)return false;
      octets[i]=octets[i]*10+unsigned(*s++-'0');
      if(++digits>3||octets[i]>255)return false;
    }
    if(!digits)return false;
    if(i<3){if(*s++!='.')return false;}else if(*s)return false;
  }
  return octets[0]!=0&&octets[0]!=127&&octets[0]<224;
}

class PowerMonitor {
 public:
  static constexpr uint32_t intervalMs=5000;
  static constexpr unsigned missLimit=3;
  enum class Result { Reply, Timeout, Error };
  void configure(bool enabled,bool validated) {
    enabled_=enabled;validated_=enabled&&validated;
    online_=false;reset(enabled?"waiting_wifi":"disabled");
  }
  void link(bool online,uint32_t now) {
    online=enabled_&&online;
    if(online==online_)return;
    online_=online;reset(online?"waiting_reply":enabled_?"waiting_wifi":"disabled");
    next_=now;
  }
  bool due(uint32_t now) const {return online_&&int32_t(now-next_)>=0;}
  void started(uint32_t now){next_=now+intervalMs;}
  bool observe(Result result) {
    if(!online_)return false;
    if(result==Result::Reply){
      const bool newlyValidated=!validated_;
      validated_=true;misses_=0;power_="on";result_="reply";return newlyValidated;
    }
    if(result==Result::Error){
      reset("error");return false;
    }
    if(misses_<missLimit)++misses_;
    result_="timeout";
    if(misses_>=missLimit)power_=validated_?"off":"unknown";
    return false;
  }
  const char *power() const {return power_;}
  const char *result() const {return result_;}
  unsigned misses() const {return misses_;}
  // If monitoring is configured, require a successful latest echo before a
  // shutdown command that would otherwise wake a sleeping PS3.
  bool shutdownAllowed() const {return !enabled_||(online_&&misses_==0&&!std::strcmp(result_,"reply"));}
  bool validated() const {return validated_;}
 private:
  void reset(const char *result){power_="unknown";result_=result;misses_=0;}
  bool enabled_=false,online_=false,validated_=false;
  uint32_t next_=0;
  unsigned misses_=0;
  const char *power_="unknown",*result_="disabled";
};
