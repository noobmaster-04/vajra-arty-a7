/* H14 I2C1 loopback. Derived from H09. */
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
#define C w(0x41408)
#define D w(0x41410)
#define STATUS w(0x41418)
#define VECTOR w(0x41428)
#define BOTH 3u
// bit 0 SDA release, bit 1 SCL release, GPIO18 selects software drive
static volatile U sample;
static inline U rd(L a){L r;__asm__ volatile("lw %0,0(%1)":"=r"(r):"r"(a):"memory");return (U)r;}
static inline U rdu(L a){L r;__asm__ volatile("lwu %0,0(%1)":"=r"(r):"r"(a):"memory");return (U)r;}
static __attribute__((noinline)) U pins(void){
 U v=rd(0x40188);sample=v;return (v>>7)&3u;
}
static void line(U x){DATA=(4u|x)<<16;fence();delay(8);}
static void begin(void){line(1);line(3);line(2);line(0);}
static void end(void){line(0);line(2);line(3);}
static U pulse(U x){line(x);line(x|2);U v=pins()&1;line(x);return v;}
static U send(U x){for(int j=7;j>=0;j--)pulse((x>>j)&1);return pulse(1);}
// Compare both read addresses before and after a store to another register.
// The same GPIO direction mask is reasserted, not changed.
static void diagnostic(void){
 const B seq[]={3,2,0,1,3};
 U faults=0;
 msg("want  direct  alias  directAfterDIR  aliasAfterDIR (hex)\r\n");
 for(U j=0;j<5;j++){
  U x=seq[j];line(x);delay(200);
  U a=rd(0x40108);
  U bval=rd(0x40188);
  DIR=7u<<16;fence();delay(200);
  U c=rd(0x40108);
  U d=rd(0x40188);
  if(((bval>>7)&3)!=x||((d>>7)&3)!=x) faults++;
  hex(x);hex(a);hex(bval);hex(c);hex(d);msg("\r\n");
 }
 end();
 msg(faults?"CHECK alias levels\r\n":"PASS alias levels\r\n");
}
static int soft(void){
 line(3);if(pins()!=3)return 1;
 line(2);if(pins()!=2)return 2;
 line(0);if(pins()!=0)return 3;
 line(1);if(pins()!=1)return 4;
 end();if(pins()!=3)return 5;
 msg("PASS jumper levels\r\n");
 begin();if(!send(0x86))return 6;end();
 msg("PASS GPIO NACK 43\r\n");
 for(U i=0;i<256;i++){
  begin();if(send(0x84))return 7;if(send(i))return 8;
  begin();if(send(0x85))return 9;
  U r=0;for(int j=0;j<8;j++)r=(r<<1)|pulse(1);
  pulse(1);end();if(r!=(i^255)){hex(i);hex(r);return 10;}
  if(pins()!=3)return 11;
 }
 return 0;
}
static U status,vec;
static int event(U v){
 L t=NOW;
 do{
  status=rd(0x41418)&255;vec=rd(0x41428)&255;
  if(status&0x1a)return 0;
  if(!(status&128)&&(vec==v||(v==2&&vec==6)))return 1;
 }while(NOW-t<4000);
 return 0;
}
static int stop(void){
 C=0xc2;delay(100);L t=NOW;
 do{status=rd(0x41418)&255;vec=rd(0x41428)&255;
 if((status&0x1b)==1&&vec==9&&pins()==3)return 1;
 }while(NOW-t<4000);return 0;
}
static int hw(U v,int restart,U *r){
 if(pins()!=3)return 1;
 D=0x84;C=0xc5;if(!event(2))return 2;
 D=v;if(!event(2))return 3;
 if(restart){
  C=0xc5;if(!event(10))return 4;
  D=0x85;
 }else{
  if(!stop())return 5;
  D=0x85;C=0xc5;
 }
 if(!event(2))return 6;
 C=0xc0;if(!event(8))return 7;
 // Allow master NACK clock to finish before STOP.
 delay(30);
 *r=rd(0x41410)&255;
 if(!stop())return 8;
 return *r==(v^255)?0:9;
}
void _init(void){
 __asm__ volatile("csrci mstatus,8":::"memory");
 CSR(mie,0);CSR(mtvec,trap);MUX=0;DATA=7u<<16;DIR=7u<<16;
 msg("\r\nVAJRA H14D | D scan, G GPIO, R controller, S repeated START, N NACK\r\n");
 for(;;){
  msg("> ");while(!(b(0x1130c)&4)){} B k=w(0x11308);if(k>=97&&k<=122)k-=32;
  if(k=='D'){diagnostic();continue;}
  if(k=='G'){
   int e=soft();if(e){U raw=sample;msg("FAIL GPIO stage sampledPins raw laterPins ");hex(e);hex((raw>>7)&3);hex(raw);hex(pins());end();}
   else msg("PASS GPIO 256/256 repeated START");
   msg("\r\n");continue;
  }
  if(k!='R'&&k!='S'&&k!='N')continue;
  C=128;delay(50);w(0x41400)=249;delay(50);w(0x41438)=9;delay(100);
  DATA=0;fence();delay(30);
  if(pins()!=3){U raw=sample;msg("FAIL idle raw laterPins ");hex(raw);hex(pins());msg("RESET\r\n");for(;;){}}
  if(k=='N'){
   D=0x86;C=0xc5;event(2);
   if((status&8)&&(vec==3||vec==5))msg("PASS controller NACK 43 ");
   else msg("CHECK NACK ");
   hex(status);hex(vec);line(3);msg("RESET required\r\n");for(;;){}
  }
  for(U i=0;i<1256;i++){
   U v=i<256?i:(i*157+73)&255,r=0;
   int e=hw(v,k=='S',&r);
   if(e){
    msg("FAIL HW stage index TX RX status S3 pins (hex) ");
    hex(e);hex(i);hex(v);hex(r);hex(status);hex(vec);hex(pins());
    line(3);msg("RESET required\r\n");for(;;){}
   }
   if(i==255)msg("PASS I2C1 256/256\r\n");
  }
  msg("PASS I2C1 1000/1000 ");tx(k);msg("\r\n");
 }
}
