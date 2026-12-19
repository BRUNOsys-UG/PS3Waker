// SPDX-License-Identifier: GPL-3.0-only
#include "../power_monitor.h"
#include "../power_ping.h"
#include <cassert>
#include <cstdio>
#include <string>
int main(){
  using R=PowerMonitor::Result;
  for(auto s:{"","192.168.1.50","10.0.0.1","1.2.3.4"})assert(validPowerIp(s));
  for(auto s:{"0.0.0.0","127.0.0.1","224.0.0.1","1.2.3.256","1.2.3","1.2.3.4x","1.2.03.4","1.2.3.4.5","255.255.255.255","1.2.3.","-1.2.3.4","1.2.3.4 "})assert(!validPowerIp(s));
  PowerMonitor m;auto power=[&](const char *s){assert(std::string(m.power())==s);};
  assert(m.shutdownAllowed());m.configure(true,false);assert(!m.shutdownAllowed());power("unknown");assert(!m.due(0));
  m.link(true,100);assert(m.due(100));m.started(100);assert(!m.due(5099));assert(m.due(5100));
  for(int i=0;i<4;i++)assert(!m.observe(R::Timeout));
  power("unknown");assert(m.misses()==3);
  assert(m.observe(R::Reply));power("on");assert(m.shutdownAllowed());assert(m.validated()&&m.misses()==0);
  assert(!m.observe(R::Timeout));power("on");assert(!m.shutdownAllowed());
  m.observe(R::Timeout);power("on");m.observe(R::Timeout);power("off");
  m.observe(R::Reply);power("on");
  m.observe(R::Error);power("unknown");assert(m.misses()==0);
  m.link(false,200);power("unknown");assert(!m.shutdownAllowed());assert(!m.due(100000));m.observe(R::Reply);power("unknown");
  m.link(true,300);assert(m.due(300));for(int i=0;i<3;i++)m.observe(R::Timeout);power("off");
  m.configure(true,true);m.link(true,0xffffff00U);m.started(0xffffff00U);assert(!m.due(0));assert(m.due(4744));
  for(int i=0;i<3;i++)m.observe(R::Timeout);
  power("off");m.configure(true,false);power("unknown");assert(!m.validated());
  m.configure(false,false);assert(m.shutdownAllowed());m.link(true,0);assert(!m.due(0));power("unknown");
  PowerPing p;R r=R::Error;
  assert(p.begin("192.168.1.50"));assert(!p.begin("192.168.1.50"));assert(!p.take(r));
  mockFinish(true);assert(p.take(r)&&r==R::Reply&&!p.running());
  assert(p.begin("192.168.1.50"));mockFinish(false);assert(p.take(r)&&r==R::Timeout);
  assert(p.begin("192.168.1.50"));p.invalidate();mockFinish(true);assert(!p.take(r)&&!p.running());
  mockCreateFail=true;assert(!p.begin("192.168.1.50"));mockCreateFail=false;
  mockStartFail=true;assert(!p.begin("192.168.1.50")&&!p.running());mockStartFail=false;
  assert(p.begin("192.168.1.50"));mockFinish(true);assert(p.take(r)&&r==R::Reply);
  puts("PASS: IPv4 validation, power inference, debounce, verification, Wi-Fi loss, wraparound, asynchronous ping lifecycle and stale result rejection");
}
