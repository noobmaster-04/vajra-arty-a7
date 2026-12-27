/* VAJRA Arty A7 V2. Standalone M-mode, console UART0. */
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned int U;
typedef unsigned long L;
#define REG(T,a) (*(volatile T *)(L)(a))
#define b(a) REG(B,a)
#define h(a) REG(H,a)
#define w(a) REG(U,a)
#define NOW REG(L,0x200bff8)
#define CMP REG(L,0x2004000)
#define DIR w(0x40100)
#define DATA w(0x40108)
#define MUX w(0x41510)
#define LED (3u<<16)
#define CLAIM w(0xc010010)
#define IE h(0xc002000)
#define PWM(n) (0x30000+256u*(n))
#define CT(n) b(PWM(n)+8)
#define CSR(c,v) __asm__ volatile("csrw " #c ",%0"::"r"((L)(v)):"memory")
#define READ(c) ({L x_; __asm__ volatile("csrr %0," #c:"=r"(x_)); x_;})
static void fence(void){__asm__ volatile("fence iorw,iorw":::"memory");}
static void tx(B c){while(b(0x1130c)&2){} b(0x11304)=c;}
static void msg(const char *s){while(*s)tx(*s++);}
static void hex(U x){
 for(int i=28;i>=0;i-=4){U d=(x>>i)&15;tx(d<10?'0'+d:'A'+d-10);}
 tx(' ');
}
static void delay(U ticks){L t=NOW;while(NOW-t<ticks){}}
static int waitbit(L a,U mask,U value){
 L t=NOW;do{if((w(a)&mask)==value)return 1;}while(NOW-t<30000);return 0;
}
static volatile L cause,stamp;
static volatile U id;
static void __attribute__((interrupt("machine"),aligned(4))) trap(void){
 L c=READ(mcause);
 CSR(mie,0);
 if(!(c>>63)){
  msg("\r\nTRAP cause pc addr ");hex(c);hex(READ(mepc));hex(READ(mtval));
  msg("RESET\r\n");for(;;){}
 }
 stamp=NOW; if((B)c==7)CMP=~0UL;
 if((B)c==11)id=CLAIM;
 cause=c;
}
static void runirq(U irq){
 cause=0;id=0;stamp=0;
 CSR(mie,1UL<<irq);
 __asm__ volatile("csrsi mstatus,8":::"memory");
 L start=NOW;while(!cause && NOW-start<40000){}
 __asm__ volatile("csrci mstatus,8":::"memory");
 CSR(mie,0);
 msg("cause/id ");hex(cause);hex(id);
}
static int timer(void){
 CMP=~0UL;delay(10);
 if(READ(mip)&128)return 0;
 L start=NOW;CMP=start+2000;fence();runirq(7);
 L end=stamp;CMP=~0UL;
 return cause==((1UL<<63)|7) && end-start>=2000 && end-start<40000;
}
static void route(U shift,U sel){MUX=(MUX&~(3u<<shift))|(sel<<shift);fence();}
static void startp(U n){
 CT(n)=128;h(PWM(n))=50000;h(PWM(n)+4)=25000;h(PWM(n)+12)=5;
 route(6+2*n,2);CT(n)=0x16;fence();
}
static void stop(U n){CT(n)=128;fence();CT(n)=0;route(6+2*n,0);}
static int edge(U bit){return waitbit(0x40108,16,bit*16);}
static int pwm(U n){
 startp(n);
 int ok=edge(0)&&edge(1);L a=NOW;
 ok=ok&&edge(0);L mid=NOW;
 ok=ok&&edge(1);L last=NOW;
 stop(n);hex(last-a);hex(mid-a);
 return ok && last-a>=1855 && last-a<=2051 && mid-a>=879 && mid-a<=1074;
}
static int plic(void){
 /* GPIO4 -> 1 + 6 + 4 = source 11. 31 sources, use halfword IE. */
 stop(0);IE=0;w(0xc00002c)=2;w(0xc010000)=1;IE=1u<<11;fence();
 if(IE!=(1u<<11)){IE=0;return 0;}
 /* Drain stale level requests from earlier PWM tests. */
 delay(20);
 if(READ(mip)&(1UL<<11)){U old=CLAIM;if(old)CLAIM=old;delay(20);}
 int low=!(DATA&16)&&!(READ(mip)&(1UL<<11));
 startp(0);runirq(11);stop(0);delay(10);
 if(id)CLAIM=id;
 IE=0;w(0xc00002c)=0;w(0xc010000)=0;
 return low && cause==((1UL<<63)|11) && id==11;
}
static int uart(U n){
 U a=0x11300+256*n,shift=4*(n-1);
 MUX=(MUX&~(15u<<shift))|(5u<<shift);fence();delay(400);
 for(U k=0;k<32 && (b(a+12)&4);k++)(void)w(a+8);
 int ok=1;
 for(U k=0;k<16;k++){
  B v=k*17;
  L t=NOW;while((b(a+12)&2)&&NOW-t<20000){}
  if(b(a+12)&2){ok=0;break;}
  b(a+4)=v;t=NOW;while(!(b(a+12)&4)&&NOW-t<20000){}
  if(!(b(a+12)&4)||(B)w(a+8)!=v){ok=0;break;}
 }
 MUX&=~(15u<<shift);return ok;
}
static int xadc(void){
 U x=w(0x41200)&65535;delay(2000);U y=w(0x41200)&65535;
 msg("TEMP raw ");hex(x);hex(y);
 return x>0x7000 && x<0xd000 && y>0x7000 && y<0xd000;
}
static int ddr(void){
 /* Only when explicitly selected. Exclusive 16 KiB scratch, 4 KiB D-cache. */
 volatile U *p=(volatile U *)0x8fff0000UL;
 for(U j=0;j<2;j++){
  U mask=j?0xaaaaaaaa:0x55555555;
  for(U i=0;i<4096;i++)p[i]=mask^i;
  fence();
  for(U i=0;i<4096;i++)if(p[i]!=(mask^i)){hex(i);return 0;}
 }
 return 1;
}
#include "bus.h"
static int gpio(void){
 msg("Press and release BTN0 ");
 for(int i=0;i<2;i++){
  L start=NOW;
  while(((DATA>>20)&1)!=(U)(1-i))if(NOW-start>1953125)return 0;
  delay(4000);
  if(((DATA>>20)&1)!=(U)(1-i))return 0;
 }
 return 1;
}
static int test(B k){
 if(k>='0'&&k<='5')return pwm(k-'0');
 switch(k){
 case 'T':return timer();
 case 'P':return plic();
 case 'U':return uart(1);
 case 'V':return uart(2);
 case 'X':return xadc();
 case 'G':return gpio();
 case 'D':
  msg("Overwrite 8FFF0000..8FFF3FFF? Y ");
  while(!(b(0x1130c)&4)){}
  if((B)w(0x11308)!='Y')return -1;
  return ddr();
 case 'S':return spi();
 case 'I':return i2c();
 case 'F':return flash();
 }
 return -1;
}
void __attribute__((aligned(4))) _init(void){
 __asm__ volatile("csrci mstatus,8":::"memory");
 CSR(mie,0);CSR(mtvec,trap);
 DATA=0;DIR=LED;MUX=0;CMP=~0UL;
 msg("\r\nVAJRA H09 v1 | UART0\r\n");
 U pass=0,fail=0;
 const char *names="TXP012345UVDSIFG";
 for(;;){
  msg("A=TXP0US T=MTIP X=temp P=PLIC 0-5=PWM U/V=UART1/2 D=DDR! S=SPI1 I=I2C1 G=BTN0 F=ID ?=summary\r\n> ");
  while(!(b(0x1130c)&4)){}
  B k=w(0x11308);if(k>='a'&&k<='z')k-=32;
  if(k=='?'){
   for(U i=0;names[i];i++){tx(names[i]);tx(':');tx((fail>>i)&1?'F':(pass>>i)&1?'P':'-');tx(' ');}
   msg("\r\n");continue;
  }
  char single[2]={k,0};const char *seq=k=='A'?"TXP0US":single;
  U bad=0;
  while(*seq){
   B key=*seq++;tx(key);tx(' ');int ok=test(key);
   if(ok<0){msg("SKIP\r\n");continue;}
   U i=0;while(names[i]&&names[i]!=key)i++;
   pass&=~(1u<<i);fail&=~(1u<<i);
   if(ok){pass|=1u<<i;msg("PASS\r\n");}
   else{fail|=1u<<i;bad=1;msg("FAIL\r\n");}
   DATA=bad?2u<<16:1u<<16;
  }
 }
}
