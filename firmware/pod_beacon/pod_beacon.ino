// Pod beacon: one LD2450 -> ESP-NOW -> viewer. Milestone: first wireless link.
#include <WiFi.h>
#include <esp_now.h>
#include "config_local.h"
#define LD_RX_PIN 18
#define LD_TX_PIN 17
#define LD_BAUD 256000
struct __attribute__((packed)) Target { int16_t x; int16_t y; int16_t speed; };
struct __attribute__((packed)) Packet { uint32_t seq; uint8_t count; Target t[3]; };
static int16_t decSM(uint16_t v){ int16_t mag=v&0x7FFF; return (v&0x8000)?mag:-mag; }
const int PIN_DATA=4, PIN_CLOCK=5, PIN_LATCH=6;
const uint8_t DIGITS[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
void showCount(int n){ if(n<0)n=0; if(n>9)n=9; digitalWrite(PIN_LATCH,LOW); shiftOut(PIN_DATA,PIN_CLOCK,MSBFIRST,DIGITS[n]); digitalWrite(PIN_LATCH,HIGH); }
void setup(){
  Serial.begin(115200); pinMode(PIN_DATA,OUTPUT); pinMode(PIN_CLOCK,OUTPUT); pinMode(PIN_LATCH,OUTPUT); showCount(0); delay(500);
  Serial1.begin(LD_BAUD,SERIAL_8N1,LD_RX_PIN,LD_TX_PIN);
  WiFi.mode(WIFI_STA); WiFi.disconnect();
  if(esp_now_init()!=ESP_OK){ Serial.println("ESP-NOW init FAILED"); }
  esp_now_peer_info_t peer={}; memcpy(peer.peer_addr,VIEWER_MAC,6); peer.channel=0; peer.encrypt=false;
  if(esp_now_add_peer(&peer)!=ESP_OK) Serial.println("add_peer FAILED");
  Serial.println("Pod beacon running: LD2450 -> ESP-NOW");
}
struct Track{int16_t ax,ay; uint32_t since; bool used;}; Track tracks[3]={};
bool isStaticGhost(int16_t x,int16_t y){
  uint32_t now=millis();
  for(int i=0;i<3;i++){ if(!tracks[i].used) continue;
    int dx=x-tracks[i].ax, dy=y-tracks[i].ay;
    if(dx*dx+dy*dy<150*150){ return (now-tracks[i].since>15000); } }
  for(int i=0;i<3;i++) if(!tracks[i].used){tracks[i]={x,y,now,true}; return false;}
  tracks[0]={x,y,now,true}; return false;
}
uint8_t buf[30]; int idx=0; uint32_t seq=0,lastFrame=0,lastSend=0;
void loop(){
  while(Serial1.available()){
    uint8_t b=Serial1.read();
    if(idx==0&&b!=0xAA) continue;
    if(idx==1&&b!=0xFF){idx=0;continue;}
    if(idx==2&&b!=0x03){idx=0;continue;}
    if(idx==3&&b!=0x00){idx=0;continue;}
    buf[idx++]=b;
    if(idx==30){
      idx=0;
      if(buf[28]!=0x55||buf[29]!=0xCC) continue;
      lastFrame=millis();
      Packet p; p.seq=++seq; p.count=0;
      for(int i=0;i<3;i++){
        uint8_t*o=&buf[4+i*8];
        int16_t x=decSM(o[0]|(o[1]<<8)), y=decSM(o[2]|(o[3]<<8)), s=decSM(o[4]|(o[5]<<8));
        if(x==0&&y==0) continue;
        if(isStaticGhost(x,y)) continue;
        p.t[p.count++]={x,y,s};
      }
      esp_now_send(VIEWER_MAC,(uint8_t*)&p,sizeof(p)); showCount(p.count);
      lastSend=millis();
      Serial.printf("sent seq=%lu targets=%d",(unsigned long)seq,p.count); for(int i=0;i<p.count;i++) Serial.printf("  [%d x=%d y=%d]",i,p.t[i].x,p.t[i].y); Serial.println();
    }
  }
  if(millis()-lastSend>500){ // heartbeat so viewer knows link is alive even with no frames
    Packet p; p.seq=++seq; p.count=0;
    esp_now_send(VIEWER_MAC,(uint8_t*)&p,sizeof(p)); showCount(p.count);
    lastSend=millis();
    Serial.println("heartbeat (no sensor frame)");
  }
}
