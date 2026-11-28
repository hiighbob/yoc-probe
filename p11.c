typedef unsigned long u64; typedef unsigned int u32; typedef unsigned short u16;
static inline long sys6(long n,long a,long b,long c,long d,long e,long f){register long x8 asm("x8")=n;register long x0 asm("x0")=a;register long x1 asm("x1")=b;register long x2 asm("x2")=c;register long x3 asm("x3")=d;register long x4 asm("x4")=e;register long x5 asm("x5")=f;asm volatile("svc 0":"=r"(x0):"r"(x8),"0"(x0),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory","cc");return x0;}
static void w(const char*s){long l=0;while(s[l])l++;sys6(64,1,(long)s,l,0,0,0);}
static void wn(long v){char b[24];int i=23;b[i--]='\n';if(!v)b[i--]='0';int neg=v<0;if(neg)v=-v;while(v){b[i--]='0'+v%10;v/=10;}if(neg)b[i--]='-';sys6(64,1,(long)(b+i+1),23-i,0,0,0);}
static char prm[128];
static char sqes[512];
static long ring;
static void dumpn(long base,long words){
 for(long o=0;o<words*4;o+=4){
  u32 v=*(u32*)(base+o);
  if(v){w("  +");wn(o);w(" : ");wn(v);w("\n");}
 }
}
static long nzcount(long base,long words){
 long c=0;
 for(long o=0;o<words*4;o+=4)if(*(u32*)(base+o))c++;
 return c;
}
void _start(){
 w("== DIAGNOSTIC MMAP v6 ==\n");
 ring=sys6(425,8,(long)prm,0,0,0,0);
 w("[A] setup -> ");wn(ring);
 if(ring<0)sys6(93,1,0,0,0,0,0);
 w("[B] params (mots non nuls):\n");
 dumpn((long)prm,32);
 long r1=sys6(222,0,4096,3,1,ring,0);
 w("[C] SQ mmap flags=MAP_SHARED -> ");wn(r1);
 if(r1>0){w("    mots non nuls: ");wn(nzcount(r1,256));}
 long r1p=sys6(222,0,4096,3,0x8001,ring,0);
 w("[D] SQ mmap flags=POPULATE -> ");wn(r1p);
 if(r1p>0){w("    mots non nuls: ");wn(nzcount(r1p,256));dumpn(r1p,64);}
 long r3=sys6(222,0,4096,3,0x8001,ring,0x8000000);
 w("[E] CQ mmap POPULATE -> ");wn(r3);
 if(r3>0){w("    mots non nuls: ");wn(nzcount(r3,256));dumpn(r3,64);}
 long r2=sys6(222,0,4096,3,0x8001,ring,0x10000000);
 w("[F] SQES mmap POPULATE -> ");wn(r2);
 if(r2>0){w("    mots non nuls: ");wn(nzcount(r2,256));}
 if(r1p<0&&r1<0){w("[X] aucun mmap SQ - arret\n");sys6(93,1,0,0,0,0,0);}
 long sq=r1p>0?r1p:r1;
 w("[G] test NOP layout standard:\n");
 for(long i=0;i<512;i++)sqes[i]=0;
 sqes[0]=0;
 *(u64*)(sqes+32)=0x42;
 *(u32*)(sq+24)=0;
 *(u32*)(sq+4)=1;
 long er=sys6(426,ring,1,0,0,0,0);
 w("    enter -> ");wn(er);
 long seen=-1;
 for(long k=0;k<20000000;k++){
  u32 h=*(u32*)(sq+0), t=*(u32*)(sq+4);
  if(h!=t){seen=(long)h;break;}
  if(r3>0){u32 ch=*(u32*)(r3+0), ct=*(u32*)(r3+4);if(ch!=ct){seen=1000+(long)ch;break;}}
 }
 w("    observation SQ head=" );wn(seen);
 if(r3>0){
  w("[H] CQ apres enter (mots non nuls): ");wn(nzcount(r3,256));
  dumpn(r3,64);
 }
 w("[I] SQ apres enter (mots non nuls): ");wn(nzcount(sq,256));
 dumpn(sq,64);
 w("== FIN DIAG ==\n");
 sys6(93,0,0,0,0,0,0);
}
