#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "hires.h"

#ifdef _WIN32
#include <windows.h>
#endif

//Tunnel geometry, recovered from the original table generator (CPP_tunnel_table):
// ring j (0..255) is an ellipse with half axes 8192/(36+j) x 5120/(36+j) around the screen center (160,100),
// the angle is split into 256 sectors, texel u = 255-sector, texel v(depth) = 255-j,
// brightness of the far part fades to black linearly (level = (map+768)>>10, 32 = full brightness).

static int   map_w=0,map_h=0;
static float map_scale=1.0f;
float HR_DepthK=1.44f;
static int32_t *map_u=NULL;   //texel position * 256 (edge based coordinates)
static int32_t *map_v=NULL;
static uint8_t *map_b=NULL;   //brightness 0..255

void HR_Free(void)
{
 free(map_u);free(map_v);free(map_b);
 map_u=map_v=NULL;map_b=NULL;
 map_w=map_h=0;
}

void HR_Setup(float scale,int *out_w,int *out_h)
{
 HR_Free();
 int w=(int)(320.0f*scale+0.5f);
 int h=(int)(200.0f*scale+0.5f);
 map_w=w;map_h=h;map_scale=(float)w/320.0f;

 map_u=(int32_t*)malloc(sizeof(int32_t)*w*h);
 map_v=(int32_t*)malloc(sizeof(int32_t)*w*h);
 map_b=(uint8_t*)malloc(w*h);
 if(!map_u||!map_v||!map_b){HR_Free();*out_w=*out_h=0;return;}

 const float S=map_scale;
 const float cx=160.0f*S,cy=100.0f*S;
 const float twopi=6.28318530718f;

 for(int y=0;y<h;y++)
 {
  for(int x=0;x<w;x++)
  {
   //pixel center in low-res units relative to the tunnel center
   float dx=((x+0.5f)-cx)/S;
   float dy=((y+0.5f)-cy)/S;
   float rp=sqrtf((dx/8192.0f)*(dx/8192.0f)+(dy/5120.0f)*(dy/5120.0f));
   float jf=(rp>1e-9f)?((1.0f/rp-36.0f)/HR_DEPTH_K):1000.0f;
   if(jf>255.5f)jf=255.5f;
   if(jf<0.0f)jf=0.0f;

   float th=atan2f(dx/8192.0f,-dy/5120.0f);
   if(th<0)th+=twopi;
   float ic=th*(256.0f/twopi);                  //continuous sector index

   float up=256.0f-ic;                          //texel edge coordinates
   float vp=256.0f-(jf-0.45f);

   float hic=255.0f-(jf-0.45f);
   float level=hic*0.25f+0.75f;                 //(hi*256+768)/1024
   float b=level/32.0f;
   if(b>1.0f)b=1.0f;
   if(b<0.0f)b=0.0f;

   int i=y*w+x;
   map_u[i]=(int32_t)floorf(up*256.0f);
   map_v[i]=(int32_t)floorf(vp*256.0f);
   map_b[i]=(uint8_t)(b*255.0f+0.5f);
  }
 }
 *out_w=w;*out_h=h;
}

struct Job
{
 uint32_t *dst;int dst_stride;
 int X0,Y0,WW,HH;           //destination rectangle in hires pixels
 int mx,my;                 //map offset in hires pixels
 const uint8_t *tex;
 int su,sv;                 //scroll * 256
 const uint32_t *pal;
 int row_from,row_to;
};

