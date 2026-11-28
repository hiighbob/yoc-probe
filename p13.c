typedef unsigned long u64; typedef unsigned int u32; typedef unsigned short u16;
static inline long sys6(long n,long a,long b,long c,long d,long e,long f){register long x8 asm("x8")=n;register long x0 asm("x0")=a;register long x1 asm("x1")=b;register long x2 asm("x2")=c;register long x3 asm("x3")=d;register long x4 asm("x4")=e;register long x5 asm("x5")=f;asm volatile("svc 0":"=r"(x0):"r"(x8),"0"(x0),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory","cc");return x0;}
static void w(const char*s){long l=0;while(s[l])l++;sys6(64,1,(long)s,l,0,0,0);}
static void wn(long v){char b[24];int i=23;b[i--]='\n';if(!v)b[i--]='0';int neg=v<0;if(neg)v=-v;while(v){b[i--]='0'+v%10;v/=10;}if(neg)b[i--]='-';sys6(64,1,(long)(b+i+1),23-i,0,0,0);}
static char prm[128];
static char buf8k[8192];
static u32 *sq_head,*sq_tail,*sq_mask,*sq_arr,*cq_head,*cq_tail,*cq_mask;
static char *cqes,*sqebase;
static long ring;
static void dumpnz(long base,long from,long to){
 for(long o=from;o<to;o+=4){
  u32 v=*(u32*)(base+o);
  if(v){w("  +");wn(o);w(" : ");wn(v);w("\n");}
 }
}
static void sqe_fill(char*s,unsigned char op,int fd,u64 off,u64 addr,u32 len,int nr,int bgid,int flags,u64 ud){
 for(long i=0;i<64;i++)s[i]=0;
 s[0]=op; s[1]=flags;
 *(int*)(s+4)=fd;
 *(u64*)(s+8)=off;
 *(u64*)(s+16)=addr;
 *(u32*)(s+24)=len;
 *(u64*)(s+32)=ud;
 *(u16*)(s+40)=(u16)bgid;
 if(op==31||op==32){*(int*)(s+4)=nr;}
}
static char* next_sqe(void){
 u32 t=*sq_tail; u32 idx=t&*sq_mask;
 sq_arr[idx]=idx;
 *sq_tail=t+1;
 return sqebase+(u64)idx*64;
}
static long wait_cqe(long want_ud,int spin){
 for(long k=0;k<spin;k++){
  u32 h=*cq_head,t=*cq_tail;
  if(h!=t){
   char*c=cqes+(u64)(h&*cq_mask)*16;
   long res=*(int*)c; u64 ud=*(u64*)(c+8);
   *cq_head=h+1;
   if(ud==want_ud)return res;
   k=0;
  }
 }
 return -9999;
}
static int sub_enter(long n){return (int)sys6(426,ring,n,0,0,0,0);}
void _start(){
 w("== SONDE PHASE 1 v8 - LAYOUT DECODE ==\n");
 ring=sys6(425,8,(long)prm,0,0,0,0);
 w("[A] setup -> ");wn(ring);
 if(ring<0)sys6(93,1,0,0,0,0,0);
 long r1=sys6(222,0,4096,3,0x8001,ring,0);
 long r2=sys6(222,0,4096,3,0x8001,ring,0x10000000);
 w("[B] region=");wn(r1);w("  SQES=");wn(r2);
 if(r1<0||r2<0){w("[X] arret\n");sys6(93,1,0,0,0,0,0);}
 u32 st_off=*(u32*)(prm+44), sm_off=*(u32*)(prm+48), sa_off=*(u32*)(prm+64);
 u32 ch_off=*(u32*)(prm+80), ct_off=*(u32*)(prm+84), cm_off=*(u32*)(prm+88), ce_off=*(u32*)(prm+100);
 w("[C] offsets: sq_tail=");wn(st_off);w(" sq_mask=");wn(sm_off);w(" sq_arr=");wn(sa_off);
 w("    cq_head=");wn(ch_off);w(" cq_tail=");wn(ct_off);w(" cq_mask=");wn(cm_off);w(" cqes=");wn(ce_off);
 sq_head=(u32*)(r1+0);
 sq_tail=(u32*)(r1+st_off);
 sq_mask=(u32*)(r1+sm_off);
 sq_arr=(u32*)(r1+sa_off);
 cq_head=(u32*)(r1+ch_off);
 cq_tail=(u32*)(r1+ct_off);
 cq_mask=(u32*)(r1+cm_off);
 cqes=(char*)(r1+ce_off);
 sqebase=(char*)r2;
 w("[D] verification: mask SQ=");wn(*sq_mask);w(" mask CQ=");wn(*cq_mask);
 if(*sq_mask!=7||*cq_mask!=15){w("[X] masques inattendus - dump:\n");dumpnz(r1,0,1024);sys6(93,1,0,0,0,0,0);}
 int pf[2];
 long pp=sys6(59,(long)pf,0,0,0,0,0);
 w("[E] pipe2 -> ");wn(pp);
 sqe_fill(next_sqe(),31,1,0,(u64)buf8k,4096,1,1,0,1);
 if(sub_enter(1)<0){w("[X] enter echec\n");sys6(93,1,0,0,0,0,0);}
 long pr=wait_cqe(1,30000000);
 w("[F] provide_buffers -> ");wn(pr);
 if(pr!=1){w("[X] provide echoue - dump region:\n");dumpnz(r1,0,1024);w("dump SQES:\n");dumpnz(r2,0,512);sys6(93,1,0,0,0,0,0);}
 long hits=0,miss=0,errs=0;
 for(int it=0;it<20;it++){
  sqe_fill(next_sqe(),22,pf[0],0,0,4096,0,1,8,2);
  sub_enter(1);
  for(volatile int d=0;d<3000;d++);
  sqe_fill(next_sqe(),32,1,0,0,0,1,1,0,3);
  sub_enter(1);
  long rr=wait_cqe(3,30000000);
  char one='x';
  sys6(64,pf[1],(long)&one,1,0,0,0);
  long rd=wait_cqe(2,30000000);
  if(rr==1){hits++;}else if(rr==0){miss++;}else{errs++;}
  if(rd<0)errs++;
  w("    iter ");wn(it);w(" : remove=");wn(rr);w(" read=");wn(rd);w("\n");
 }
 w("[G] RESULTAT: hits=");wn(hits);
 w("    misses=");wn(miss);
 w("    erreurs=");wn(errs);
 w("== FIN ==\n");
 sys6(93,0,0,0,0,0,0);
}
