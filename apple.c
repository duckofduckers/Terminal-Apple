// spinning apple = holy IQ
#ifdef _WIN64
typedef unsigned long long usize;
typedef long long isize;
#elif defined(_WIN32)
typedef unsigned int usize;
typedef int isize;
#else
typedef __SIZE_TYPE__ usize;
typedef __PTRDIFF_TYPE__ isize;
#endif
#ifdef _MSC_VER
#define STDCALL __stdcall
#else
#define STDCALL __attribute__((stdcall))
#endif
#ifdef _WIN32
void*STDCALL GetStdHandle(unsigned int);
int STDCALL GetConsoleMode(void*,unsigned int*);
int STDCALL SetConsoleMode(void*,unsigned int);
int STDCALL GetConsoleScreenBufferInfo(void*,void*);
int STDCALL GetNumberOfConsoleInputEvents(void*,unsigned int*);
int STDCALL ReadConsoleInputA(void*,void*,unsigned int,unsigned int*);
int STDCALL WriteFile(void*,const void*,unsigned int,unsigned int*,void*);
void STDCALL Sleep(unsigned int);
void STDCALL ExitProcess(unsigned int);
int STDCALL SetConsoleCtrlHandler(int(STDCALL*)(unsigned int),int);
#else
int tcgetattr(int,void*);
int tcsetattr(int,int,const void*);
int ioctl(int,unsigned long,...);
isize read(int,void*,usize);
isize write(int,const void*,usize);
void _exit(int);
int select(int,void*,void*,void*,void*);
void(*signal(int,void(*)(int)))(int);
#endif
#define MAXW 512
#define MAXH 160
#define SPD 33
#define MAXCAP (MAXW*MAXH)
#define BUFSZ (MAXCAP*6+MAXH+32)
#define POOL 1048576
#define PI 3.14159265f
#define TAU 6.28318530f
struct{long long pool[POOL/8];usize top;}mem;
float*zbf;
char*scr,*buf;
unsigned char*col;
float A=0.0f;
int cw_=60,ch_=28,pw_=0,ph_=0;
#ifdef _WIN32
void*hin,*hout;
unsigned int oin,oout;
#else
long tty[16],raw[16];
#endif
void die(const char*msg,usize n);
static inline void mset(void*p,unsigned char v,usize n){
unsigned char*d=(unsigned char*)p;
while(n--)*d++=v;
}
static inline void mcpy(void*p,const void*s,usize n){
unsigned char*a=(unsigned char*)p;
const unsigned char*b=(const unsigned char*)s;
while(n--)*a++=*b++;
}
static inline void*mget(usize n){
if(n>POOL-7UL)die("OOM",3);
n=(n+7UL)&~7UL;
if(mem.top>POOL-n)die("OOM",3);
unsigned char*p=(unsigned char*)mem.pool+mem.top;
mem.top+=n;
mset(p,0,n);
return p;
}
static inline void mrel(void){
mset(mem.pool,0,mem.top);
mem.top=0;
}
static inline void wr(const void*b,usize n){
#ifdef _WIN32
unsigned int w=0;
WriteFile(hout,b,(unsigned int)n,&w,0);
#else
isize _=write(1,b,n);
(void)_;
#endif
}
static inline void putc_s(char**p,char*e,char c){
if(*p<e)*(*p)++=c;
}
static inline void putm(char**p,char*e,const void*s,usize n){
if(*p>=e)return;
usize r=(usize)(e-*p);
if(n>r)n=r;
mcpy(*p,s,n);
*p+=n;
}
void die(const char*msg,usize n){
#ifdef _WIN32
if(hin)SetConsoleMode(hin,oin);
if(hout)SetConsoleMode(hout,oout);
#else
tcsetattr(0,0,tty);
#endif
char b[64],*p=b,*e=b+sizeof(b);
putm(&p,e,"\x1b[?25h\x1b[?1049l",14);
putm(&p,e,msg,n);
putc_s(&p,e,'\n');
wr(b,(usize)(p-b));
mrel();
#ifdef _WIN32
ExitProcess(0);
#else
_exit(0);
#endif
}
#ifdef _WIN32
int STDCALL ctl(unsigned int t){
(void)t;
die("Exited.",7);
return 1;
}
#else
void sig(int s){
(void)s;
die("Exited.",7);
}
#endif
static inline void winsz(int*w,int*h){
int tw=60,th=28;
#ifdef _WIN32
short cs[11];
if(GetConsoleScreenBufferInfo(hout,cs)){
tw=(int)(cs[7]-cs[5]+1);
th=(int)(cs[8]-cs[6]+1);
}
#else
struct{unsigned short r,c,xp,yp;}ws;
#if defined(__APPLE__)||defined(__FreeBSD__)||defined(__OpenBSD__)||defined(__NetBSD__)||defined(__DragonFly__)
unsigned long req=0x40087468UL;
#else
unsigned long req=0x5413UL;
#endif
if(ioctl(1,req,&ws)==0&&ws.c>0&&ws.r>0){tw=ws.c;th=ws.r;}
#endif
if(tw<20)tw=20;
if(tw>MAXW)tw=MAXW;
if(th<10)th=10;
if(th>MAXH)th=MAXH;
*w=tw;
*h=th;
}
static inline float fsin(float x){
while(x>PI)x-=TAU;
while(x<-PI)x+=TAU;
if(x>PI*0.5f)x=PI-x;
else if(x<-PI*0.5f)x=-PI-x;
float x2=x*x;
return x*(1.0f-x2*(0.16666667f-x2*(0.00833333f-x2*0.00019841f)));
}
static inline float fcos(float x){
return fsin(x+PI*0.5f);
}
static inline float finvsqrt(float x){
if(x<=0.00001f)return 1.0f;
float x2=x*0.5f;
unsigned int i;
mcpy(&i,&x,4);
i=0x5f3759dfU-(i>>1);
mcpy(&x,&i,4);
x=x*(1.5f-(x2*x*x));
return x;
}
static inline void plot(float lx,float ly,float lz,float nx,float ny,float nz,int mat,float sA,float cA,float sT,float cT,float sc){
float cy=ly+0.12f;
float rx=lx*cA-lz*sA;
float rz=lx*sA+lz*cA;
float ry=cy*cT-rz*sT;
float fz=cy*sT+rz*cT;
float z=fz+4.2f;
if(z<=0.5f)return;
float ooz=1.0f/z;
int xp=(int)(cw_*0.5f+sc*2.6f*ooz*rx+0.5f);
int yp=(int)(ch_*0.5f+sc*1.3f*ooz*ry+0.5f);
if((unsigned int)xp>=(unsigned int)cw_||(unsigned int)yp>=(unsigned int)ch_)return;
int idx=yp*cw_+xp;
if(ooz<=zbf[idx])return;
zbf[idx]=ooz;
float rnx=nx*cA-nz*sA;
float rnz=nx*sA+nz*cA;
float rny=ny*cT-rnz*sT;
float fnz=ny*sT+rnz*cT;
float inv=finvsqrt(rnx*rnx+rny*rny+fnz*fnz);
float lum=(rnx*(-0.55f)+rny*(-0.65f)+fnz*(-0.52f))*inv;
if(mat==1){
if(lum>0.82f){scr[idx]='@';col[idx]=97;}
else if(lum>0.50f){scr[idx]='#';col[idx]=91;}
else if(lum>0.18f){scr[idx]='*';col[idx]=91;}
else if(lum>-0.15f){scr[idx]='=';col[idx]=31;}
else{scr[idx]='.';col[idx]=31;}
}else if(mat==2){
scr[idx]=lum>0.1f?'|':':';
col[idx]=33;
}else{
scr[idx]=lum>0.2f?'%':',';
col[idx]=lum>0.2f?92:32;
}
}
void drw(void){
winsz(&cw_,&ch_);
int cap=cw_*ch_;
mset(scr,' ',(usize)cap);
mset(col,0,(usize)cap);
mset(zbf,0,(usize)cap*sizeof(float));
float sc=(cw_*0.5f<(float)ch_)?cw_*0.5f:(float)ch_;
float sA=fsin(A),cA=fcos(A),sT=fsin(0.28f),cT=fcos(0.28f);
for(float ph=0.05f;ph<PI;ph+=0.05f){
float sp=fsin(ph),cp=fcos(ph);
float r=sp*(1.0f+0.20f*cp);
float d1=1.0f-sp*sp;
float d3=d1*d1*d1;
float y=-cp+0.42f*d3*(cp>0.0f?1.0f:-0.55f);
for(float th=0.0f;th<TAU;th+=0.05f){
float ct=fcos(th),st=fsin(th);
float x=r*ct,z=r*st;
plot(x,y,z,x,y*0.85f,z,1,sA,cA,sT,cT,sc);
}
}
for(float t=0.0f;t<=1.0f;t+=0.03f){
float sx=0.14f*t*t,sy=-0.56f-0.65f*t;
for(float a=0.0f;a<TAU;a+=0.45f){
float ca=fcos(a),sa=fsin(a);
plot(sx+0.065f*ca,sy,0.065f*sa,ca,-0.2f,sa,2,sA,cA,sT,cT,sc);
}
}
for(float u=0.0f;u<=1.0f;u+=0.035f){
float lw=0.28f*fsin(PI*u);
for(float v=-1.0f;v<=1.0f;v+=0.12f){
float lx=0.06f+0.68f*u;
float ly=-0.88f-0.24f*u+0.12f*u*u+0.08f*v*lw;
float lz=v*lw;
plot(lx,ly,lz,-0.25f,-0.9f,0.3f*v,3,sA,cA,sT,cT,sc);
}
}
char*p=buf,*e=buf+BUFSZ;
if(cw_!=pw_||ch_!=ph_){putm(&p,e,"\x1b[2J",4);pw_=cw_;ph_=ch_;}
putm(&p,e,"\x1b[H",3);
unsigned char cur=0;
for(int y=0;y<ch_;y++){
int base=y*cw_;
for(int x=0;x<cw_;x++){
unsigned char nc=col[base+x];
if(nc!=cur){
if(nc==0){putm(&p,e,"\x1b[0m",4);}
else{
char cc[5]={'\x1b','[',(char)('0'+nc/10),(char)('0'+nc%10),'m'};
putm(&p,e,cc,5);
}
cur=nc;
}
putc_s(&p,e,scr[base+x]);
}
if(y+1<ch_)putc_s(&p,e,'\n');
}
if(cur)putm(&p,e,"\x1b[0m",4);
wr(buf,(usize)(p-buf));
A+=0.06f;
if(A>TAU)A-=TAU;
}
int main(void){
#ifdef _WIN32
hin=GetStdHandle((unsigned int)-10);
hout=GetStdHandle((unsigned int)-11);
GetConsoleMode(hin,&oin);
GetConsoleMode(hout,&oout);
SetConsoleMode(hin,oin&~7U);
SetConsoleMode(hout,oout|4U);
SetConsoleCtrlHandler(ctl,1);
#else
tcgetattr(0,tty);
mcpy(raw,tty,sizeof(tty));
#ifdef __APPLE__
((unsigned long*)raw)[3]&=~(8UL|128UL|256UL);
((unsigned char*)raw)[4*sizeof(long)+16]=0;
((unsigned char*)raw)[4*sizeof(long)+17]=0;
#elif defined(__FreeBSD__)||defined(__OpenBSD__)||defined(__NetBSD__)||defined(__DragonFly__)
((unsigned int*)raw)[3]&=~(8U|128U|256U);
((unsigned char*)raw)[32]=0;
((unsigned char*)raw)[33]=0;
#else
((unsigned int*)raw)[3]&=~(1U|2U|8U);
((unsigned char*)raw)[22]=0;
((unsigned char*)raw)[23]=0;
#endif
tcsetattr(0,0,raw);
signal(1,sig);
signal(2,sig);
signal(15,sig);
#endif
zbf=(float*)mget(MAXCAP*sizeof(float));
scr=(char*)mget(MAXCAP);
col=(unsigned char*)mget(MAXCAP);
buf=(char*)mget(BUFSZ);
wr("\x1b[?1049h\x1b[2J\x1b[H\x1b[?25l",21);
for(;;){
drw();
#ifdef _WIN32
Sleep(SPD);
unsigned int ev=0,nr=0,rec[5];
GetNumberOfConsoleInputEvents(hin,&ev);
while(ev--){
if(ReadConsoleInputA(hin,rec,1,&nr)&&((unsigned short*)rec)[0]==1&&((int*)rec)[1]){
unsigned char ch=((unsigned char*)rec)[14];
unsigned short vk=((unsigned short*)rec)[5];
if(ch==3||vk==0x1B||ch=='q'||ch=='Q')die("Exited.",7);
}
}
#else
struct{long s;long u;}tv={SPD/1000,(SPD%1000)*1000};
select(0,0,0,0,&tv);
unsigned char in[64];
isize n=read(0,in,sizeof(in));
if(n==1&&in[0]==27)die("Exited.",7);
for(isize i=0;i<n;i++){
if(in[i]==3||in[i]=='q'||in[i]=='Q')die("Exited.",7);
if(in[i]==27)break;
}
#endif
}
}