static void DoRows(const Job *j)
{
 for(int yy=j->row_from;yy<j->row_to;yy++)
 {
  int my=yy+j->my;                  //map row
  if(my<0)my=0;
  if(my>=map_h)my=map_h-1;
  uint32_t *d=j->dst+(size_t)(yy+j->Y0)*j->dst_stride+j->X0;
  const int32_t *mu=map_u+(size_t)my*map_w;
  const int32_t *mv=map_v+(size_t)my*map_w;
  const uint8_t *mb=map_b+(size_t)my*map_w;
  for(int xx=0;xx<j->WW;xx++)
  {
   int mx=xx+j->mx;
   if(mx<0)mx=0;
   if(mx>=map_w)mx=map_w-1;

   int u=mu[mx]+j->su-128;         //-0.5 texel: texel centers
   int v=mv[mx]+j->sv-128;
   int x0=(u>>8)&255,x1=(x0+1)&255,fx=u&255;
   int y0=(v>>8)&255,y1=(y0+1)&255,fy=v&255;

   uint32_t c00=j->pal[j->tex[(y0<<8)|x0]];
   uint32_t c10=j->pal[j->tex[(y0<<8)|x1]];
   uint32_t c01=j->pal[j->tex[(y1<<8)|x0]];
   uint32_t c11=j->pal[j->tex[(y1<<8)|x1]];

   int w00=(256-fx)*(256-fy),w10=fx*(256-fy),w01=(256-fx)*fy,w11=fx*fy; //sum = 65536
   int bb=mb[mx]+(mb[mx]>>7);                                            //0..256

   int r=((int)((c00>>16)&255)*w00+(int)((c10>>16)&255)*w10+(int)((c01>>16)&255)*w01+(int)((c11>>16)&255)*w11)>>16;
   int g=((int)((c00>>8)&255)*w00+(int)((c10>>8)&255)*w10+(int)((c01>>8)&255)*w01+(int)((c11>>8)&255)*w11)>>16;
   int b2=((int)(c00&255)*w00+(int)(c10&255)*w10+(int)(c01&255)*w01+(int)(c11&255)*w11)>>16;

   r=(r*bb)>>8;g=(g*bb)>>8;b2=(b2*bb)>>8;
   d[xx]=0xFF000000u|((uint32_t)r<<16)|((uint32_t)g<<8)|(uint32_t)b2;
  }
 }
}

#ifdef _WIN32
static DWORD WINAPI Worker(LPVOID p){DoRows((const Job*)p);return 0;}
#endif

void HR_RenderTunnel(uint32_t *dst,int dst_stride,int x0,int y0,int w,int h,int sx,int sy,const uint8_t *tex,uint16_t scroll,const uint32_t *pal32)
{
 if(!map_u)return;
 Job base;
 base.dst=dst;base.dst_stride=dst_stride;
 base.X0=(int)floorf(x0*map_scale+0.5f);
 base.Y0=(int)floorf(y0*map_scale+0.5f);
 int X1=(int)floorf((x0+w)*map_scale+0.5f);
 int Y1=(int)floorf((y0+h)*map_scale+0.5f);
 base.WW=X1-base.X0;
 base.HH=Y1-base.Y0;
 base.mx=(int)floorf(sx*map_scale+0.5f);
 base.my=(int)floorf(sy*map_scale+0.5f);
 base.tex=tex;
 base.su=(scroll&255)*256;
 base.sv=((scroll>>8)&255)*256;
 base.pal=pal32;

#ifdef _WIN32
 SYSTEM_INFO si;GetSystemInfo(&si);
 int n=(int)si.dwNumberOfProcessors;
 if(n>8)n=8;
 if(n<1)n=1;
 if(base.HH<64)n=1;
 if(n>1)
 {
  Job jobs[8];HANDLE th[8];
  int rows=base.HH,used=0;
  for(int i=0;i<n;i++)
  {
   jobs[i]=base;
   jobs[i].row_from=rows*i/n;
   jobs[i].row_to=rows*(i+1)/n;
   th[i]=(i==0)?NULL:CreateThread(NULL,0,Worker,&jobs[i],0,NULL);
   if(i>0&&th[i]==NULL)DoRows(&jobs[i]); //thread creation failed, do it here
   else if(i>0)used++;
  }
  DoRows(&jobs[0]);
  HANDLE hs[8];int c=0;
  for(int i=1;i<n;i++)if(th[i])hs[c++]=th[i];
  if(c)WaitForMultipleObjects(c,hs,TRUE,INFINITE);
  for(int i=0;i<c;i++)CloseHandle(hs[i]);
  (void)used;
  return;
 }
#endif
 base.row_from=0;base.row_to=base.HH;
 DoRows(&base);
}

