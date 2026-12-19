// SPDX-License-Identifier: GPL-3.0-only
#include <cassert>
#include <cstdio>
#include <string>
#include <cstring>
#include "../power_monitor.h"
using String=std::string;
static PowerMonitor g_power;
static PowerMonitorConfig g_power_config;
static bool g_storage_ready=true,g_apply_network=false,online=false;
static bool staOnline(){return online;}
static bool resetPending(){return false;}
static uint32_t clockMs=0;
static uint32_t millis(){return clockMs;}
static struct {struct IP {String toString(){return "192.168.1.50";}};IP localIP(){return {};}} WiFi;
static struct {void println(const char*){} template<class...T>void printf(const char*,T...){} } Serial;
static struct {
  PowerMonitorConfig saved{};bool exists=false,fail=false;unsigned writes=0;
  size_t getBytesLength(const char*k){assert(!strcmp(k,"power_monitor"));return exists?sizeof(saved):0;}
  size_t getBytes(const char*,void*p,size_t n){assert(exists&&n==sizeof(saved));memcpy(p,&saved,n);return n;}
  size_t putBytes(const char*k,const void*p,size_t n){
    assert(!strcmp(k,"power_monitor")&&n==sizeof(saved));if(fail)return 0;
    memcpy(&saved,p,n);exists=true;++writes;return n;
  }
}g_prefs;
static struct {int code=0;void send(int c,const char*,const char*){code=c;}}g_server;
static String input;
template<size_t N>static bool formText(const char*k,char(&target)[N]){
  assert(!strcmp(k,"ps3_ip"));if(input.size()>=N)return false;
  memcpy(target,input.c_str(),input.size()+1);return true;
}
static void redirectRoot(){g_server.code=303;}
#include "../power_service.h"
int main(){
  auto power=[](const char*s){assert(String(g_power.power())==s);};
  loadPowerSettings();servicePowerMonitor();assert(!g_ping.running());power("unknown");
  input="invalid";handlePowerSettings();assert(g_server.code==400&&!g_prefs.exists);
  input="192.168.1.100";handlePowerSettings();assert(g_server.code==303&&g_prefs.writes==1);
  assert(powerMonitorHtml().find("192.168.1.100")!=String::npos);
  online=true;servicePowerMonitor();assert(g_ping.running());
  mockFinish(true);servicePowerMonitor();power("on");assert(g_prefs.saved.validated==1&&g_prefs.writes==2);
  clockMs+=5000;servicePowerMonitor();mockFinish(true);servicePowerMonitor();assert(g_prefs.writes==2);
  clockMs+=5000;servicePowerMonitor();assert(g_ping.running());
  input="192.168.1.101";handlePowerSettings();power("unknown");assert(g_prefs.saved.validated==0);
  mockFinish(true);servicePowerMonitor();power("unknown");assert(g_ping.running());
  mockFinish(true);servicePowerMonitor();power("on");assert(g_prefs.saved.validated==1);
  clockMs+=5000;servicePowerMonitor();online=false;servicePowerMonitor();power("unknown");
  mockFinish(true);servicePowerMonitor();power("unknown");assert(!g_ping.running());
  loadPowerSettings();online=true;servicePowerMonitor();
  for(int i=0;i<3;i++){mockFinish(false);servicePowerMonitor();if(i!=2){clockMs+=5000;servicePowerMonitor();}}
  power("off");assert(g_prefs.writes==4);
  input="192.168.1.55";g_prefs.fail=true;handlePowerSettings();assert(g_server.code==500);power("off");
  g_prefs.fail=false;input="";handlePowerSettings();power("unknown");servicePowerMonitor();assert(!g_ping.running());
  input="192.168.1.50";handlePowerSettings();servicePowerMonitor();assert(!g_ping.running());assert(String(g_power.result())=="error");
  puts("PASS: actual power service settings, one-time validation persistence, reboot, invalid/stale replies, STA loss, failed writes, disable and self-address protection");
}
