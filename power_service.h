// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "power_ping.h"

static PowerPing g_ping;
static bool g_power_link=false;
static void applyPowerSettings(){
  g_ping.invalidate();
  g_power_link=false;
  g_power.configure(g_power_config.ip[0]!=0,g_power_config.validated==1);
}
static void loadPowerSettings(){
  PowerMonitorConfig config{};
  if(g_storage_ready && g_prefs.getBytesLength("power_monitor")==sizeof(config) &&
      g_prefs.getBytes("power_monitor",&config,sizeof(config))==sizeof(config) &&
      config.version==1 && config.ip[15]==0 && config.validated<=1 && validPowerIp(config.ip))
    g_power_config=config;
  applyPowerSettings();
}
static bool storePowerSettings(const PowerMonitorConfig &config){
  return g_storage_ready&&g_prefs.putBytes("power_monitor",&config,sizeof(config))==sizeof(config);
}
static void handlePowerSettings(){
  if(resetPending()||g_apply_network){g_server.send(409,"text/plain","Network or reset operation active");return;}
  PowerMonitorConfig config{};
  if(!formText("ps3_ip",config.ip)||!validPowerIp(config.ip)){
    g_server.send(400,"text/plain","Enter a valid PS3 IPv4 address or leave it empty");return;
  }
  if(!strcmp(config.ip,g_power_config.ip)){redirectRoot();return;}
  if(!storePowerSettings(config)){g_server.send(500,"text/plain","Could not save power monitor settings");return;}
  g_power_config=config;applyPowerSettings();redirectRoot();
}
static String powerMonitorHtml(){
  return String("<details class='panel' id='power-panel'><summary>Power state monitoring</summary><p id='power-monitor-status' class='hint' aria-live='polite'>Loading...</p><form method='post' action='/power/settings' data-success='Power monitor settings saved.'><label>PS3 IPv4 address<input name='ps3_ip' maxlength='15' value='")+
    g_power_config.ip+"'></label><p class='hint'>Use a reserved IP address in your home network. Leave it empty to disable. A reply indicates On; after the first verified reply, three consecutive timeouts indicate inferred Standby. Network failures may also cause timeouts. No Bluetooth connection is opened.</p><button class='save'>Save power monitor settings</button></form></details>";
}
static void servicePowerMonitor(){
  const uint32_t now=millis();
  const bool online=g_power_config.ip[0]&&staOnline()&&!g_apply_network&&!resetPending();
  if(online!=g_power_link){g_ping.invalidate();g_power_link=online;g_power.link(online,now);}
  PowerMonitor::Result result;
  if(g_ping.take(result)&&online){
    if(g_power.observe(result)){
      PowerMonitorConfig config=g_power_config;config.validated=1;
      if(storePowerSettings(config))g_power_config=config;
      else Serial.println("Power monitor: could not persist first verified reply");
    }
  }
  if(!g_ping.running()&&g_power.due(now)){
    g_power.started(now);
    // Never mistake a ping to the ESP32 itself for the console.
    if(WiFi.localIP().toString()==g_power_config.ip||!g_ping.begin(g_power_config.ip))
      g_power.observe(PowerMonitor::Result::Error);
  }
  static const char *last=nullptr;
  if(last!=g_power.power()){last=g_power.power();Serial.printf("Console power (ICMP): %s\n",last);}
}
