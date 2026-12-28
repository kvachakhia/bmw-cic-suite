#include "n57/place.h"
#include <stdio.h>
#include <string.h>
/* The text of a string Parcel: UTF-16 after a type and perhaps a length, which are never one of these characters. */
static int text_of(const unsigned char *b,unsigned size,char out[40])
{
 unsigned high,i,n=0;
 for(high=0;high<2 && !n;high++)for(i=0;i+1<size;i+=2){
  unsigned char c=b[i+1-high];
  if(b[i+high] || !((c>='0' && c<='9') || c==',' || c=='.' || c=='-')){if(n)break;continue;}
  if(n==39)return -1;
  out[n++]=(char)c;
 }
 out[n]=0;return n?0:-1;
}
static int whole(const char **s,uint32_t *out)
{
 const char *p=*s;int minus=*p=='-';unsigned long long v=0;unsigned digits=0;
 if(minus)p++;
 for(;*p>='0' && *p<='9';p++){v=v*10u+(unsigned)(*p-'0');if(++digits>10)return -1;}
 if(!digits || v>(minus?0x80000000ull:0xffffffffull))return -1;
 *out=minus?0u-(uint32_t)v:(uint32_t)v;*s=p;return 0;
}
int n57_place_position(const unsigned char *b,unsigned size,int32_t *lat,int32_t *lon)
{
 char text[40];const char *s=text;uint32_t a,o;
 if(text_of(b,size,text) || whole(&s,&a) || *s++!=',' || whole(&s,&o) || *s)return -1;
 *lat=(int32_t)a;*lon=(int32_t)o;
 if((!a && !o) || *lat>0x40000000 || *lat<-0x40000000)return -1; /* 0,0 = no position since the start; 90 degrees */
 return 0;
}
int n57_place_speed(const unsigned char *b,unsigned size,double *kmh)
{
 char text[40];double v;int used=0;
 if(!text_of(b,size,text)){if(sscanf(text,"%lf%n",&v,&used)!=1 || text[used])return -1;}
 else if(size==6)v=(double)((unsigned long)b[2]<<24|(unsigned long)b[3]<<16|(unsigned long)b[4]<<8|b[5]); /* as mmi.language */
 else if(size==8 && !b[0] && !b[1] && !b[2] && b[3]==0xe7)  /* id E7 on an F30: 0.1 km/h (above 400 while driving at 40+) */
  v=(double)((unsigned long)b[4]<<24|(unsigned long)b[5]<<16|(unsigned long)b[6]<<8|b[7])/10.0;
 else return -1;
 if(!(v>=0 && v<=400))return -1;
 *kmh=v;return 0;
}
/* No libm on the CIC side: cosine by series (|x| < 1.3 rad, latitudes to 75 degrees) and Newton's root. */
static double cos_small(double x){double x2=x*x;return 1.0-x2/2.0+x2*x2/24.0-x2*x2*x2/720.0+x2*x2*x2*x2/40320.0;}
static double root(double v){double r=v>1.0?v:1.0;int i;if(v<=0)return 0;for(i=0;i<40;i++)r=0.5*(r+v/r);return r;}
int n57_place_gps_speed(N57Gps *g,int32_t lat,int32_t lon,uint32_t now,double *kmh)
{
 const double deg=360.0/4294967296.0,rad=3.14159265358979/180.0,earth=6371000.0;
 double dlat,dlon,mid,metres,v;uint32_t dt;
 if(!g->have || (uint32_t)(now-g->at)>5000u){g->lat=lat;g->lon=lon;g->at=now;g->have=1;g->moving=0;g->have_v=0;return 0;}
 dt=now-g->at;
 if(dt<450u)return 0;                                   /* two fixes too close together say nothing */
 mid=((double)lat+(double)g->lat)*0.5*deg*rad;
 dlat=((double)lat-(double)g->lat)*deg*rad;dlon=((double)lon-(double)g->lon)*deg*rad*cos_small(mid);
 metres=earth*root(dlat*dlat+dlon*dlon);
 v=metres/(double)dt*3600.0;
 g->lat=lat;g->lon=lon;g->at=now;
 if(v>300.0){g->moving=0;g->have_v=0;return 0;}         /* a jump of the fix, not speed */
 { /* acceleration: change of the velocity vector between two fixes, along and across the travel */
  double s=(double)dt/1000.0,vx=earth*dlon/s,vy=earth*dlat/s;
  if(g->have_v){
   double ax=(vx-g->vx)/s,ay=(vy-g->vy)/s,mx=(vx+g->vx)*0.5,my=(vy+g->vy)*0.5,len=root(mx*mx+my*my);
   if(len>3.0){                                         /* above about 10 km/h the direction is known */
    double along=(ax*mx+ay*my)/len/9.81,left=(mx*ay-my*ax)/len/9.81;
    if(along<2.0 && along>-2.0 && left<2.0 && left>-2.0){
     g->g_long=g->g_new?g->g_long*0.4+along*0.6:along;g->g_lat=g->g_new?g->g_lat*0.4+left*0.6:left;
    }
   }else g->g_long=g->g_lat=0.0;
   g->g_new=1;
  }
  g->vx=vx;g->vy=vy;g->have_v=1;
 }
 /* No averaging: the distance between two fixes already gives the speed of half an interval ago,
    so the change since the previous interval is carried on for that half (it reacts as fast as the GPS). */
 { double ahead=g->moving?v+(v-g->raw)*0.5:v; g->raw=v; g->kmh=ahead<0.0?0.0:ahead; }
 g->moving=1;
 if(g->kmh<2.0)g->kmh=0.0;                              /* GPS noise when parked */
 *kmh=g->kmh;return 1;
}
int n57_place_read(N57Model *m,const char *packet,uint32_t now)
{
 long lat,lon;double v;int used=0;
 if(sscanf(packet,"N57/1 POS %ld %ld %n",&lat,&lon,&used)==2 && used && !packet[used]){
  m->place.lat=(double)lat*360.0/4294967296.0;m->place.lon=(double)lon*360.0/4294967296.0;
  m->place.stamp=now;m->place.known=1;return 1;
 }
 used=0;
 if(sscanf(packet,"N57/1 SPEED %lf %n",&v,&used)==1 && used && !packet[used]){
  m->place.speed=v;m->place.speed_stamp=now;m->place.speed_known=1;return 1;
 }
 return 0;
}

