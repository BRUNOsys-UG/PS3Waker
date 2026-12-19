#include "../ps3_radio.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace ps3;
constexpr Address host{1,2,3,4,5,6};
struct Fixture {
  Bond saved{};unsigned writes=0;uint32_t t=0;
  Radio radio{[&](const Bond&b){saved=b;++writes;return true;}};
  std::vector<Bytes> frames;
  void ev(uint8_t code,Bytes p){Bytes b{4,code,uint8_t(p.size())};append(b,p);radio.input(b.data(),b.size(),t);}
  void cc(uint16_t op,uint8_t status=0){Bytes b{1};le(b,op);b.push_back(status);if(op==0x1005)append(b,{0x40,0x00,0x00,0x08,0x00,0x00,0x00});ev(0x0e,b);}
  void drain(){Bytes b;unsigned i=0;while(radio.next(b)){assert(++i<100);frames.push_back(b);if(b[0]==1)cc(le16(b.data()+1));else if(b[0]==2)ev(0x13,{1,1,0,1,0});}}
  void init(Bond b={}){radio.begin(b,t);drain();assert(radio.ready()&&!radio.busy());frames.clear();}
  void input(uint16_t cid,const Bytes&data){auto b=l2capPacket(1,cid,data);radio.input(b.data(),b.size(),t);}
  void sig(uint8_t code,uint8_t id,Bytes b){input(1,signal(code,id,b));drain();}
  void incoming(){Bytes b(host.begin(),host.end());append(b,{0x48,0x04,0,1});ev(4,b);drain();}
  void connected(){Bytes b{0,1,0};b.insert(b.end(),host.begin(),host.end());append(b,{1,0});ev(3,b);drain();}
  void disconnected(){ev(5,{0,1,0,0x16});drain();}
  void advance(uint32_t ms){t+=ms;radio.tick(t);drain();}
  bool commandSeen(uint16_t op){return std::any_of(frames.begin(),frames.end(),[&](const Bytes&b){return b[0]==1&&le16(b.data()+1)==op;});}
  bool reportSeen(const Bytes&r){return std::any_of(frames.begin(),frames.end(),[&](const Bytes&b){return b.size()==9+r.size()&&b[0]==2&&std::equal(r.begin(),r.end(),b.begin()+9);});}
  void cfg(uint16_t local,uint16_t remote,uint8_t id){Bytes b;le(b,local);le(b,0);sig(4,id,b);b.clear();le(b,local);le(b,0);le(b,0);sig(5,uint8_t(id+1),b);(void)remote;}
  void inboundHid(){
    sig(2,1,{0x11,0,0x60,0});cfg(0x41,0x60,3);
    sig(2,5,{0x13,0,0x61,0});cfg(0x42,0x61,7);
  }
  void outgoingHid(){
    sig(3,10,{0x60,0,0x41,0,0,0,0,0});cfg(0x41,0x60,11);
    sig(3,13,{0x61,0,0x42,0,0,0,0,0});cfg(0x42,0x61,14);
  }
};
int main(){
  const auto ps=remoteReport(Key::PS),release=remoteReport();
  assert(ps==Bytes({0xa1,1,0,0,1,0x43,0xff,0xff,0xff,0xff,0xff,1,5}));
  assert(release==Bytes({0xa1,1,0,0,0,0xff,0xff,0xff,0xff,0xff,0xff,0,5}));
  assert(remoteReport(Key::Enter)[4]==8&&remoteReport(Key::Cross)[3]==0x40);
  assert(remoteReport(Key::Up)[2]==0x10&&remoteReport(Key::Down)[2]==0x40);
  auto hid=attributes(false),pnp=attributes(true);
  assert(std::any_of(pnp.begin(),pnp.end(),[](const Attribute&a){return a.first==0x0201&&a.second==u16(0x054c);}));
  assert(std::any_of(pnp.begin(),pnp.end(),[](const Attribute&a){return a.first==0x0202&&a.second==u16(0x0306);}));
  assert(std::any_of(hid.begin(),hid.end(),[](const Attribute&a){return a.first==0x0100&&a.second==str("BD Remote Control");}));
  auto s=sdp({6,0,1,0,15,0x35,3,0x19,0x11,0x24,0xff,0xff,0x35,5,0x0a,0,0,0xff,0xff,0});
  assert(s.size()>8&&s[0]==7);
  Fixture f;f.init();assert(!f.radio.paired());
  assert(std::strcmp(f.radio.press(Key::PS,0),"Register BD remote first")==0);
  f.incoming();assert(f.commandSeen(0x040a));f.frames.clear();
  assert(!std::strcmp(f.radio.pair(0),"accepted"));f.drain();f.incoming();f.connected();
  // SDP-only connection may end before HID registration: preserve candidate and window.
  f.disconnected();assert(f.radio.state()==Radio::State::Pairing&&f.writes==0);
  f.incoming();f.connected();
  Bytes a(host.begin(),host.end());Bytes k=a;k.resize(22,0x5a);k.push_back(4);f.ev(0x18,k);
  f.inboundHid();f.advance(1);assert(f.reportSeen(release));assert(!f.reportSeen(ps)&&!f.radio.paired());
  f.advance(1500);assert(f.radio.paired()&&f.saved.hasKey()&&f.writes==1&&f.commandSeen(0x0406));
  assert(f.frames.back()==disconnect(1));f.disconnected();
  Fixture w;w.init(f.saved);assert(w.radio.paired()&&!w.commandSeen(0x0405));
  assert(!std::strcmp(w.radio.press(Key::PS,0),"accepted"));w.drain();w.connected();assert(w.commandSeen(0x0411));
  assert(!w.reportSeen(ps));w.ev(0x06,{0,1,0});w.drain();w.outgoingHid();w.advance(1);
  assert(w.reportSeen(release)&&!w.reportSeen(ps)); // battery/neutral first
  w.frames.clear();w.advance(1);assert(w.reportSeen(ps)&&!w.reportSeen(release));
  // GET_REPORT during a held key reports current key and full battery.
  w.input(0x41,{0x41,1});w.drain();assert(w.frames.back().back()==5);
  w.advance(179);assert(!w.reportSeen(release));w.advance(1);assert(w.reportSeen(release));w.advance(180);assert(w.frames.back()==disconnect(1));w.disconnected();assert(!w.radio.busy()&&!w.radio.connected()&&!std::strcmp(w.radio.consolePower(),"unknown"));
  // No key case: registration on a no-PIN host is permitted only during explicit registration.
  Fixture noKey;noKey.init();noKey.radio.pair(0);noKey.drain();noKey.incoming();noKey.connected();noKey.inboundHid();noKey.advance(1);noKey.advance(1500);assert(noKey.saved.valid()&&!noKey.saved.hasKey());
  Fixture menu;menu.init(noKey.saved);assert(!strcmp(menu.radio.openPowerMenu(0),"accepted"));menu.drain();menu.connected();menu.outgoingHid();menu.advance(1);
  assert(menu.reportSeen(release)&&!menu.reportSeen(ps));menu.frames.clear();menu.advance(1);assert(menu.reportSeen(ps));menu.advance(1999);assert(!menu.reportSeen(release));menu.advance(1);assert(menu.reportSeen(release));menu.advance(180);
  assert(menu.radio.menuSession()&&menu.radio.menuReady()&&menu.radio.busy()&&menu.radio.connected());
  assert(!menu.commandSeen(0x0406));
  assert(strcmp(menu.radio.press(Key::PS,menu.t),"accepted")!=0);
  assert(strcmp(menu.radio.probe(menu.t),"accepted")!=0);
  // Two confirmation keys use the very same ACL/HID session.
  for(Key key:{Key::Down,Key::Cross,Key::Cross}){
    menu.frames.clear();assert(!strcmp(menu.radio.press(key,menu.t),"accepted"));assert(!menu.radio.menuReady());
    menu.advance(1);assert(menu.reportSeen(remoteReport(key)));menu.advance(180);assert(menu.reportSeen(release));
    menu.advance(180);assert(menu.radio.menuReady()&&!menu.commandSeen(0x0405)&&!menu.commandSeen(0x0406));
  }
  menu.advance(29999);assert(menu.radio.menuReady());menu.advance(1);
  assert(menu.frames.back()==disconnect(1));menu.disconnected();assert(!menu.radio.busy()&&!menu.radio.menuSession());
  Fixture explicitClose;explicitClose.init(noKey.saved);explicitClose.radio.openPowerMenu(0);explicitClose.drain();explicitClose.connected();explicitClose.outgoingHid();explicitClose.advance(1);explicitClose.advance(1);explicitClose.advance(2000);explicitClose.advance(180);
  assert(explicitClose.radio.menuReady());assert(!strcmp(explicitClose.radio.endMenu(explicitClose.t),"accepted"));explicitClose.drain();assert(explicitClose.frames.back()==disconnect(1));
  Fixture unexpected;unexpected.init(noKey.saved);unexpected.radio.openPowerMenu(0);unexpected.drain();unexpected.connected();unexpected.outgoingHid();unexpected.advance(1);unexpected.advance(1);unexpected.advance(2000);unexpected.advance(180);unexpected.disconnected();
  assert(!unexpected.radio.menuSession()&&!unexpected.radio.busy()&&!strcmp(unexpected.radio.consolePower(),"unknown"));
  // Automated Power Off: exactly one ACL/HID session and PS + Enter + Enter.
  auto startOff=[&](Fixture &off){
    off.init(noKey.saved);assert(!strcmp(off.radio.powerOff(off.t),"accepted"));
    assert(off.radio.powerOffActive()&&off.radio.busy()&&!off.radio.menuSession());
    off.drain();off.connected();off.outgoingHid();off.advance(1);
    assert(off.reportSeen(release));off.frames.clear();off.advance(1);
    assert(off.reportSeen(ps));off.advance(1999);assert(!off.reportSeen(release));
    off.advance(1);assert(off.reportSeen(release));off.advance(180);
    assert(!off.radio.menuReady()&&!off.radio.menuSession());
    assert(strcmp(off.radio.endMenu(off.t),"accepted")!=0);
    assert(strcmp(off.radio.press(Key::Cross,off.t),"accepted")!=0);
    assert(strcmp(off.radio.powerOff(off.t),"accepted")!=0);
  };
  Fixture off;startOff(off);
  auto enter=remoteReport(Key::Enter);
  for(unsigned i=0;i<2;++i){
    off.frames.clear();off.advance(819);assert(!off.reportSeen(enter));
    off.advance(1);assert(!off.reportSeen(enter)); // schedule only
    off.advance(1);assert(off.reportSeen(enter)&&!off.reportSeen(release));
    off.advance(179);assert(!off.reportSeen(release));off.advance(1);assert(off.reportSeen(release));
    off.advance(180);assert(!off.commandSeen(0x0405)&&!off.commandSeen(0x0406));
  }
  off.advance(819);assert(!off.commandSeen(0x0406));
  off.advance(1);assert(off.frames.back()==disconnect(1));
  assert(off.radio.powerOffActive());off.disconnected();
  assert(!off.radio.powerOffActive()&&!off.radio.busy()&&!strcmp(off.radio.consolePower(),"unknown"));
  assert(strstr(off.radio.status(),"sequence sent"));
  Fixture abort;startOff(abort);abort.disconnected();abort.frames.clear();abort.advance(5000);
  assert(!abort.radio.busy()&&!abort.radio.powerOffActive()&&!abort.reportSeen(enter)&&!abort.commandSeen(0x0405));
  assert(strstr(abort.radio.status(),"interrupted"));
  // PS3 may close the link itself immediately after the final release.
  Fixture hostOff;startOff(hostOff);
  for(unsigned i=0;i<2;++i){hostOff.advance(820);hostOff.advance(1);hostOff.advance(180);hostOff.advance(180);}
  hostOff.disconnected();assert(strstr(hostOff.radio.status(),"sequence sent")&&!hostOff.radio.busy());
  // Diagnostic opens no HID channels and never sends a key or claims power state.
  Fixture probe;probe.init(f.saved);assert(!std::strcmp(probe.radio.probe(0),"accepted"));probe.drain();probe.connected();assert(probe.radio.probeAcl());assert(!probe.commandSeen(0x0411));probe.sig(9,1,{});assert(!std::strcmp(probe.radio.probeResult(),"echo_reply"));assert(probe.frames.back()==disconnect(1));probe.disconnected();assert(!probe.radio.probeActive()&&!probe.reportSeen(ps)&&!std::strcmp(probe.radio.consolePower(),"unknown"));
  Fixture timeout;timeout.init(f.saved);timeout.radio.press(Key::Enter,0);timeout.drain();timeout.advance(10000);assert(timeout.commandSeen(0x0408)&&!timeout.radio.busy());
  std::puts("PASS: BD remote report layout, SDP identification, explicit registration, persisted key and no-key registration, authenticated wake report and release, power menu retained HID session and navigation, automatic Power Off sequence and interrupted session, full battery report, normal disconnect, manual probe and timeout");
}
