/* SPI1 and flash: MSB-first command, then separate receive phase.
   DR5 triggers loading the 160-bit TX FIFO; RX shifts into DR5. */
static int exchange(U a,U cmd,U bits,U *out){
 w(a)=0;w(a+4)=0;w(a+8)=0;
 w(a+12)=cmd<<24;w(a+16)=0;w(a+20)=0;w(a+24)=0;w(a+28)=0;
 fence();delay(5);
 w(a+4)=1u<<16;
 w(a)=(bits<<24)|(8u<<16)|0x7f;
 fence();
 int done=waitbit(a+8,1,1);
 *out=w(a+28);w(a+4)=0;w(a)=0;
 return done;
}
static int spi(void){
 /* MISO IO12 driven by GPIO7. No peripheral or shield attached. */
 U val=0;int ok=1;
 MUX=(MUX&~0x3fc000u)|0x154000u;fence();
 if((MUX&0x3fc000)!=0x154000)return 0;
 DATA=0;DIR=LED|128;
 for(U n=0;n<4;n++){
  DATA=(n&1)*128;fence();delay(10);
  if(!exchange(0x20100,(n&1)?0xff:0,8,&val) || (val&255)!=(n&1)*255 || ((DATA>>8)&1)!=(n&1)){ok=0;break;}
 }
 DIR=LED;DATA=0;MUX=0;
 msg("SPI1 RX/TX static ");hex(val);return ok;
}
static int flash(void){
 U x=0,y=0;
 int ok=exchange(0x20000,0x9f,24,&x)&&exchange(0x20000,0x9f,24,&y);
 msg("ID raw ");hex(x);hex(y);
 return ok && x==y && (x&0xffffff)!=0 && (x&0xffffff)!=0xffffff && (x>>16&255)!=0 && (x>>16&255)!=255;
}
#include "i2c_offsets.h"
#ifdef I_S0
/* Only with open-drain top-level fix, translated bus and Uno target. */
#define IC(off) w(0x41400+(off))
static int ready(void){
 L t=NOW;do{U s=IC(I_Status)&255;if(s&0x12)return 0;if(!(s&128))return !(s&8);}while(NOW-t<20000);
 return 0;
}
static int i2c(void){
 for(U k=0;k<4;k++){
  U v=0x11+0x39*k;
  IC(I_Control)=0x80;delay(50);IC(I_S2)=9;IC(I_SCL)=99;delay(100);
  IC(I_S0)=0x84;IC(I_Control)=0xc5;
  if(!ready())goto fail;
  IC(I_S0)=v;if(!ready())goto fail;
  IC(I_Control)=0xc3;delay(500);
  IC(I_S0)=0x85;IC(I_Control)=0xc5;
  if(!ready())goto fail;
  IC(I_Control)=0xc0;
  if(!ready())goto fail;
  IC(I_Control)=0xc2;
  U got=IC(I_S0)&255;delay(500);
  hex(got);if(got!=(v^255))goto fail;
 }
 IC(I_Control)=128;return 1;
fail:
 hex(IC(I_Status));IC(I_Control)=0xc3;delay(500);IC(I_Control)=128;return 0;
}
#else
static int i2c(void){msg("I2C locked ");return -1;}
#endif