//---- 3D model triangles ---------------------------------------------------------------------

static inline void ApplyShade(float L,float &r,float &g,float &b)
{
 if(L<=32.0f)
 {
  if(L<0)L=0;
  float k=L*(1.0f/32.0f);
  r*=k;g*=k;b*=k;
 }
 else
 {
  if(L>63.0f)L=63.0f;
  float w=(L-32.0f)*6.0f*(1.0f/256.0f);
  r+=(255.0f-r)*w;g+=(255.0f-g)*w;b+=(255.0f-b)*w;
 }
}

static inline float EdgeFn(float ax,float ay,float bx,float by,float px,float py)
{
 return (bx-ax)*(py-ay)-(by-ay)*(px-ax);
}

void HR_DrawTri(uint32_t *dst,int dst_stride,const HRTri *t,const uint32_t *pal32,int layer)
{
 //the original rasterizer draws only one winding (the other one is a back face)
 float area=EdgeFn(t->x[0],t->y[0],t->x[1],t->y[1],t->x[2],t->y[2]);
 if(!(area>0.0f))return;

 float minx=t->x[0],maxx=t->x[0],miny=t->y[0],maxy=t->y[0];
 for(int i=1;i<3;i++)
 {
  if(t->x[i]<minx)minx=t->x[i];
  if(t->x[i]>maxx)maxx=t->x[i];
  if(t->y[i]<miny)miny=t->y[i];
  if(t->y[i]>maxy)maxy=t->y[i];
 }
 int x0=(int)floorf(minx),x1=(int)ceilf(maxx);
 int y0=(int)floorf(miny),y1=(int)ceilf(maxy);
 if(x0<t->cx0)x0=t->cx0;
 if(y0<t->cy0)y0=t->cy0;
 if(x1>t->cx1)x1=t->cx1;
 if(y1>t->cy1)y1=t->cy1;
 if(x0>=x1||y0>=y1)return;

 const float inv=1.0f/area;
 const int type=t->type;
 float fr=0,fg=0,fb=0;
 if(type<=1)
 {
  uint32_t c=pal32[t->colour&255];
  fr=(float)((c>>16)&255);fg=(float)((c>>8)&255);fb=(float)(c&255);
 }
 const float ghost_a=85.0f/256.0f;

 for(int y=y0;y<y1;y++)
 {
  float py=y+0.5f;
  uint32_t *d=dst+(size_t)y*dst_stride;
  for(int x=x0;x<x1;x++)
  {
   float px=x+0.5f;
   float e0=EdgeFn(t->x[1],t->y[1],t->x[2],t->y[2],px,py);
   float e1=EdgeFn(t->x[2],t->y[2],t->x[0],t->y[0],px,py);
   float e2=EdgeFn(t->x[0],t->y[0],t->x[1],t->y[1],px,py);
   if(e0<0||e1<0||e2<0)continue;
   float w0=e0*inv,w1=e1*inv,w2=e2*inv;

   float r,g,b,a=1.0f;
   if(type<=1)
   {
    r=fr;g=fg;b=fb;
    if(type==1)ApplyShade(w0*t->sh[0]+w1*t->sh[1]+w2*t->sh[2],r,g,b);
    else ApplyShade(t->sh[0],r,g,b);
   }
   else
   {
    float u=w0*t->u[0]+w1*t->u[1]+w2*t->u[2]-0.5f;
    float v=w0*t->v[0]+w1*t->v[1]+w2*t->v[2]-0.5f;
    int iu=(int)floorf(u),iv=(int)floorf(v);
    float fu=u-iu,fv=v-iv;
    int ua=iu<0?0:(iu>255?255:iu),ub=iu+1<0?0:(iu+1>255?255:iu+1);
    int va=iv<0?0:(iv>255?255:iv),vb=iv+1<0?0:(iv+1>255?255:iv+1);
    uint8_t i00=t->tex[(va<<8)|ua],i10=t->tex[(va<<8)|ub],i01=t->tex[(vb<<8)|ua],i11=t->tex[(vb<<8)|ub];
    float k00=(1-fu)*(1-fv),k10=fu*(1-fv),k01=(1-fu)*fv,k11=fu*fv;
    if(t->key)
    {
     if(!i00)k00=0;
     if(!i10)k10=0;
     if(!i01)k01=0;
     if(!i11)k11=0;
     a=k00+k10+k01+k11;
     if(a<=0.001f)continue;
     float s=1.0f/a;
     k00*=s;k10*=s;k01*=s;k11*=s;
    }
    uint32_t c00=pal32[i00],c10=pal32[i10],c01=pal32[i01],c11=pal32[i11];
    r=k00*((c00>>16)&255)+k10*((c10>>16)&255)+k01*((c01>>16)&255)+k11*((c11>>16)&255);
    g=k00*((c00>>8)&255)+k10*((c10>>8)&255)+k01*((c01>>8)&255)+k11*((c11>>8)&255);
    b=k00*(c00&255)+k10*(c10&255)+k01*(c01&255)+k11*(c11&255);
    if(type==3)ApplyShade(w0*t->sh[0]+w1*t->sh[1]+w2*t->sh[2],r,g,b);
   }

   if(t->gh)a*=ghost_a;
   uint32_t old=d[x];
   if(layer)
   {
    //premultiplied "over": out = src*a + dst*(1-a)
    float ia=1.0f-a;
    float oa=(float)(old>>24),orr=(float)((old>>16)&255),og=(float)((old>>8)&255),ob=(float)(old&255);
    int A=(int)(255.0f*a+oa*ia+0.5f),R=(int)(r*a+orr*ia+0.5f),G=(int)(g*a+og*ia+0.5f),B=(int)(b*a+ob*ia+0.5f);
    if(A>255)A=255;if(R>255)R=255;if(G>255)G=255;if(B>255)B=255;
    if(R<0)R=0;if(G<0)G=0;if(B<0)B=0;
    d[x]=((uint32_t)A<<24)|((uint32_t)R<<16)|((uint32_t)G<<8)|(uint32_t)B;
    continue;
   }
   float orr=(float)((old>>16)&255),og=(float)((old>>8)&255),ob=(float)(old&255);
   int R=(int)(orr+(r-orr)*a+0.5f),G=(int)(og+(g-og)*a+0.5f),B=(int)(ob+(b-ob)*a+0.5f);
   if(R>255)R=255;if(G>255)G=255;if(B>255)B=255;
   if(R<0)R=0;if(G<0)G=0;if(B<0)B=0;
   d[x]=0xFF000000u|((uint32_t)R<<16)|((uint32_t)G<<8)|(uint32_t)B;
  }
 }
}

