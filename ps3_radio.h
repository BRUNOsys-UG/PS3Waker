// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ps3_protocol.h"
#include <deque>
#include <functional>
namespace ps3 {
class Radio {
public:
  enum class State { Init, Idle, Pairing, PairLink, Connecting, HID, Probe, Closing, Cancelling, Failed };
  using Save=std::function<bool(const Bond&)>;
  explicit Radio(Save save):save_(std::move(save)){}
  void begin(const Bond &b,uint32_t now) {
    bond_=b;state_=State::Init;since_=now;
    queue(0x0c03,{});queue(0x0c01,{0xff,0xff,0xfb,0xff,0x07,0xf8,0xbf,0x3d});
    Bytes name(248,0);const char*n="BD Remote Control";std::memcpy(name.data(),n,std::strlen(n));queue(0x0c13,name);
    queue(0x0c24,{0x0c,0x25,0x00});queue(0x0c18,{0x00,0x20});queue(0x0c1a,{0});
    queue(0x0c20,{0});queue(0x0c56,{1});queue(0x1005,{});
  }
  bool ready()const{return state_!=State::Init&&state_!=State::Failed;}
  bool busy()const{return state_!=State::Idle&&state_!=State::Failed;}
  bool menuSession()const{return menuSession_&&!shutdown_&&(state_==State::Connecting||state_==State::HID);}
  bool menuReady()const{return menuSession()&&state_==State::HID&&step_==3&&hidReady()&&drained();}
  bool paired()const{return bond_.valid();}
  bool connected()const{return handle_!=0xffff;}
  State state()const{return state_;}
  const Bond&bond()const{return bond_;}
  const char*status()const{return result_;}
  const char*consolePower()const{return "unknown";}
  const char*probeResult()const{return probeResult_;}
  bool probeActive()const{return probing_;}
  bool probeAcl()const{return probeAcl_;}
  bool probeHostSignal()const{return probeSignal_;}
  uint8_t probeHciStatus()const{return hci_;}
  uint8_t probeDisconnectReason()const{return disconnect_;}
  const char*pair(uint32_t now) {
    if(!ready()||busy())return "Bluetooth busy or unavailable";
    if(paired())return "Remove saved pairing first";
    candidate_=Bond{};pairAt_=since_=now;state_=State::Pairing;result_="Register BD Remote Control on PS3";queue(0x0c1a,{3});return "accepted";
  }
  bool forget(){if(busy()||connected()||!save_(Bond{}))return false;bond_=Bond{};result_="Pairing removed";return true;}
  const char*press(Key key,uint32_t now,uint32_t hold=180) {
    if(key==Key::None||hold<100||hold>3000)return "Invalid remote action";
    if(menuSession()){
      if(!menuReady())return "Power menu busy";
      if(!menuKey(key)||hold!=180)return "Finish the power menu first";
      key_=key;hold_=hold;step_=0;since_=now;result_="Sending menu key";return "accepted";
    }
    if(!ready()||busy())return "Bluetooth busy or unavailable";
    if(!paired())return "Register BD remote first";
    key_=key;hold_=hold;menuSession_=false;probing_=false;step_=0;startConnect(now);return "accepted";
  }
  const char*openPowerMenu(uint32_t now){return startMenu(now,false);}
  const char*powerOff(uint32_t now){return startMenu(now,true);}
  bool powerOffActive()const{return shutdown_&&(state_==State::Connecting||state_==State::HID||state_==State::Closing||state_==State::Cancelling);}
  const char*endMenu(uint32_t now){
    if(!menuReady())return "No idle power menu session";
    close(now,"Power menu session ended");return "accepted";
  }
  const char*probe(uint32_t now) {
    if(!ready()||busy())return "Bluetooth busy or unavailable";
    if(!paired())return "Register BD remote first";
    probing_=true;probeAcl_=probeSignal_=false;hci_=disconnect_=0;probeResult_="connecting";startConnect(now);return "accepted";
  }
  void tick(uint32_t now) {
    if(state_==State::Init&&now-since_>=10000)fail("Bluetooth initialization timed out");
    if(state_==State::Pairing&&now-pairAt_>=60000)finish("Pairing timed out");
    if(state_==State::PairLink) {
      if(now-pairAt_>=60000||now-since_>=20000){close(now,"Pairing timed out");return;}
      if(hidReady()&&drained()&&!pairNeutral_) {sendL2(interrupt_.remote,remoteReport());pairNeutral_=true;neutralAt_=now;}
      if(hidReady()&&pairNeutral_&&drained()&&now-neutralAt_>=1500) {
        candidate_.registered=1;
        if(!candidate_.valid()||!save_(candidate_)){close(now,"Could not save registration");return;}
        bond_=candidate_;close(now,"Registration saved; verify PS3 confirmation");
      }
    }
    if(state_==State::Connecting&&now-since_>=10000){queue(0x0408,Bytes(bond_.address.begin(),bond_.address.end()));state_=State::Cancelling;since_=now;result_="Connection timed out";if(probing_)probeResult_="connect_timeout";}
    if(state_==State::HID) {
      // The power menu belongs to the remote's HID session. Keep it alive
      // between navigation keys, but bound the slot occupancy.
      if(menuSession_&&now-menuStarted_>=90000){close(now,"Power menu maximum duration reached");return;}
      if(step_==3){
        if(!hidReady()){close(now,"Power menu HID channels closed");return;}
        if(shutdown_){
          if(!drained()) {
            if(now-menuIdleAt_>=18000)close(now,"Power Off: HID delivery timed out");
            return;
          }
          // Delay after each released key, without dropping the HID session.
          if(now-buttonAt_<1000)return;
          if(shutdownStage_==2){close(now,"Power Off sequence sent; check console power state");return;}
          ++shutdownStage_;key_=Key::Enter;hold_=180;step_=0;since_=now;
          result_=shutdownStage_==1?"Power Off: first Enter":"Power Off: second Enter";
          return;
        }
        if(now-menuIdleAt_>=30000)close(now,"Power menu idle timeout; disconnected");
        return;
      }
      if(now-since_>=18000){close(now,"HID handshake or delivery timed out");return;}
      if(!authReady_)return;
      if(channelReady(control_)&&!interrupt_.remote)openHid(interrupt_,0x13);
      if(!hidReady()||!drained())return;
      // Publish an initial neutral report, including battery state, even
      // before the first button. Do not send it between menu presses.
      if(!sessionNeutral_){sendL2(interrupt_.remote,remoteReport());sessionNeutral_=true;return;}
      if(step_==0){sendL2(interrupt_.remote,remoteReport(key_));step_=1;buttonAt_=now;result_=shutdown_?(shutdownStage_==0?"Power Off: holding PS":shutdownStage_==1?"Power Off: first Enter pressed":"Power Off: second Enter pressed"):"Remote button pressed";}
      else if(step_==1&&now-buttonAt_>=hold_){sendL2(interrupt_.remote,remoteReport());step_=2;buttonAt_=now;}
      else if(step_==2&&now-buttonAt_>=180){
        if(menuSession_){step_=3;menuIdleAt_=now;result_=shutdown_?"Power Off: waiting after release":"Power menu ready; select shutdown and confirm";}
        else close(now,"Remote report delivered; console state unknown");
      }
    }
    if(state_==State::Probe&&now-since_>=3000){probeResult_=drained()?"echo_timeout":"echo_delivery_unconfirmed";close(now,"Probe finished; console state unknown");}
    if((state_==State::Cancelling||state_==State::Closing)&&now-since_>=6000)fail("Bluetooth cleanup timed out; restart required");
  }
  bool next(Bytes &frame) {
    if(!commands_.empty()&&credits_&&!inflight_){frame=std::move(commands_.front());commands_.pop_front();inflight_=le16(frame.data()+1);--credits_;return true;}
    if(!acl_.empty()&&aclCredit_&&connected()){frame=std::move(acl_.front());acl_.pop_front();--aclCredit_;return true;}
    return false;
  }
  void input(const uint8_t*p,size_t n,uint32_t now){
    if(!n)return;
    if(state_==State::Failed){
      // Track credits only for the best-effort cleanup; never resume operation.
      if(p[0]==4&&n>=7&&size_t(p[2])+3==n){
        if(p[1]==0x0e){credits_=p[3];if(le16(p+4)==inflight_)inflight_=0;}
        else if(p[1]==0x0f){credits_=p[4];if(le16(p+5)==inflight_)inflight_=0;}
        else if(p[1]==0x05&&!p[3]&&le16(p+4)==handle_)clearLink();
      }
      return;
    }
    if(p[0]==4&&n>=3&&size_t(p[2])+3==n)event(p[1],p+3,n-3,now);
    else if(p[0]==2)receiveAcl(p,n,now);
  }
  void transportFailed(){fail("Bluetooth transport overflow; restart required");}
private:
  struct Channel{uint16_t local,remote;bool configured,peerConfigured;bool requested=false;};
  Save save_;Bond bond_{},candidate_{};State state_=State::Init;const char*result_="Initializing Bluetooth";
  const char*probeResult_="not_run";bool probing_=false,probeAcl_=false,probeSignal_=false,pairNeutral_=false,authReady_=false;
  bool menuSession_=false,sessionNeutral_=false,shutdown_=false;
  unsigned shutdownStage_=0;
  uint32_t menuStarted_=0,menuIdleAt_=0;
  static bool menuKey(Key k){return k==Key::Enter||k==Key::Cross||k==Key::Back||k==Key::Up||k==Key::Down||k==Key::Left||k==Key::Right;}
  uint8_t hci_=0,disconnect_=0,echoId_=0,signalId_=0;unsigned step_=0,credits_=1;
  Key key_=Key::None;uint32_t since_=0,pairAt_=0,neutralAt_=0,hold_=180,buttonAt_=0;
  uint16_t handle_=0xffff,inflight_=0,aclMtu_=0,aclCapacity_=0,aclCredit_=0;
  std::deque<Bytes>commands_,acl_;Bytes receive_;size_t receiveExpected_=0;
  Channel sdp_{0x40,0,false,false},control_{0x41,0,false,false},interrupt_{0x42,0,false,false};
  static Address address(const uint8_t*p){Address a{};std::copy(p,p+6,a.begin());return a;}
  static bool nonzero(const Address&a){return std::any_of(a.begin(),a.end(),[](uint8_t n){return n!=0;});}
  bool pairPeer(const Address&a)const{return state_==State::PairLink&&a==candidate_.address;}
  bool savedPeer(const Address&a)const{return paired()&&a==bond_.address&&(state_==State::Connecting||state_==State::HID||state_==State::Probe||state_==State::Closing);}
  uint8_t nextId(){return ++signalId_?signalId_:++signalId_;}
  bool drained()const{return acl_.empty()&&aclCredit_==aclCapacity_;}
  static bool channelReady(const Channel&c){return c.remote&&c.configured&&c.peerConfigured;}
  bool hidReady()const{return channelReady(control_)&&channelReady(interrupt_);}
  void queue(uint16_t op,const Bytes&p){if(commands_.size()>=32){fail("HCI queue overflow");return;}commands_.push_back(command(op,p));}
  void fail(const char*msg){state_=State::Failed;result_=msg;commands_.clear();acl_.clear();if(probing_)probeResult_="probe_failed";probing_=false;
    // Best-effort normal teardown if the controller still accepts HCI. Never
    // retry an already in-flight disconnect; require a restart on failure.
    if(connected()&&inflight_!=0x0406)commands_.push_back(disconnect(handle_));}
  void clearLink(){handle_=0xffff;acl_.clear();aclCredit_=aclCapacity_;receive_.clear();receiveExpected_=0;
    sdp_={0x40,0,false,false};control_={0x41,0,false,false};interrupt_={0x42,0,false,false};pairNeutral_=false;authReady_=false;sessionNeutral_=false;menuSession_=false;shutdown_=false;shutdownStage_=0;}
  void finish(const char*msg){clearLink();state_=State::Idle;probing_=false;result_=msg;queue(0x0c1a,{0});}
  void close(uint32_t now,const char*msg){result_=msg;acl_.clear();if(!connected()){finish(msg);return;}state_=State::Closing;since_=now;commands_.push_back(disconnect(handle_));}
  const char *startMenu(uint32_t now,bool shutdown){
    if(!ready()||busy())return "Bluetooth busy or unavailable";
    if(!paired())return "Register BD remote first";
    key_=Key::PS;hold_=2000;menuSession_=true;shutdown_=shutdown;shutdownStage_=0;
    menuStarted_=now;probing_=false;step_=0;startConnect(now);return "accepted";
  }
  void startConnect(uint32_t now){state_=State::Connecting;since_=now;result_=probing_?"Probe: connecting":shutdown_?"Connecting for Power Off":"Connecting for remote button";commands_.push_back(createConnection(bond_.address));}
  void openHid(Channel&c,uint16_t psm){if(c.remote||c.requested)return;c.requested=true;Bytes p;le(p,psm);le(p,c.local);sig(2,nextId(),p);}
  void commandResult(uint16_t op,uint8_t status,const uint8_t*p,size_t n,uint32_t now){
    if(op==inflight_)inflight_=0;
    if(state_==State::Init){
      // Some Classic controller revisions reject SSP mode; legacy no-PIN
      // BD registration can still be attempted.
      if(status&&op!=0x0c56){fail("Bluetooth initialization command rejected");return;}
      if(op==0x1005){if(n<8){fail("Invalid ACL buffers");return;}aclMtu_=le16(p+1);aclCapacity_=aclCredit_=le16(p+4);if(aclMtu_<27||!aclCapacity_){fail("Invalid ACL buffers");return;}state_=State::Idle;result_=paired()?"Ready":"Register BD remote";}
      return;
    }
    if(op==0x0408&&state_==State::Cancelling&&!status){finish(result_);return;}
    if(!status)return;
    if(probing_)hci_=status;
    if(op==0x0405&&state_==State::Connecting){if(probing_)probeResult_="connect_rejected";finish("Connection rejected");}
    else if(op==0x0409&&state_==State::PairLink){finish("Pairing connection rejected");}
    else if(op==0x0406||op==0x0c1a)fail("Bluetooth cleanup or scan rejected; restart required");
    else if((op==0x0411||op==0x040b||op==0x042b||op==0x042c)&&connected())close(now,"Authentication rejected");
  }
  void event(uint8_t code,const uint8_t*p,size_t n,uint32_t now){
    switch(code){
      case 0x0e:if(n>=4){credits_=p[0];commandResult(le16(p+1),p[3],p+3,n-3,now);}break;
      case 0x0f:if(n>=4){credits_=p[1];commandResult(le16(p+2),p[0],nullptr,0,now);}break;
      case 0x04:if(n>=10){
        const auto a=address(p);Bytes args(a.begin(),a.end());
        if(state_==State::Pairing&&p[9]==1&&(!nonzero(candidate_.address)||candidate_.address==a)){
          candidate_.address=a;state_=State::PairLink;since_=now;result_="BD registration connecting";args.push_back(1);queue(0x0409,args);queue(0x0c1a,{0});
        }else{args.push_back(0x0f);queue(0x040a,args);}
      }break;
      case 0x03:if(n>=11){
        const auto a=address(p+3);const auto h=uint16_t(le16(p+1)&0xfff);
        const bool intended=pairPeer(a)||((state_==State::Connecting||state_==State::Cancelling)&&a==bond_.address);
        if(p[0]){if(intended){if(probing_){hci_=p[0];probeResult_="connect_failed";}finish("Connection failed");}break;}
        if(!intended||p[9]!=1){commands_.push_back(disconnect(h));break;}
        handle_=h;aclCredit_=aclCapacity_;
        if(state_==State::Cancelling){close(now,result_);break;}
        if(state_==State::Connecting){
          since_=now;
          if(probing_){state_=State::Probe;probeAcl_=true;probeResult_="waiting_echo";echoId_=nextId();sig(8,echoId_,{});}
          else{state_=State::HID;if(bond_.hasKey())queue(0x0411,{uint8_t(h),uint8_t(h>>8)});else{authReady_=true;openHid(control_,0x11);}}
        }
      }break;
      case 0x17:if(n==6){auto a=address(p);if(savedPeer(a)&&bond_.hasKey())commands_.push_back(keyReply(bond_));else if(pairPeer(a)&&candidate_.hasKey())commands_.push_back(keyReply(candidate_));else queue(0x040c,Bytes(a.begin(),a.end()));}break;
      case 0x16:if(n==6){queue(0x040e,Bytes(p,p+6));}break; // No fixed legacy PIN for this remote.
      case 0x18:if(n>=23&&pairPeer(address(p)))std::copy(p+6,p+22,candidate_.key.begin());break;
      case 0x31:if(n>=6){auto a=address(p);Bytes r(p,p+6);if(pairPeer(a)){append(r,{3,0,2});queue(0x042b,r);}else{r.push_back(0x18);queue(0x0434,r);}}break;
      case 0x33:if(n>=10){auto a=address(p);queue(pairPeer(a)?0x042c:0x042d,Bytes(p,p+6));}break;
      case 0x36:if(n>=7&&p[0]&&pairPeer(address(p+1)))close(now,"Secure pairing failed");break;
      case 0x06:if(n>=3&&connected()&&le16(p+1)==handle_){if(p[0])close(now,"Authentication failed");else if(state_==State::HID){authReady_=true;openHid(control_,0x11);}}break;
      case 0x05:if(n>=4&&le16(p+1)==handle_){
        if(p[0]){fail("Disconnect failed; restart required");break;}
        if(probing_){disconnect_=p[3];if(state_==State::Probe)probeResult_="remote_disconnected";}
        if(state_==State::PairLink&&hidReady()&&pairNeutral_&&drained()&&(p[3]==0x13||p[3]==0x16)){
          candidate_.registered=1;
          if(candidate_.valid()&&save_(candidate_)){bond_=candidate_;finish("Registration saved; verify PS3 confirmation");}
          else finish("Could not save registration");
        }
        else if(state_==State::PairLink&&now-pairAt_<60000){clearLink();state_=State::Pairing;since_=now;result_="Waiting for BD HID registration";queue(0x0c1a,{3});}
        else if(state_==State::HID)finish(shutdown_?
          (shutdownStage_==2&&step_>=2&&drained()?"Power Off sequence sent; PS3 disconnected; check console power state":"Power Off interrupted by PS3 disconnect; check power state"):
          menuSession_?"PS3 closed power menu session; console state unknown":"Remote disconnected before report completion");
        else finish(result_);
      }break;
      case 0x13:if(n>=1&&size_t(p[0])*4+1<=n){for(unsigned i=0;i<p[0];++i)if((le16(p+1+4*i)&0xfff)==handle_)aclCredit_=uint16_t(std::min<unsigned>(aclCapacity_,unsigned(aclCredit_)+le16(p+3+4*i)));}break;
      case 0x10:fail("Bluetooth controller hardware error");break;
      default:break;
    }
  }
  void sendL2(uint16_t cid,const Bytes&data){
    if(!connected()||!cid||!aclMtu_)return;
    Bytes payload;le(payload,uint16_t(data.size()));le(payload,cid);append(payload,data);
    for(size_t off=0;off<payload.size();){if(acl_.size()>=48){fail("ACL queue overflow");return;}size_t count=std::min<size_t>(aclMtu_,payload.size()-off);Bytes f{2};le(f,uint16_t(handle_|(off?0x1000:0x2000)));le(f,uint16_t(count));f.insert(f.end(),payload.begin()+off,payload.begin()+off+count);acl_.push_back(std::move(f));off+=count;}
  }
  void sig(uint8_t code,uint8_t id,const Bytes&p){sendL2(1,signal(code,id,p));}
  Channel*channel(uint16_t cid){for(auto*c:{&sdp_,&control_,&interrupt_})if(c->local==cid)return c;return nullptr;}
  Channel*psm(uint16_t p){return p==1?&sdp_:p==0x11?&control_:p==0x13?&interrupt_:nullptr;}
  void config(Channel&c){Bytes cfg;le(cfg,c.remote);le(cfg,0);append(cfg,{1,2,0xa0,0x02});sig(4,nextId(),cfg);}
  void signals(const Bytes&p,uint32_t now){
    for(size_t off=0;off+4<=p.size();){
      const auto code=p[off],id=p[off+1];const auto n=le16(p.data()+off+2);off+=4;if(!id||off+n>p.size())return;
      const uint8_t*v=p.data()+off;off+=n;Bytes r;
      if(state_==State::Probe){
        probeSignal_=true;
        if(code==9&&id==echoId_){probeResult_="echo_reply";close(now,"Probe echo reply; console state unknown");return;}
        if(code==1&&id==echoId_){probeResult_="echo_rejected";close(now,"Probe echo rejected");return;}
        if(code==2&&n==4){le(r,0);le(r,le16(v+2));le(r,2);le(r,0);sig(3,id,r);}
        else if(code==8)sig(9,id,Bytes(v,v+n));
        continue;
      }
      if(code==2&&n==4){
        Channel*c=psm(le16(v));const auto remote=le16(v+2);const bool accept=c&&!c->remote&&remote>=0x40;
        le(r,accept?c->local:0);le(r,remote);le(r,accept?0:2);le(r,0);sig(3,id,r);
        if(accept){c->remote=remote;config(*c);}
      }else if(code==3&&n==8&&state_==State::HID){
        Channel*c=channel(le16(v+2));if(!c||c->remote)continue;
        if(le16(v+4)==1)continue;
        if(le16(v+4)||le16(v)<0x40){close(now,"HID channel rejected");return;}
        c->remote=le16(v);config(*c);if(c==&control_)openHid(interrupt_,0x13);
      }else if(code==4&&n>=4){
        Channel*c=channel(le16(v));if(!c||!c->remote)continue;
        le(r,c->remote);le(r,0);le(r,0);sig(5,id,r);c->peerConfigured=true;
      }else if(code==5&&n>=6){Channel*c=channel(le16(v));if(c&&le16(v+4)==0)c->configured=true;}
      else if(code==6&&n==4){Channel*c=channel(le16(v));if(c&&c->remote==le16(v+2)){sig(7,id,Bytes(v,v+n));c->remote=0;c->configured=c->peerConfigured=false;}}
      else if(code==8)sig(9,id,Bytes(v,v+n));
      else if(code==10&&n==2){le(r,le16(v));le(r,1);sig(11,id,r);}
      else if(code!=0&&code!=1&&code!=3&&code!=5&&code!=7&&code!=9&&code!=11){le(r,0);sig(1,id,r);}
    }
  }
  void receiveAcl(const uint8_t*p,size_t n,uint32_t now){
    if((state_!=State::PairLink&&state_!=State::HID&&state_!=State::Probe)||n<5||!connected()||le16(p+3)!=n-5)return;
    const auto flags=le16(p+1);if((flags&0xfff)!=handle_)return;
    if((flags&0x3000)!=0x1000){if(n<9)return;receiveExpected_=size_t(le16(p+5))+4;if(receiveExpected_>1024){receive_.clear();receiveExpected_=0;return;}receive_.assign(p+5,p+n);}
    else if(receiveExpected_)receive_.insert(receive_.end(),p+5,p+n);
    if(receive_.size()>receiveExpected_){receive_.clear();receiveExpected_=0;return;}
    if(!receiveExpected_||receive_.size()!=receiveExpected_)return;
    const uint16_t cid=le16(receive_.data()+2);Bytes data(receive_.begin()+4,receive_.end());receive_.clear();receiveExpected_=0;
    if(cid==1)signals(data,now);
    else if(state_!=State::Probe&&cid==sdp_.local&&sdp_.remote){const auto r=sdp(data);if(!r.empty())sendL2(sdp_.remote,r);}
    else if(state_!=State::Probe&&cid==control_.local&&control_.remote&&!data.empty()){
      if(data[0]==0x15){close(now,"Host requested virtual cable unplug");return;}
      if((data[0]&0xf0)==0x40){auto report=remoteReport(state_==State::HID&&step_==1?key_:Key::None);sendL2(control_.remote,report);}
      else if((data[0]&0xf0)==0x50||(data[0]&0xf0)==0x70||(data[0]&0xf0)==0x90)sendL2(control_.remote,{0x00});
      else if(data[0]==0x60)sendL2(control_.remote,{0xa0,1});
    }
  }
};
} // namespace ps3