/* Time when the speed passed limit, between the previous sample (v0 at t0) and this one (v1 at t1). */
static double crossing(double v0,uint32_t t0,double v1,uint32_t t1,double limit)
{
 double f=v1>v0?(limit-v0)/(v1-v0):1.0;
 if(f<0)f=0;
 if(f>1)f=1;
 return (double)t0+f*(double)(uint32_t)(t1-t0);
}
void n57_sprint(N57Model *m,double kmh,uint32_t now)
{
 N57Sprint *s=&m->sprint;
 double v0=s->v;uint32_t t0=s->last;int first=!s->last;
 s->v=kmh;s->last=now?now:1u;
 if(first)return;
 if(kmh<0.5){s->state=1;return;}                                   /* stopped: ready for a run */
 if(s->state==1){                                                  /* moving off: the clock starts at 0.5 km/h */
  s->state=2;s->t0=crossing(v0,t0,kmh,now,0.5);s->peak=kmh;s->at60=s->run100=s->run200=0;s->start=now;
 }
 if(s->state!=2)return;
 if(kmh>s->peak)s->peak=kmh;
 if(!s->at60 && kmh>=60.0 && v0<60.0)s->at60=(crossing(v0,t0,kmh,now,60.0)-s->t0)/1000.0;
 if(!s->run100 && kmh>=100.0 && v0<100.0){
  double at=crossing(v0,t0,kmh,now,100.0);
  s->run100=(at-s->t0)/1000.0;s->start=(uint32_t)at;              /* start: from here 100-200 */
  if(!s->best100 || s->run100<s->best100)s->best100=s->run100;
 }
 if(s->run100 && !s->run200 && kmh>=200.0 && v0<200.0){
  s->run200=(crossing(v0,t0,kmh,now,200.0)-(double)s->start)/1000.0;
  if(!s->best200 || s->run200<s->best200)s->best200=s->run200;
  s->state=0;
 }
 if(kmh<s->peak-5.0 || (uint32_t)(now-(uint32_t)s->t0)>60000u)s->state=0; /* lifted or too long: the run ends */
}
