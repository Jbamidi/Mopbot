#include "app.h"
static char out[1400];
static unsigned used;
static uint16_t crc16(const char *p,unsigned n) {
 uint16_t c=0xFFFF;
 while(n--) { c^=(uint16_t)(uint8_t)*p++<<8; for(unsigned i=0;i<8;++i) c=(c&0x8000)?(uint16_t)((c<<1)^0x1021):(uint16_t)(c<<1); }
 return c;
}
static void ch(char c) { if(used<sizeof(out)-8) out[used++]=c; }
static void text(const char *s) { while(*s) ch(*s++); }
static void number(int32_t v) {
 char d[12]; unsigned n=0; uint32_t u=(uint32_t)v;
 if(v<0) { ch('-'); u=0u-u; }
 do { d[n++]=(char)('0'+u%10); u/=10; } while(u);
 while(n) ch(d[--n]);
}
static void unsigned_number(uint32_t v) {
 char d[11]; unsigned n=0;
 do { d[n++]=(char)('0'+v%10); v/=10; } while(v);
 while(n) ch(d[--n]);
}
static void key(const char *s) { ch(','); ch('"'); text(s); text("\":"); }
static void field(const char *k,int32_t v) { key(k); number(v); }
static void ufield(const char *k,uint32_t v) { key(k); unsigned_number(v); }
static void arr(const char *k,const int32_t *p,unsigned n) {
 key(k); ch('['); for(unsigned i=0;i<n;++i) { if(i) ch(','); number(p[i]); } ch(']');
}
static void uarr(const char *k,const uint32_t *p,unsigned n) {
 key(k); ch('['); for(unsigned i=0;i<n;++i) { if(i) ch(','); unsigned_number(p[i]); } ch(']');
}
static void begin(const char *type) { used=0; text("{\"board\":\"MOPBOT\",\"v\":1,\"type\":\""); text(type); ch('"'); }
static void send(void) {
 ch('}');
 uint16_t c=crc16(out,used); const char hex[]="0123456789ABCDEF";
 char frame[1420]; frame[0]='@';
 for(unsigned i=0;i<used;++i) frame[i+1]=out[i];
 unsigned n=used+1; frame[n++]='*';
 frame[n++]=hex[(c>>12)&15]; frame[n++]=hex[(c>>8)&15]; frame[n++]=hex[(c>>4)&15]; frame[n++]=hex[c&15]; frame[n++]='\n';
 uart_send(frame,n);
}
void protocol_config(void) {
 begin("cfg"); key("values"); ch('[');
 for(unsigned i=0;i<config_count;++i) { if(i) ch(','); number(config_get(i)); }
 ch(']'); send();
}
void protocol_telemetry(void) {
 uint32_t now=platform_now();
 begin("t"); ufield("ms",now); ufield("state",app.state); ufield("fault",app.fault);
 ufield("ready",app.ready); ufield("stage",app.init_stage); ufield("rx_seq",app.last_seq);
 ufield("can_start",control_can_start(now)); ufield("blocked",control_blockers(now));
 ufield("link_age",app.heartbeat_seen?now-app.heartbeat_tick:999999);
 field("battery_mv",sensors.battery_mv); arr("current_ma",sensors.current_ma,3);
 arr("adc",sensors.adc,6); arr("tof",sensors.tof_mm,3); uarr("tof_status",sensors.tof_status,3);
 uarr("tof_valid",sensors.tof_valid,3);
 uint32_t ages[3]; for(unsigned i=0;i<3;++i) ages[i]=now-sensors.tof_tick[i]; uarr("tof_age",ages,3);
 arr("cliff_off",sensors.cliff_off,2); arr("cliff_on",sensors.cliff_on,2); arr("cliff_delta",sensors.cliff_delta,2);
 int32_t floor[2]={cfg.floor_left,cfg.floor_right}; arr("floor",floor,2);
 arr("accel",sensors.accel,3); arr("gyro",sensors.gyro,3); arr("mag",sensors.mag,3);
 arr("encoder",sensors.encoder,2); arr("speed",sensors.speed,2); arr("target",app.targets,2); arr("duty",app.duties,3);
 ufield("bumpers",sensors.bumper); ufield("start",sensors.start); ufield("drivers",sensors.fault_pins);
 ufield("imu_age",now-sensors.imu_tick); ufield("mag_age",now-sensors.mag_tick);
 ufield("cliff_age",now-sensors.cliff_tick); ufield("adc_age",now-sensors.adc_tick);
 ufield("rx_errors",app.rx_errors); ufield("tx_drops",app.tx_drops);
 send();
}
static int hex(char c) {
 if(c>='0' && c<='9') return c-'0';
 if(c>='A' && c<='F') return c-'A'+10;
 if(c>='a' && c<='f') return c-'a'+10;
 return -1;
}
static unsigned parse(const char *s,unsigned n,uint32_t *seq,unsigned *op,int32_t *a,int32_t *b,int32_t *c) {
 int64_t values[5]; unsigned p=0;
 for(unsigned i=0;i<5;++i) {
  int negative=0; int64_t value=0; unsigned digits=0;
  if(p<n && s[p]=='-') { negative=1; ++p; }
  while(p<n && s[p]>='0' && s[p]<='9') {
   value=value*10+(s[p++]-'0'); if(++digits>10 || value>4294967295LL) return 0;
  }
  if(!digits) return 0;
  values[i]=negative?-value:value;
  if(i<4) { if(p>=n || s[p++]!=',') return 0; }
 }
 if(p!=n || values[0]<0 || values[0]>4294967295LL || values[1]<0 || values[1]>8) return 0;
 for(unsigned i=2;i<5;++i) if(values[i]<(-2147483647LL-1) || values[i]>2147483647LL) return 0;
 *seq=(uint32_t)values[0]; *op=(unsigned)values[1]; *a=(int32_t)values[2]; *b=(int32_t)values[3]; *c=(int32_t)values[4]; return 1;
}
void protocol_byte(uint8_t value) {
 static char line[128]; static unsigned n,collecting;
 if(value==0x18) { n=collecting=0; app.stop_request=1; platform_stop(); return; }
 if(value=='@') { n=0; collecting=1; return; }
 if(!collecting) return;
 if(value=='\r') return;
 if(value!='\n') {
  if(n>=sizeof(line)) { collecting=0; ++app.rx_errors; }
  else line[n++]=(char)value;
  return;
 }
 collecting=0;
 if(n<6 || line[n-5]!='*') { ++app.rx_errors; return; }
 unsigned expected=0;
 for(unsigned i=n-4;i<n;++i) { int h=hex(line[i]); if(h<0) { ++app.rx_errors; return; } expected=(expected<<4)|(unsigned)h; }
 if(crc16(line,n-5)!=expected) { ++app.rx_errors; return; }
 uint32_t seq; unsigned op; int32_t a,b,c;
 if(!parse(line,n-5,&seq,&op,&a,&b,&c)) { ++app.rx_errors; return; }
 unsigned error=control_command(seq,op,a,b,c);
 app.ack_seq=seq; app.ack_ok=!error; app.ack_error=error;
 begin("ack"); ufield("seq",seq); ufield("ok",!error); ufield("error",error); send();
}
void protocol_poll(void) { for(unsigned i=0;i<128;++i) { int c=uart_read(); if(c<0) break; protocol_byte((uint8_t)c); } }
