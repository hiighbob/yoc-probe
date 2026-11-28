typedef unsigned long u64; typedef unsigned int u32; typedef unsigned short u16;
static inline long sys6(long n,long a,long b,long c,long d,long e,long f){register long x8 asm("x8")=n;register long x0 asm("x0")=a;register long x1 asm("x1")=b;register long x2 asm("x2")=c;register long x3 asm("x3")=d;register long x4 asm("x4")=e;register long x5 asm("x5")=f;asm volatile("svc 0":"=r"(x0):"r"(x8),"0"(x0),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory","cc");return x0;}
static void w(const char*s){long l=0;while(s[l])l++;sys6(64,1,(long)s,l,0,0,0);}
static void wn(long v){char b[24];int i=23;b[i--]='\n';if(!v)b[i--]='0';int neg=v<0;if(neg)v=-v;while(v){b[i--]='0'+v%10;v/=10;}if(neg)b[i--]='-';sys6(64,1,(long)(b+i+1),23-i,0,0,0);}
static char prm[128];
static char sqes[512];
static long ring;
static void dumpnz(long base,long from,long to){
 for(long o=from;o<to;o+=4){
  u32 v=*(u32*)(base+o);
  if(v){w("  +");wn(o);w(" : ");wn(v);w("\n");}
 }
}
void _start(){
 w("== DIAGNOSTIC v7 - CARTE DU RING ==\n");
 ring=sys6(425,8,(long)prm,0,0,0,0);
 w("[A] setup -> ");wn(ring);
 if(ring<0)sys6(93,1,0,0,0,0,0);
 long r1=sys6(222,0,4096,3,0x8001,ring,0);
 long r3=sys6(222,0,4096,3,0x8001,ring,0x8000000);
 long r2=sys6(222,0,4096,3,0x8001,ring,0x10000000);
 w("[B] SQ=");wn(r1);w("  CQ=");wn(r3);w("  SQES=");wn(r2);
 if(r1<0||r3<0||r2<0){w("[X] arret\n");sys6(93,1,0,0,0,0,0);}
 w("[C] dump SQ 240..1024 (non nuls):\n");dumpnz(r1,240,1024);
 w("[D] dump CQ 240..1024 (non nuls):\n");dumpnz(r3,240,1024);
 w("[E] dump SQES 0..512 (non nuls):\n");dumpnz(r2,0,512);
 w("[F] TEST 1: SQE separate ud=0x42\n");
 for(long i=0;i<512;i++)sqes[i]=0;
 *(u64*)(sqes+32)=0x42;
 *(u32*)(r1+24)=0;
 *(u32*)(r1+4)=1;
 sys6(426,ring,1,0,0,0,0);
 for(volatile long k=0;k<5000000;k++);
 w("    CQ+92: res=");wn(*(int*)(r3+92));w(" ud=");wn((long)*(u64*)(r3+100));
 w("    CQ+268: res=");wn(*(int*)(r3+268));w(" ud=");wn((long)*(u64*)(r3+276));
 w("    SQ head=");wn(*(u32*)(r1+0));w(" tail=");wn(*(u32*)(r1+4));
 w("    CQ head=");wn(*(u32*)(r3+0));w(" tail=");wn(*(u32*)(r3+4));
 w("[G] TEST 2: SQE integre SQ+256 ud=0x43\n");
 *(u32*)(r1+256+0)=0;
 *(u64*)(r1+256+32)=0x43;
 *(u32*)(r1+272)=1;
 *(u32*)(r1+4)=2;
 sys6(426,ring,1,0,0,0,0);
 for(volatile long k=0;k<5000000;k++);
 w("    CQ+268: res=");wn(*(int*)(r3+268));w(" ud=");wn((long)*(u64*)(r3+276));
 w("    CQ+284: res=");wn(*(int*)(r3+284));w(" ud=");wn((long)*(u64*)(r3+292));
 w("    SQ head=");wn(*(u32*)(r1+0));w(" tail=");wn(*(u32*)(r1+4));
 w("    CQ head=");wn(*(u32*)(r3+0));w(" tail=");wn(*(u32*)(r3+4));
 w("[H] dump SQ 240..1024 apres tests:\n");dumpnz(r1,240,1024);
 w("[I] dump CQ 240..1024 apres tests:\n");dumpnz(r3,240,1024);
 w("== FIN ==\n");
 sys6(93,0,0,0,0,0,0);
}
