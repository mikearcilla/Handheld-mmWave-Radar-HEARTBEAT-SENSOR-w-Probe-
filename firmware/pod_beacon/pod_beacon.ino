// Pod beacon v9: three LD2450 (1 direct 256000, 2+3 via SC16IS752 SPI expander 115200) -> ESP-NOW 9 targets
#include <WiFi.h>
#include <esp_now.h>
#include <SPI.h>
#include <math.h>
#include "config_local.h"
struct __attribute__((packed)) Target { int16_t x; int16_t y; int16_t speed; };
struct __attribute__((packed)) Packet { uint32_t seq; uint8_t count; Target t[9]; };
static int16_t decSM(uint16_t v){ int16_t mag=v&0x7FFF; return (v&0x8000)?mag:-mag; }
const int PIN_DATA=4, PIN_CLOCK=5, PIN_LATCH=6;
const uint8_t DIGITS[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
void showCount(int n){ if(n<0)n=0; if(n>9)n=9; digitalWrite(PIN_LATCH,LOW); shiftOut(PIN_DATA,PIN_CLOCK,MSBFIRST,DIGITS[n]); digitalWrite(PIN_LATCH,HIGH); }
// SC16IS752 over SPI: CS10 MOSI11 SCLK12 MISO13
const int PIN_CS=10;
uint8_t scRead(int ch,int reg){ SPI.beginTransaction(SPISettings(2000000,MSBFIRST,SPI_MODE0)); digitalWrite(PIN_CS,LOW);
  SPI.transfer(0x80|(reg<<3)|(ch<<1)); uint8_t v=SPI.transfer(0); digitalWrite(PIN_CS,HIGH); SPI.endTransaction(); return v; }
void scWrite(int ch,int reg,uint8_t v){ SPI.beginTransaction(SPISettings(2000000,MSBFIRST,SPI_MODE0)); digitalWrite(PIN_CS,LOW);
  SPI.transfer((reg<<3)|(ch<<1)); SPI.transfer(v); digitalWrite(PIN_CS,HIGH); SPI.endTransaction(); }
void scInit(int ch){ // 115200 from 1.8432MHz crystal: divisor 1
  scWrite(ch,3,0x80); scWrite(ch,0,1); scWrite(ch,1,0); scWrite(ch,3,0x03); // LCR DLAB, DLL=1,DLM=0, 8N1
  scWrite(ch,2,0x07); // FCR enable+reset FIFOs
  scWrite(ch,4,0x00); // MCR
}
struct Sensor{ uint8_t buf[30]; int idx; Target t[3]; int n; uint32_t lastFrame; float rotDeg; };
Sensor sensors[3]={};
struct Track{int16_t ax,ay; uint32_t since; bool used;}; Track tracks[9]={};
bool isStaticGhost(int16_t x,int16_t y){
  uint32_t now=millis();
  for(int i=0;i<9;i++){ if(!tracks[i].used) continue;
    int dx=x-tracks[i].ax, dy=y-tracks[i].ay;
    if(dx*dx+dy*dy<150*150){ return (now-tracks[i].since>15000); } }
  for(int i=0;i<9;i++) if(!tracks[i].used){tracks[i]={x,y,now,true}; return false;}
  tracks[0]={x,y,now,true}; return false;
}
void feedByte(int s,uint8_t b){
  Sensor&S=sensors[s];
  if(S.idx==0&&b!=0xAA) return;
  if(S.idx==1&&b!=0xFF){S.idx=0;return;}
  if(S.idx==2&&b!=0x03){S.idx=0;return;}
  if(S.idx==3&&b!=0x00){S.idx=0;return;}
  S.buf[S.idx++]=b;
  if(S.idx==30){ S.idx=0; if(S.buf[28]!=0x55||S.buf[29]!=0xCC) return;
    S.lastFrame=millis(); S.n=0;
    float a=S.rotDeg*DEG_TO_RAD, ca=cosf(a), sa=sinf(a);
    for(int i=0;i<3;i++){ uint8_t*o=&S.buf[4+i*8];
      int16_t x=decSM(o[0]|(o[1]<<8)), y=decSM(o[2]|(o[3]<<8)), sp=decSM(o[4]|(o[5]<<8));
      if(x==0&&y==0) continue;
      // sector gate: each sensor owns +-60deg local (120deg sector, tiles 360)
      float localAng=atan2f((float)x,(float)y)*RAD_TO_DEG;
      if(localAng>60||localAng<-60) continue;
      // origin offset: sensor sits ~40mm from cup centre along its normal
      float lx=-x, ly=y+40; // LD2450 x mirrored vs viewer convention
      int16_t rx=(int16_t)(lx*ca+ly*sa), ry=(int16_t)(ly*ca-lx*sa);
      S.t[S.n++]={rx,ry,sp};
    }
  }
}
uint32_t seq=0,lastSend=0;
void setup(){
  Serial.begin(115200); pinMode(PIN_DATA,OUTPUT); pinMode(PIN_CLOCK,OUTPUT); pinMode(PIN_LATCH,OUTPUT); showCount(0);
  pinMode(PIN_CS,OUTPUT); digitalWrite(PIN_CS,HIGH);
  SPI.begin(12,13,11,PIN_CS); delay(100);
  scWrite(0,7,0x5A); uint8_t spr=scRead(0,7);
  Serial.printf("expander scratchpad test: wrote 5A read %02X %s\n",spr,spr==0x5A?"OK":"FAIL - check SPI wiring/mode pin");
  scInit(0); scInit(1);
  sensors[0].rotDeg=0; sensors[1].rotDeg=-120; sensors[2].rotDeg=120; // S2 counterclockwise from S1 (cup layout)
  Serial1.begin(115200,SERIAL_8N1,18,17);
  WiFi.mode(WIFI_STA); WiFi.disconnect();
  if(esp_now_init()!=ESP_OK) Serial.println("ESP-NOW init FAILED");
  esp_now_peer_info_t peer={}; memcpy(peer.peer_addr,VIEWER_MAC,6); peer.channel=0; peer.encrypt=false;
  if(esp_now_add_peer(&peer)!=ESP_OK) Serial.println("add_peer FAILED");
  Serial.println("Pod v9: 3 sensors -> ESP-NOW (9 targets)");
}
void loop(){
  while(Serial1.available()) feedByte(0,Serial1.read());
  for(int ch=0;ch<2;ch++){ int avail=scRead(ch,9); // RXLVL
    for(int i=0;i<avail;i++) feedByte(ch+1,scRead(ch,0)); }
  if(millis()-lastSend>=100){
    lastSend=millis(); Packet p; p.seq=++seq; p.count=0;
    for(int s=0;s<3;s++){ if(millis()-sensors[s].lastFrame>1000) continue;
      for(int i=0;i<sensors[s].n && p.count<9;i++){
        Target t=sensors[s].t[i];
        bool dup=false; for(int j=0;j<p.count;j++){int dx=t.x-p.t[j].x,dy=t.y-p.t[j].y; if(dx*dx+dy*dy<700*700)dup=true;}
        if(dup) continue;
        if(isStaticGhost(t.x,t.y)) continue;
        p.t[p.count++]=t;
      } }
    esp_now_send(VIEWER_MAC,(uint8_t*)&p,sizeof(p)); showCount(p.count);
    Serial.printf("seq=%lu targets=%d age=%lu/%lu/%lu",(unsigned long)seq,p.count,
      (unsigned long)(millis()-sensors[0].lastFrame),(unsigned long)(millis()-sensors[1].lastFrame),(unsigned long)(millis()-sensors[2].lastFrame));
    for(int s2=0;s2<3;s2++) for(int i=0;i<sensors[s2].n;i++) Serial.printf(" S%d[%d,%d]",s2+1,sensors[s2].t[i].x,sensors[s2].t[i].y);
    Serial.println();
  }
}
