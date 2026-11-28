typedef unsigned long u64; typedef unsigned int u32; typedef unsigned short u16;
static inline long sys6(long n,long a,long b,long c,long d,long e,long f){register long x8 asm("x8")=n;register long x0 asm("x0")=a;register long x1 asm("x1")=b;register long x2 asm("x2")=c;register long x3 asm("x3")=d;register long x4 asm("x4")=e;register long x5 asm("x5")=f;asm volatile("svc 0":"=r"(x0):"r"(x8),"0"(x0),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory","cc");return x0;}
static void w(const char*s){long l=0;while(s[l])l++;sys6(64,1,(long)s,l,0,0,0);}
static void wn(long v){char b[24];int i=23;b[i--]='\n';if(!v)b[i--]='0';int neg=v<0;if(neg)v=-v;while(v){b[i--]='0'+v%10;v/=10;}if(neg)b[i--]='-';sys6(64,1,(long)(b+i+1),23-i,0,0,0);}
static char prm[128];
static char sqes[512];
static char buf8k[8192];
static u32 *sq_tail,*sq_mask,*sq_arr,*cq_head,*cq_tail,*cq_mask;
static char *cqes;
static long ring;
static void mzero(char*p,long n){for(long i=0;i<n;i++)p[i]=0;}
static void sqe_fill(char*s,unsigned char op,int fd,u64 off,u64 addr,u32 len,int nr,int bgid,int flags,u64 ud){
 mzero(s,64);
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
 return sqes+(u64)idx*64;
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
static long map_try(long off,long exact){
 long lens[3]; lens[0]=exact; lens[1]=4096; lens[2]=8192;
 long fls[2]; fls[0]=1; fls[1]=0x8001;
 for(int r=0;r<3;r++)
  for(int li=0;li<3;li++)
   for(int fi=0;fi<2;fi++){
    long a=sys6(222,0,lens[li],3,fls[fi],ring,off);
    if(a>0)return a;
   }
 return -1;
}
static long calib_sq(long base){
 for(long o=16;o<1020;o+=4){
  u32 m=*(u32*)(base+o), e=*(u32*)(base+o+4);
  if(m>=1&&m<=63&&e==m+1&&((e&(e-1))==0)){
   int ok=1;
   for(long z=o+16;z<o+48;z+=4)if(*(u32*)(base+z)!=0){ok=0;break;}
   if(ok)return o;
  }
 }
 return -1;
}
static long calib_cq(long base){
 for(long o=16;o<1020;o+=4){
  u32 m=*(u32*)(base+o), e=*(u32*)(base+o+4);
  if(m>=1&&m<=63&&e==m+1&&((e&(e-1))==0)){
   int ok=1;
   for(long z=o+12;z<o+140;z+=4)if(*(u32*)(base+z)!=0){ok=0;break;}
   if(ok)return o;
  }
 }
 return -1;
}
static void dump(long base){
 for(long o=0;o<256;o+=4){
  w("  +");wn(o);w(" : ");wn(*(u32*)(base+o));w("\n");
 }
}
void _start(){
 w("== SONDE PHASE 1 v5 AUTO-CALIBRANTE ==\n");
 long r1=-1,r3=-1,r2=-1;
 for(int round=0;round<5;round++){
  ring=sys6(425,8,(long)prm,0,0,0,0);
  w("[round ");wn(round);w("] setup -> ");wn(ring);
  if(ring<0)continue;
  r1=map_try(0,92);
  r3=map_try(0x8000000,220);
  r2=map_try(0x10000000,512);
  w("  SQ=");wn(r1);
  w("  CQ=");wn(r3);
  w("  SQES=");wn(r2);
  if(r1>0&&r3>0&&r2>0)break;
  sys6(57,ring,0,0,0,0,0);
 }
 if(r1<0||r3<0||r2<0){w("[X] mapping impossible - arret\n");sys6(93,1,0,0,0,0,0);}
 long mo=calib_sq(r1);
 long co=calib_cq(r3);
 w("[A] mask_off SQ=");wn(mo);
 w("    mask_off CQ=");wn(co);
 if(mo<16||co<16){
  w("[X] calibration echouee - dump SQ:\n");dump(r1);
  w("[X] dump CQ:\n");dump(r3);
  sys6(93,1,0,0,0,0,0);
 }
 sq_tail=(u32*)(r1+mo-4);
 sq_mask=(u32*)(r1+mo);
 sq_arr=(u32*)(r1+mo+16);
 cq_head=(u32*)(r3+co-8);
 cq_tail=(u32*)(r3+co-4);
 cq_mask=(u32*)(r3+co);
 cqes=(char*)(r3+co+12);
 w("[B] SQ: head=");wn(mo-8);w(" tail=");wn(mo-4);w(" mask=");wn(mo);w(" arr=");wn(mo+16);
 w("[C] CQ: head=");wn(co-8);w(" tail=");wn(co-4);w(" mask=");wn(co);w(" cqes=");wn(co+12);
 w("[D] mask SQ lu=");wn(*sq_mask);w(" mask CQ lu=");wn(*cq_mask);
 int pf[2];
 long pp=sys6(59,(long)pf,0,0,0,0,0);
 w("[E] pipe2 -> ");wn(pp);
 long hits=0,miss=0,errs=0;
 for(int it=0;it<20;it++){
  mzero(sqes,512);
  sqe_fill(next_sqe(),31,1,0,(u64)buf8k,4096,1,1,0,1);
  if(sub_enter(1)<0){errs++;continue;}
  long pr=wait_cqe(1,20000000);
  if(pr!=1){errs++;continue;}
  sqe_fill(next_sqe(),22,pf[0],0,0,4096,0,1,8,2);
  sub_enter(1);
  for(volatile int d=0;d<3000;d++);
  sqe_fill(next_sqe(),32,1,0,0,0,1,1,0,3);
  sub_enter(1);
  long rr=wait_cqe(3,20000000);
  char one='x';
  sys6(64,pf[1],(long)&one,1,0,0,0);
  long rd=wait_cqe(2,20000000);
  if(rr==1){hits++;}else if(rr==0){miss++;}else{errs++;}
  if(rd<0)errs++;
  w("    iter ");wn(it);w(" : remove=");wn(rr);w(" read=");wn(rd);w("\n");
 }
 w("[F] RESULTAT: hits=");wn(hits);
 w("    misses=");wn(miss);
 w("    erreurs=");wn(errs);
 w("== FIN ==\n");
 sys6(93,0,0,0,0,0,0);
}
