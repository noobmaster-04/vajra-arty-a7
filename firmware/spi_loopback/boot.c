/* H15 SPI1. Derived from H09. */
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
void _init(void){
 __asm__ volatile("csrci mstatus,8":::"memory");
 CSR(mie,0);CSR(mtvec,trap);
 DATA=0;DIR=LED;MUX=0x154000;fence();
 for(;;){
  msg("\r\nVAJRA H15 SPI1 | press R to run\r\n");
  while(1){while(!(b(0x1130c)&4)){} B key=w(0x11308);if(key=='R'||key=='r')break;}
  if((MUX&0x3fc000)!=0x154000){msg("FAIL MUX\r\n");continue;}
  U n;
  for(n=0;n<1256;n++){
   U v=n<256?n:((n*157+73)&255), out=0;
   int ok=exchange(0x20100,v,8,&out);
   if(!ok || (out&255)!=(v^255)){
    msg(ok?"FAIL DATA ":"FAIL TIMEOUT ");msg("index TX expected RX (hex) ");
    hex(n);hex(v);hex(v^255);hex(out);msg("\r\n");break;
   }
   if(n==0||n==0x55||n==0xaa||n==255){msg("TX RX ");hex(v);hex(out&255);msg("\r\n");}
   if(n==255)msg("PASS 256/256\r\n");
   delay(20);
  }
  if(n==1256)msg("PASS 1000/1000\r\nPASS H15 SPI1\r\n");
 }
}
