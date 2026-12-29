
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <math.h>
#include "Arduino_GFX_Library.h"
#include "pin_config.h"
Arduino_DataBus *bus=new Arduino_ESP32QSPI(LCD_CS,LCD_SCLK,LCD_SDIO0,LCD_SDIO1,LCD_SDIO2,LCD_SDIO3);

Arduino_CO5300 *gfx=new Arduino_CO5300(bus,LCD_RESET,0,LCD_WIDTH,LCD_HEIGHT,6,0,0,0);

const int W=466,H=466,CX=233,CY=233,RADAR_R=203,RING_R=224;

uint16_t *fb=nullptr;

uint16_t C565(int r,int g,int b){return ((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3);
}
void px(int x,int y,uint16_t c){if(x>=0&&x<W&&y>=0&&y<H)fb[y*W+x]=c;
}
void line(int x0,int y0,int x1,int y1,uint16_t c){int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,e=dx+dy;
while(1){px(x0,y0,c);
if(x0==x1&&y0==y1)break;
int e2=2*e;
if(e2>=dy){e+=dy;
x0+=sx;
}if(e2<=dx){e+=dx;
y0+=sy;
}}}
void circle(int cx,int cy,int r,uint16_t c){for(int a=0;
a<720;
a++){float t=a*PI/360.0f;
px(cx+(int)(cosf(t)*r),cy+(int)(sinf(t)*r),c);
}}
void fillCircle(int cx,int cy,int r,uint16_t c){for(int y=-r;
y<=r;
y++)for(int x=-r;
x<=r;
x++)if(x*x+y*y<=r*r)px(cx+x,cy+y,c);
}
void glow(int cx,int cy,int r,uint16_t c,float strength){int cr=(c>>11)&31,cg=(c>>5)&63,cb=c&31;for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){float d=sqrtf(x*x+y*y)/r;if(d>1)continue;float a=strength*(1-d)*(1-d);int X=cx+x,Y=cy+y;if(X<0||X>=W||Y<0||Y>=H)continue;uint16_t o=fb[Y*W+X];int orr=(o>>11)&31,og=(o>>5)&63,ob=o&31;fb[Y*W+X]=((int)(orr+(cr-orr)*a)<<11)|((int)(og+(cg-og)*a)<<5)|(int)(ob+(cb-ob)*a);}}
uint16_t thermal(float t){const uint8_t s[][3]={{255,255,255},{255,230,0},{255,140,0},{255,40,0},{120,0,0},{0,0,0}};
if(t<0)t=0;
if(t>1)t=1;
float x=t*5;
int i=(int)x;
if(i>4)i=4;
float f=x-i;
return C565(s[i][0]+(s[i+1][0]-s[i][0])*f,s[i][1]+(s[i+1][1]-s[i][1])*f,s[i][2]+(s[i+1][2]-s[i][2])*f);
}
struct __attribute__((packed)) Target { int16_t x; int16_t y; int16_t speed; };
struct __attribute__((packed)) Packet { uint32_t seq; uint8_t count; Target t[9]; };
Packet rxPkt; volatile bool rxNew=false; volatile uint32_t rxAt=0; portMUX_TYPE rxMux=portMUX_INITIALIZER_UNLOCKED;
void onRecv(const esp_now_recv_info_t* info,const uint8_t* data,int len){
  if(len==(int)sizeof(Packet)){ portENTER_CRITICAL(&rxMux); memcpy(&rxPkt,data,len); rxNew=true; rxAt=millis(); portEXIT_CRITICAL(&rxMux); }
}
const int N=9,TL=18;
int16_t tx[N][TL],ty[N][TL];
int head=0;
Packet cur; bool havePkt=false;
void setup(){Serial.begin(115200);
delay(500);
Serial.println("STEP 1: setup started");
Wire.begin(IIC_SDA,IIC_SCL);
Serial.println("STEP 2: I2C started");
gfx->begin();
Serial.println("STEP 3: display init done");
gfx->fillScreen(0);
gfx->setBrightness(200);
fb=(uint16_t*)ps_malloc(W*H*2);
Serial.printf("framebuffer: %s\n",fb?"OK":"FAILED");
for(int i=0;
i<N;
i++)for(int j=0;
j<TL;
j++){tx[i][j]=-100;
ty[i][j]=-100;
}WiFi.mode(WIFI_STA); WiFi.disconnect();
if(esp_now_init()!=ESP_OK) Serial.println("ESP-NOW init FAILED");
esp_now_register_recv_cb(onRecv);
Serial.println("STEP 5: Radar LIVE running (v26 all-target debug)");
}
void loop(){uint32_t last=0;
uint32_t now=millis();
if(now-last<16){delay(1);
return;
}last=now;
if(!fb)return;
memset(fb,0,W*H*2);
uint16_t green=C565(0,200,70),dim=C565(0,110,40);

circle(CX,CY,RING_R,green);
circle(CX,CY,RADAR_R+4,green);
for(int m=2;
m<=8;
m+=2)circle(CX,CY,RADAR_R*m/8,dim);

line(CX-RADAR_R,CY,CX+RADAR_R,CY,dim);
line(CX,CY-RADAR_R,CX,CY+RADAR_R,dim);
int d=RADAR_R*0.7071f;
line(CX-d,CY-d,CX+d,CY+d,C565(0,70,25));
line(CX-d,CY+d,CX+d,CY-d,C565(0,70,25));

for(int deg=0;
deg<360;
deg+=15){float a=deg*DEG_TO_RAD;
int inner=deg%90==0?RING_R-12:RING_R-7;
line(CX+sinf(a)*inner,CY-cosf(a)*inner,CX+sinf(a)*RING_R,CY-cosf(a)*RING_R,green);
}
float pp=(now%5000)/5000.0f; // 70% slower sweep: 1.5s -> 5.0s
for(int k=-4;k<=4;k++){float rr=pp*RADAR_R+k;if(rr<1)continue;float a=1.0f-abs(k)/5.0f;circle(CX,CY,(int)rr,C565(60*a,255*a,120*a));}

bool fresh=false;
if(rxNew){ portENTER_CRITICAL(&rxMux); memcpy(&cur,&rxPkt,sizeof(Packet)); rxNew=false; portEXIT_CRITICAL(&rxMux); havePkt=true; fresh=true; }
bool linkAlive = havePkt && ((int32_t)(now-rxAt)<2000);
static uint32_t dbg=0; if(now-dbg>1000){dbg=now; Serial.printf("rx seq=%lu count=%d",(unsigned long)cur.seq,cur.count); for(int i=0;i<cur.count;i++)Serial.printf(" [%d,%d]",cur.t[i].x,cur.t[i].y); Serial.println();}
if(!linkAlive){ circle(CX,CY,RING_R-4,C565(255,60,60)); }
if(fresh){
  head=(head+1)%TL;
  for(int i=0;i<N;i++){
    if(i<cur.count){ tx[i][head]=CX+cur.t[i].x*RADAR_R/8000; ty[i][head]=CY-cur.t[i].y*RADAR_R/8000; }
    else { tx[i][head]=-100; ty[i][head]=-100; }
  }
}
if(linkAlive) for(int i=0;i<cur.count && i<N;i++){
  int x=CX+cur.t[i].x*RADAR_R/8000;
  int y=CY-cur.t[i].y*RADAR_R/8000;
  float rad=sqrtf((float)cur.t[i].x*cur.t[i].x+(float)cur.t[i].y*cur.t[i].y)/1000.0f;
  float sinceHit=pp-rad/8.0f; if(sinceHit<0)sinceHit+=1.0f;
  float heat=sinceHit*5000.0f/4200.0f; if(heat>1.0f)heat=1.0f;
  int qx=x,qy=y;
  for(int j=1;j<TL;j++){int idx=(head-j+TL)%TL;
    if(tx[i][idx]<-50){qx=-100;continue;}
    float th=heat+0.2f+j/(float)TL*0.6f; if(th>=1.0f)break;
    uint16_t c=thermal(th);
    if(qx>-50) line(qx,qy,tx[i][idx],ty[i][idx],c);
    fillCircle(tx[i][idx],ty[i][idx],4,c);
    qx=tx[i][idx]; qy=ty[i][idx];
  }
  { float dh=heat>0.85f?0.85f:heat; glow(x,y,20,thermal(dh+0.15f),0.65f*(1.0f-dh*0.7f));fillCircle(x,y,8,thermal(dh+0.1f));fillCircle(x,y,5,thermal(dh));}
}
fillCircle(CX,CY,3,green);
// forward marker: sensor 1 / arrow direction = top of display
for(int i=0;i<14;i++) line(CX-i,CY-RING_R+14,CX+i,CY-RING_R+14,C565(255,255,255));
line(CX,CY-RING_R+2,CX,CY-RING_R+16,C565(255,255,255));

gfx->draw16bitRGBBitmap(0,0,fb,W,H);

static int frames=0; static uint32_t win=0; frames++; if(now-win>2000){Serial.printf("fps: %.1f",frames*1000.0f/(now-win)); frames=0; win=now; Serial.println();}
}