void HR_CompositeLayer(uint32_t *dst,int dst_stride,const uint32_t *layer,int layer_stride,int ss,int x0,int y0,int x1,int y1)
{
 const int n=ss*ss;
 for(int y=y0;y<y1;y++)
 {
  uint32_t *d=dst+(size_t)y*dst_stride;
  for(int x=x0;x<x1;x++)
  {
   unsigned sa=0,sr=0,sg=0,sb=0;
   for(int j=0;j<ss;j++)
   {
    const uint32_t *l=layer+(size_t)(y*ss+j)*layer_stride+x*ss;
    for(int i=0;i<ss;i++)
    {
     uint32_t p=l[i];
     sa+=p>>24;sr+=(p>>16)&255;sg+=(p>>8)&255;sb+=p&255;
    }
   }
   if(!sa)continue;
   unsigned a=sa/n;                    //0..255 coverage
   uint32_t old=d[x];
   unsigned ia=255-a;
   unsigned R=sr/n+((((old>>16)&255)*ia+127)/255);
   unsigned G=sg/n+((((old>>8)&255)*ia+127)/255);
   unsigned B=sb/n+(((old&255)*ia+127)/255);
   if(R>255)R=255;if(G>255)G=255;if(B>255)B=255;
   d[x]=0xFF000000u|(R<<16)|(G<<8)|B;
  }
 }
}
