#include "n57/ui.h"
#include <stdio.h>
#include <string.h>
#include "text.h"
/* Montserrat Medium with Latin-1 accents and Cyrillic: the built-in fonts of LVGL have ASCII only. */
#include "fonts/n57_font_14.c"
#include "fonts/n57_font_20.c"
#include "fonts/n57_font_28.c"
#include "fonts/n57_font_40.c"
#include "fonts/n57_font_48.c"
/* The renderer owns one LVGL display on its UI thread. */
static unsigned spanish;
#ifdef N57_PRODUCTION
#define SOURCE_LABEL(model,live) (live)
#else
#define SOURCE_LABEL(model,live) ((model)->demo?"DEMO":(live))
#endif
/* Factory CIC look: blue-black background, white figures and scales, BMW orange needles,
   red only at the limit. Flat fills only: gradients are recomputed for every repainted
   line on the CIC CPU. */
#define BG 0x03060a
#define BG2 0x0b1119
#define PANEL 0x0c121a
#define PANEL2 0x070b10
#define EDGE 0x1e2a38
#define LINE 0x445468
#define HOT 0xff6b1a      /* BMW orange: needles, power, selection line */
#define SEG_OFF 0x16202b
#define TEXT 0xf1f4f8
#define MUTED 0x8797ab
#define AMBER 0xf5a623
#define CYAN 0x4a9fe0     /* CIC blue: air and boost */
#define GREEN 0x9fb0c3    /* steel: neutral values */
#define RED 0xe5402a
#define SELECT 0x14243a   /* CIC blue-grey highlight */
#define ZONE 0x3a4a5e     /* dial arc outside the limits */
#define LIT 0xd5dde6      /* shift lights: white, orange, red */
#define MID 0xff8c1a
#define M_LIGHT 0x81c4ff  /* M stripes */
#define M_DARK 0x16588e
#define M_RED 0xe7222e
static const char *pages[]={"Conduccion","Motor","DPF","Graficas","Ajustes"};
/* Petrol engines have no particulate filter: the DPF slot shows mixture, ignition and boost control. */
static const char *page_name(const N57Model *m,unsigned i)
{return i==N57_DPF && !(m->available&N57_FILTER_MASK)?"Gasolina":pages[i];}
static void boost_ticks(lv_event_t *event)
{
 lv_obj_draw_part_dsc_t *d=lv_event_get_draw_part_dsc(event);
 if(d && d->type==LV_METER_DRAW_PART_TICK && d->text){
  double value=(double)d->value/100.0;
  /* LVGL 8.3 meter owns a 16-byte local label buffer. */
  snprintf(d->text,16,"%.1f",value);
 }
}
static lv_obj_t *label(lv_obj_t *p,const char *s,int x,int y,int w,const lv_font_t *font,unsigned color)
{
 char text[192];lv_obj_t *o=lv_label_create(p);lv_label_set_text(o,display_text(s,spanish,text,sizeof text));lv_obj_set_pos(o,x,y);
 lv_obj_set_width(o,w);lv_label_set_long_mode(o,LV_LABEL_LONG_CLIP);
 lv_obj_set_style_text_font(o,font,0);lv_obj_set_style_text_color(o,lv_color_hex(color),0);return o;
}
static lv_obj_t *panel(lv_obj_t *p,int x,int y,int w,int h)
{
 lv_obj_t *o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
 lv_obj_set_style_bg_color(o,lv_color_hex(PANEL),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
 lv_obj_set_style_border_color(o,lv_color_hex(EDGE),0);lv_obj_set_style_border_width(o,1,0);
 lv_obj_set_style_radius(o,2,0);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);return o;
}
static lv_obj_t *bar(lv_obj_t *p,int x,int y,int w,int h,unsigned color)
{
 lv_obj_t *o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
 lv_obj_set_style_bg_color(o,lv_color_hex(color),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
 lv_obj_set_style_radius(o,h<w?h/2:w/2,0);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_CLICKABLE);return o;
}
/* Captions in capitals, after translation (labels stay in sync with display_text). */
static lv_obj_t *caps(lv_obj_t *o)
{
 char t[128];const char *s=lv_label_get_text(o);size_t i;
 for(i=0;s[i] && i<sizeof t-1;i++){
  unsigned char c=(unsigned char)s[i],d=(unsigned char)s[i+1];
  if(c==0xd0 && d>=0xb0 && d<=0xbf && i+1<sizeof t-1){t[i]=(char)0xd0;t[i+1]=(char)(d-0x20);i++;}      /* а-п */
  else if(c==0xd1 && d>=0x80 && d<=0x8f && i+1<sizeof t-1){t[i]=(char)0xd0;t[i+1]=(char)(d+0x20);i++;} /* р-я */
  else if(c==0xd1 && d==0x91 && i+1<sizeof t-1){t[i]=(char)0xd0;t[i+1]=(char)0x81;i++;}                /* ё */
  else t[i]=(char)(c>='a' && c<='z'?c-32:c);
 }
 t[i]=0;
 lv_label_set_text(o,t);lv_obj_set_style_text_letter_space(o,1,0);return o;
}
static unsigned accent(unsigned id)
{
 if(id==N57_POWER || id==N57_TORQUE || id==N57_RPM)return HOT;
 if(id==N57_COOLANT || id==N57_OIL || id==N57_IAT || id==N57_EGT || id==N57_EGT_DPF)return LIT; /* red is for limits only */
 if(id==N57_BOOST || id==N57_MAP || id==N57_BOOST_TARGET || id==N57_MAF || id==N57_WASTEGATE || id==N57_FUEL_LOW)return CYAN;
 if(id==N57_IGNITION || id==N57_THROTTLE)return AMBER;
 return GREEN;
}
static void card(N57Ui *u,unsigned id,int x,int y,int w,int h)
{
 lv_obj_t *p=panel(u->screen,x,y,w,h);
 bar(p,0,0,w,3,accent(id));lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);
 caps(label(p,n57_definition[id].name,14,11,w-28,&n57_font_14,MUTED));
 u->values[id]=label(p,"--",14,h<90?29:(h>130?h/2-12:38),w-30,
                      h<90?&n57_font_28:&n57_font_40,TEXT);
 u->value_fonts[id]=h<90?&n57_font_28:&n57_font_40;
}

static void meter(N57Ui *u,const N57Model *m,unsigned index,unsigned signal,int x,int y,int size);
/* Level bar under a value: 0..1000 of [min,max]; colour zones for RPM. */
static void level(N57Ui *u,lv_obj_t *p,unsigned id,int x,int y,int w,int h,float min,float max)
{
 lv_obj_t *b;
 if(id==N57_RPM){
  /* Shift lights: green, yellow, red segments; only changed segments repaint. */
  unsigned k,n=sizeof u->seg/sizeof *u->seg;int sw=(w-(int)(n-1)*4)/(int)n;
  for(k=0;k<n;k++){
   lv_obj_t *o=lv_obj_create(p);lv_obj_remove_style_all(o);
   lv_obj_set_pos(o,x+(int)k*(sw+4),y-h/2);lv_obj_set_size(o,sw,h*2);
   lv_obj_set_style_bg_color(o,lv_color_hex(SEG_OFF),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
   lv_obj_set_style_radius(o,2,0);u->seg[k]=o;
  }
  u->seg_count=n;u->seg_lit=0;u->bar_min[id]=min;u->bar_max[id]=max;return;
 }
 b=lv_bar_create(p);lv_obj_set_pos(b,x,y);lv_obj_set_size(b,w,h);
 lv_obj_set_style_bg_color(b,lv_color_hex(SEG_OFF),LV_PART_MAIN);lv_obj_set_style_bg_opa(b,LV_OPA_COVER,LV_PART_MAIN);
 lv_obj_set_style_radius(b,1,LV_PART_MAIN);lv_obj_set_style_radius(b,1,LV_PART_INDICATOR);
 lv_obj_set_style_bg_opa(b,LV_OPA_COVER,LV_PART_INDICATOR);
 lv_obj_set_style_bg_color(b,lv_color_hex(accent(id)),LV_PART_INDICATOR);
 if(id==N57_RPM || id==N57_BOOST){
  if(id==N57_BOOST)lv_obj_set_style_bg_color(b,lv_color_hex(CYAN),LV_PART_INDICATOR);
 }
 lv_bar_set_range(b,0,1000);lv_bar_set_value(b,0,LV_ANIM_OFF);
 u->bars[id]=b;u->bar_min[id]=min;u->bar_max[id]=max;
}
static float rpm_max(const N57Model *m){return !strncmp(m->identity,"DME / ",6)?7500.0f:5000.0f;}
static void bar_card(N57Ui *u,const N57Model *m,unsigned id,int x,int y,int w,int h)
{
 lv_obj_t *p=panel(u->screen,x,y,w,h);int bh=h>120?16:10;
 const lv_font_t *f=h>150?&n57_font_48:(h>100?&n57_font_40:&n57_font_28);
 bar(p,0,0,w,3,accent(id));lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);
 caps(label(p,n57_definition[id].name,16,11,w-30,&n57_font_14,MUTED));
 u->values[id]=label(p,"--",16,(h-bh-18-f->line_height)/2+16,w-30,f,TEXT);u->value_fonts[id]=f;
 level(u,p,id,16,h-bh-14,w-32,bh,id==N57_RPM?0.0f:(id==N57_BOOST?0.0f:(float)n57_definition[id].min),
       id==N57_RPM?rpm_max(m):(id==N57_BOOST?2.5f:id==N57_POWER?(m->units_cv?300.0f:220.0f):
       id==N57_TORQUE?(float)(n57_definition[id].max*0.8):id==N57_OIL || id==N57_COOLANT?130.0f:(float)n57_definition[id].max));
 if(id==N57_OIL || id==N57_COOLANT)u->bar_min[id]=40.0f;
}
/* Dial scales. Boost is drawn in hundredths of a bar: LVGL meters are integer. */
typedef struct {int min,max,edge[2];unsigned zone[3];float scale;} Dial;
static void dial_scale(const N57Model *m,unsigned id,Dial *d)
{
 static const Dial boost={0,300,{180,255},{ZONE,ZONE,RED},100.0f};
 static const Dial temperature={40,140,{70,120},{CYAN,ZONE,RED},1.0f};
 if(id==N57_RPM){
  d->min=0;d->max=!strncmp(m->identity,"DME / ",6)?10000:6000;
  d->edge[0]=d->max*60/100;d->edge[1]=d->max*85/100;
  d->zone[0]=ZONE;d->zone[1]=ZONE;d->zone[2]=RED;d->scale=1.0f;
 }else *d=id==N57_BOOST?boost:temperature;
}
static void drive_bars(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count,int top,int bottom)
{
 int gap=10,left=24,span=u->width-48;unsigned i,rows=(count+1)/2;
 int cw=(span-gap)/2,ch=(bottom-top-((int)rows-1)*gap)/(int)rows;
 for(i=0;i<count;i++) /* an odd last bar takes the whole row */
  bar_card(u,m,ids[i],left+(int)(i%2)*(cw+gap),top+(int)(i/2)*(ch+gap),i%2==0 && i+1==count?span:cw,ch);
}
static void drive_gauges(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count,int top,int bottom)
{
 static const unsigned dials[]={N57_RPM,N57_BOOST,N57_COOLANT,N57_OIL};
 unsigned dial[2],cards[N57_DRIVE_SLOTS],nd=0,nc=0,i,j;int w=u->width,size,under;
 for(i=0;i<4 && nd<2;i++)for(j=0;j<count;j++)if(ids[j]==dials[i]){dial[nd++]=dials[i];break;}
 if(!nd){drive_bars(u,m,ids,count,top,bottom);return;}
 for(j=0;j<count;j++)if(ids[j]!=dial[0] && (nd<2 || ids[j]!=dial[1]))cards[nc++]=ids[j];
 under=nd==2 && nc>2; /* cards below the dials, once the column on the right is full */
 size=bottom-top-(under?86:14);if(size>w*34/100)size=w*34/100;
 if(!nc){
  for(i=0;i<nd;i++)meter(u,m,i,dial[i],w*(int)(2*i+1)/(int)(2*nd)-size/2,top,size);
  return;
 }
 for(i=0;i<nd;i++)meter(u,m,i,dial[i],w*(i?38:4)/100,top,size);
 if(nd==2){
  int half=(bottom-top)/2;
  if(nc==1)card(u,cards[0],w*73/100,top,w*24/100,bottom-top-14);
  else for(i=0;i<2;i++)card(u,cards[i],w*73/100,top+(int)i*half,w*24/100,(bottom-top-14)/2);
  if(nc==3)card(u,cards[2],w*4/100,bottom-72,w*64/100,68);
  else if(nc>3)for(i=2;i<4;i++)card(u,cards[i],w*(i==2?4:38)/100,bottom-72,w*30/100,68);
 }else{ /* one dial: the cards share the rest of the screen */
  unsigned cols=nc>2?2u:1u,rows=(nc+cols-1)/cols;int x=w*40/100,cw=w*57/100/(int)cols,ch=(bottom-top-4)/(int)rows;
  for(i=0;i<nc;i++)card(u,cards[i],x+(int)(i%cols)*cw,top+(int)(i/cols)*ch,
                        cols==2 && i%2==0 && i+1==nc?2*cw-10:cw-10,ch-10);
 }
}
/* Progress ring of the M Performance layout: 270 degrees, no needle; red only near the limit. */
static lv_obj_t *ring(N57Ui *u,unsigned slot,unsigned id,int x,int y,int size,int width,float min,float max,float limit)
{
 lv_obj_t *o=lv_arc_create(u->screen),*r;
 lv_obj_set_pos(o,x,y);lv_obj_set_size(o,size,size);
 lv_obj_remove_style(o,NULL,LV_PART_KNOB);lv_obj_clear_flag(o,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
 lv_arc_set_bg_angles(o,135,45);lv_arc_set_range(o,0,1000);lv_arc_set_value(o,0);
 lv_obj_set_style_pad_all(o,0,0);
 lv_obj_set_style_arc_width(o,width,LV_PART_MAIN);lv_obj_set_style_arc_color(o,lv_color_hex(SEG_OFF),LV_PART_MAIN);
 lv_obj_set_style_arc_width(o,width,LV_PART_INDICATOR);lv_obj_set_style_arc_color(o,lv_color_hex(M_LIGHT),LV_PART_INDICATOR);
 lv_obj_set_style_arc_rounded(o,0,LV_PART_MAIN);lv_obj_set_style_arc_rounded(o,0,LV_PART_INDICATOR);
 /* the limit: a thin red band on the outer edge, drawn once */
 r=lv_arc_create(o);lv_obj_remove_style_all(r);lv_obj_set_pos(r,0,0);lv_obj_set_size(r,size,size);
 lv_obj_remove_style(r,NULL,LV_PART_KNOB);lv_obj_clear_flag(r,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
 lv_arc_set_bg_angles(r,(uint16_t)(135+(int)(270.0f*(limit-min)/(max-min))),45);
 lv_obj_set_style_arc_width(r,width/4>3?width/4:3,LV_PART_MAIN);lv_obj_set_style_arc_color(r,lv_color_hex(M_RED),LV_PART_MAIN);
 lv_obj_set_style_arc_opa(r,LV_OPA_COVER,LV_PART_MAIN);lv_obj_set_style_arc_width(r,0,LV_PART_INDICATOR);
 u->ring[slot]=o;u->ring_id[slot]=id;u->ring_min[slot]=min;u->ring_max[slot]=max;u->ring_limit[slot]=limit;u->ring_pos[slot]=-1;
 return o;
}
/* M Performance: M stripes, a large rev ring in the middle, boost on the left,
   speed (from the CIC) and the temperatures the engine gives on the right. */
static void drive_m(N57Ui *u,const N57Model *m,int top,int bottom)
{
 static const unsigned temps[]={N57_OIL,N57_COOLANT,N57_IAT};
 static const unsigned stripe[]={M_LIGHT,M_DARK,M_RED};
 int w=u->width,hh=bottom-top,big,small,x,y,cw,ch,sh,i,n=0;unsigned shown[3],slot=0;lv_obj_t *p,*o,*l;
 for(i=0;i<3;i++){lv_obj_t *s=bar(u->screen,w*i/3,0,w*(i+1)/3-w*i/3,5,stripe[i]);lv_obj_set_style_radius(s,0,0);}
 top+=4;hh-=4;
 big=hh-12;if(big>w*36/100)big=w*36/100;
 small=big*60/100;
 if(m->available&N57_BIT(N57_RPM)){
  float max=rpm_max(m);
  x=(w-big)/2;y=top+(hh-big)/2;
  o=ring(u,slot++,N57_RPM,x,y,big,26,0.0f,max,max*0.85f);
  for(i=0;i<3;i++){lv_obj_t *s=bar(o,big/2-54+i*36,big/2+58,34,4,stripe[i]);lv_obj_set_style_radius(s,0,0);}
  u->values[N57_RPM]=label(u->screen,"--",x+20,y+big/2-40,big-40,&n57_font_48,TEXT);
  u->value_fonts[N57_RPM]=&n57_font_48;lv_obj_set_style_text_align(u->values[N57_RPM],LV_TEXT_ALIGN_CENTER,0);
  l=caps(label(u->screen,"Revoluciones",x+20,y+big/2+20,big-40,&n57_font_14,MUTED));
  lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);
 }
 if(m->available&N57_BIT(N57_BOOST)){
  x=w*3/100;y=top+(hh-small)/2;
  ring(u,slot++,N57_BOOST,x,y,small,16,0.0f,2.0f,1.6f);
  u->values[N57_BOOST]=label(u->screen,"--",x+12,y+small/2-22,small-24,&n57_font_40,TEXT);
  u->value_fonts[N57_BOOST]=&n57_font_40;lv_obj_set_style_text_align(u->values[N57_BOOST],LV_TEXT_ALIGN_CENTER,0);
  l=caps(label(u->screen,"TURBO / BAR",x+12,y+small/2+24,small-24,&n57_font_14,MUTED));
  lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);
 }
 x=(w+big)/2+18;cw=w-24-x;
 sh=hh*40/100;
 p=panel(u->screen,x,top+4,cw,sh);
 for(i=0;i<3;i++){lv_obj_t *s=bar(p,cw*i/3,0,cw*(i+1)/3-cw*i/3,3,stripe[i]);lv_obj_set_style_radius(s,0,0);}
 caps(label(p,"Velocidad",14,11,cw-28,&n57_font_14,MUTED));
 u->speed=label(p,"--",14,sh/2-22,cw-90,&n57_font_48,TEXT);u->speed_font=&n57_font_48;
 label(p,n57_russian?"км/ч":"km/h",cw-76,sh/2+2,64,&n57_font_20,MUTED);
 for(i=0;i<3;i++)if(m->available&N57_BIT(temps[i]))shown[n++]=temps[i];
 if(!n)return;
 ch=(hh-sh-8-(n-1)*8)/n;
 for(i=0;i<n;i++){card(u,shown[i],x,top+sh+12+i*(ch+8),cw,ch);lv_obj_set_style_bg_color(lv_obj_get_child(lv_obj_get_child(u->screen,-1),0),lv_color_hex(M_LIGHT),0);}
}
/* Overview: the look of the NBT dashboards. Values with thin segmented bars on the left,
   a car seen from above with four values around it on the right. */
static lv_obj_t *seg_bar(N57Ui *u,lv_obj_t *p,unsigned id,int x,int y,int w,int h,float min,float max,unsigned segs)
{
 lv_obj_t *b=lv_bar_create(p);unsigned k;
 lv_obj_set_pos(b,x,y);lv_obj_set_size(b,w,h);
 lv_obj_set_style_bg_color(b,lv_color_hex(0x1c2a3d),LV_PART_MAIN);lv_obj_set_style_bg_opa(b,LV_OPA_COVER,LV_PART_MAIN);
 lv_obj_set_style_bg_color(b,lv_color_hex(0x2f7de1),LV_PART_INDICATOR);lv_obj_set_style_bg_opa(b,LV_OPA_COVER,LV_PART_INDICATOR);
 lv_obj_set_style_radius(b,0,LV_PART_MAIN);lv_obj_set_style_radius(b,0,LV_PART_INDICATOR);
 lv_bar_set_range(b,0,1000);lv_bar_set_value(b,0,LV_ANIM_OFF);
 for(k=1;k<segs;k++){lv_obj_t *g=bar(b,w*(int)k/(int)segs-1,0,2,h,PANEL);lv_obj_set_style_radius(g,0,0);} /* gaps: segments */
 u->bars[id]=b;u->bar_min[id]=min;u->bar_max[id]=max;return b;
}
static void ov_value(N57Ui *u,const N57Model *m,lv_obj_t *p,unsigned id,const char *name,int x,int y,int w,const lv_font_t *f)
{
 caps(label(p,name?name:n57_definition[id].name,x,y,w,&n57_font_14,MUTED));
 if(m->available&N57_BIT(id)){u->values[id]=label(p,"--",x,y+20,w,f,TEXT);u->value_fonts[id]=f;}
 else label(p,"--",x,y+20,w,f,MUTED);
}
static const char *in_language(const N57Model *m,const char *es,const char *en,const char *ru){return m->spanish?es:n57_russian?ru:en;}
static void drive_overview(N57Ui *u,const N57Model *m,int top,int bottom)
{
 static const unsigned temps[]={N57_OIL,N57_COOLANT,N57_IAT};
 int w=u->width,hh=bottom-top,lw=w*64/100,rw=w-32-lw-10,x0=16,rx=x0+lw+10,i,cw,rowh;
 lv_obj_t *l=panel(u->screen,x0,top,lw,hh),*r=panel(u->screen,rx,top,rw,hh),*o;
 char t[16];float rmax=rpm_max(m);
 /* top row: boost and revs, each with a segmented bar and its scale */
 rowh=hh*42/100;cw=lw/2;
 ov_value(u,m,l,N57_BOOST,NULL,20,14,cw-40,&n57_font_48);
 if(m->available&N57_BIT(N57_BOOST)){
  seg_bar(u,l,N57_BOOST,20,rowh-56,cw-40,14,0.0f,2.0f,20);
  for(i=0;i<=4;i++){snprintf(t,sizeof t,i%2?"%.1f":"%.0f",i*0.5);label(l,t,20+(cw-40)*i/4-(i?14:0),rowh-36,40,&n57_font_14,MUTED);}
 }
 ov_value(u,m,l,N57_RPM,NULL,cw+20,14,cw-40,&n57_font_48);
 if(m->available&N57_BIT(N57_RPM)){
  seg_bar(u,l,N57_RPM,cw+20,rowh-56,cw-40,14,0.0f,rmax,24);
  for(i=0;i*2000<=(int)rmax;i++){snprintf(t,sizeof t,i?"%dk":"0",i*2);label(l,t,cw+20+(int)((float)(cw-40)*(float)(i*2000)/rmax)-(i?10:0),rowh-36,40,&n57_font_14,MUTED);}
 }
 o=bar(l,cw,14,1,rowh-28,EDGE);lv_obj_set_style_radius(o,0,0);        /* dividers */
 o=bar(l,14,rowh,lw-28,1,EDGE);lv_obj_set_style_radius(o,0,0);
 /* bottom row: temperatures and speed, each with a short bar */
 cw=lw/4;
 for(i=0;i<4;i++){
  int x=i*cw+18,by=rowh+(hh-rowh-98)/2;        /* the row's values in the middle of its height */
  if(i<3){
   ov_value(u,m,l,temps[i],NULL,x,by,cw-30,&n57_font_40);
   if(m->available&N57_BIT(temps[i]))seg_bar(u,l,temps[i],x,by+20+58,(cw-30)*60/100,6,temps[i]==N57_IAT?-20.0f:40.0f,temps[i]==N57_IAT?60.0f:130.0f,1);
  }else{
   caps(label(l,"Velocidad",x,by,cw-30,&n57_font_14,MUTED));
   u->speed=label(l,"--",x,by+20,cw-30,&n57_font_40,TEXT);u->speed_font=&n57_font_40;
   label(l,n57_russian?"км/ч":"km/h",x,by+20+58,cw-30,&n57_font_14,MUTED);
  }
  if(i){o=bar(l,i*cw,rowh+14,1,hh-rowh-28,EDGE);lv_obj_set_style_radius(o,0,0);}
 }
 /* right: the car from above with the four tyres (pressure, temperature) around it */
 {
  static const char *const corner[]={"FL","FR","RL","RR"};
  int ch=hh-60,cwid=ch*45/100,cx,cy=34,k;lv_obj_t *car,*glass;const lv_font_t *vf;
  if(cwid>rw*30/100)cwid=rw*30/100;              /* narrow screens: room for the values beside it */
  cx=(rw-cwid)/2;vf=cx-28>110?&n57_font_28:&n57_font_20;
  caps(label(r,in_language(m,"Neumaticos","Tyres","Шины"),16,10,rw-32,&n57_font_14,MUTED));
  for(k=0;k<4;k++){ /* wheels first: the body covers their inner half */
   o=lv_obj_create(r);lv_obj_remove_style_all(o);
   lv_obj_set_pos(o,cx+(k%2?cwid-8:-6),cy+(k<2?ch*16/100:ch*70/100));lv_obj_set_size(o,14,ch*14/100);
   lv_obj_set_style_bg_color(o,lv_color_hex(0x2f7de1),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);lv_obj_set_style_radius(o,4,0);
  }
  car=lv_obj_create(r);lv_obj_remove_style_all(car);lv_obj_set_pos(car,cx,cy);lv_obj_set_size(car,cwid,ch);
  lv_obj_set_style_bg_color(car,lv_color_hex(0x16202e),0);lv_obj_set_style_bg_opa(car,LV_OPA_COVER,0);
  lv_obj_set_style_border_color(car,lv_color_hex(0x81c4ff),0);lv_obj_set_style_border_width(car,2,0);
  lv_obj_set_style_radius(car,cwid/3,0);lv_obj_clear_flag(car,LV_OBJ_FLAG_SCROLLABLE);
  glass=lv_obj_create(car);lv_obj_remove_style_all(glass);lv_obj_set_pos(glass,cwid*15/100,ch*30/100);lv_obj_set_size(glass,cwid*70/100-4,ch*38/100);
  lv_obj_set_style_bg_color(glass,lv_color_hex(0x0b1119),0);lv_obj_set_style_bg_opa(glass,LV_OPA_COVER,0);
  lv_obj_set_style_border_color(glass,lv_color_hex(0x3a5a80),0);lv_obj_set_style_border_width(glass,1,0);lv_obj_set_style_radius(glass,8,0);
  label(car,"FRONT",0,ch*8/100,cwid-4,&n57_font_14,MUTED);lv_obj_set_style_text_align(lv_obj_get_child(car,-1),LV_TEXT_ALIGN_CENTER,0);
  for(k=0;k<4;k++){ /* turn signal lamps at the corners: amber while that side flashes */
   int lw=cwid*22/100,lh=10;
   o=lv_obj_create(car);lv_obj_remove_style_all(o);lv_obj_set_size(o,lw,lh);
   lv_obj_set_pos(o,k%2?cwid-lw-8:6,k<2?6:ch-lh-8);
   lv_obj_set_style_radius(o,4,0);lv_obj_set_style_bg_color(o,lv_color_hex(0x2a3442),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
   u->lamp[k]=o;u->lamp_on[k]=0;
  }
  u->tyre_font=vf;u->tyre_shown=0xffffffffu;
  for(k=0;k<4;k++){ /* tyre values: filled in once the tyre pressure unit is read */
   int tx=k%2?cx+cwid+14:16,ty=cy+(k<2?ch*14/100:ch*68/100),tw=k%2?rw-cx-cwid-24:cx-28;
   caps(label(r,corner[k],tx,ty,tw,&n57_font_14,MUTED));
   u->tyre_p[k]=label(r,"-- bar",tx,ty+20,tw,vf,MUTED);
   u->tyre_t[k]=label(r,"-- C",tx,ty+20+vf->line_height+2,tw,&n57_font_14,MUTED);
  }
 }
}

/* Health and Temperatures: an arc of ticks lit with a blue gradient up to the value,
   the target (when the engine gives one) as a red tick, the figure in the middle. */
#define TG_DARK 0x1f5fb8
#define TG_LIGHT 0x9fe2ff
static void scaled_ticks(lv_event_t *event)
{
 lv_obj_draw_part_dsc_t *d=lv_event_get_draw_part_dsc(event);
 float sc=*(const float *)lv_event_get_user_data(event);
 if(d && d->type==LV_METER_DRAW_PART_TICK && d->text)snprintf(d->text,16,sc>=10.0f?"%.1f":"%.0f",(double)d->value/(double)sc);
}
static void tick_gauge(N57Ui *u,const N57Model *m,unsigned k,unsigned id,unsigned target,int x,int y,int size,
                       float min,float max,float scale,const char *name)
{
 lv_obj_t *o=lv_meter_create(u->screen),*l;lv_meter_scale_t *s;char caption[96];int numbers=scale<10.0f && size>300;
 int lo=(int)(min*scale+(min<0?-0.5f:0.5f)),hi=(int)(max*scale+0.5f),len=size*12/100;
 lv_obj_set_pos(o,x,y);lv_obj_set_size(o,size,size);
 lv_obj_set_style_bg_opa(o,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(o,0,0);lv_obj_set_style_pad_all(o,4,0);
 lv_obj_set_style_text_color(o,lv_color_hex(MUTED),0);lv_obj_set_style_text_font(o,&n57_font_14,0);
 lv_obj_set_style_size(o,0,LV_PART_INDICATOR);
 s=lv_meter_add_scale(o);
 lv_meter_set_scale_ticks(o,s,41,4,len,lv_color_hex(SEG_OFF));
 lv_meter_set_scale_major_ticks(o,s,numbers?10:0,4,len,lv_color_hex(SEG_OFF),10);
 lv_meter_set_scale_range(o,s,lo,hi,250,145);
 u->tick_scale[k]=scale;
 lv_obj_add_event_cb(o,scaled_ticks,LV_EVENT_DRAW_PART_BEGIN,&u->tick_scale[k]);
 u->tick_lit[k]=lv_meter_add_scale_lines(o,s,lv_color_hex(TG_DARK),lv_color_hex(TG_LIGHT),false,0);
 lv_meter_set_indicator_start_value(o,u->tick_lit[k],lo);lv_meter_set_indicator_end_value(o,u->tick_lit[k],lo-1);
 u->tick_mark[k]=lv_meter_add_scale_lines(o,s,lv_color_hex(M_RED),lv_color_hex(M_RED),false,4);
 lv_meter_set_indicator_start_value(o,u->tick_mark[k],hi+1);lv_meter_set_indicator_end_value(o,u->tick_mark[k],hi+1);
 u->tick[k]=o;u->tick_id[k]=id;u->tick_target[k]=target;u->tick_min[k]=lo;u->tick_max[k]=hi;u->tick_at[k]=lo-1;u->tick_mark_at[k]=hi+1;
 u->values[id]=label(u->screen,"--",x+size/6,y+size*36/100,size*2/3,&n57_font_48,TEXT);u->value_fonts[id]=&n57_font_48;
 lv_obj_set_style_text_align(u->values[id],LV_TEXT_ALIGN_CENTER,0);
 { /* the unit goes with the name: the figure stays large */
  char n[64];const char *unit=n57_definition[id].unit,*shown=display_text(name?name:n57_definition[id].name,spanish,n,sizeof n);
  if(id==N57_BOOST)unit="bar";
  snprintf(caption,sizeof caption,*unit?"%s / %s":"%s",shown,unit);
 }
 l=caps(label(u->screen,caption,x+size/8,y+size*36/100+56,size*3/4,&n57_font_14,MUTED));
 lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);
 if(!numbers){ /* the ends of the scale */
  char t[16];
  snprintf(t,sizeof t,scale>=10.0f?"%.1f":"%.0f",(double)min);l=label(u->screen,t,x+size*14/100,y+size*82/100,size/4,&n57_font_14,MUTED);
  snprintf(t,sizeof t,scale>=10.0f?"%.1f":"%.0f",(double)max);l=label(u->screen,t,x+size*61/100,y+size*82/100,size/4,&n57_font_14,MUTED);
  lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_RIGHT,0);
 }
 if(target<N57_SIGNALS && (m->available&N57_BIT(target))){
  u->tick_target_text[k]=label(u->screen,"",x+size/8,y+size*36/100+78,size*3/4,&n57_font_14,LIT);
  lv_obj_set_style_text_align(u->tick_target_text[k],LV_TEXT_ALIGN_CENTER,0);
 }
}
/* The target in the unit of the gauge: boost target is absolute, the gauge shows boost over the atmosphere. */
static int tick_target_value(const N57Model *m,unsigned target,uint32_t now,float *out)
{
 if(target>=N57_SIGNALS || !n57_valid(m,target,now))return 0;
 if(target==N57_BOOST_TARGET){
  double baro=n57_valid(m,N57_BARO,now)?m->sample[N57_BARO].value:1013.0;
  *out=(float)((m->sample[target].value-baro)/1000.0);return 1;
 }
 *out=(float)m->sample[target].value;return 1;
}
static void drive_health(N57Ui *u,const N57Model *m,int top,int bottom)
{
 static const unsigned want[]={N57_BOOST,N57_RAIL,N57_LAMBDA1,N57_MAF,N57_IGNITION,N57_THROTTLE};
 static const unsigned temps[]={N57_IAT,N57_OIL,N57_COOLANT};
 int w=u->width,hh=bottom-top,gw=w*70/100,size,i,n=0,x,cw,ch,nt=0;unsigned ids[3],shown[3];
 for(i=0;i<6 && n<3;i++)if(m->available&N57_BIT(want[i]))ids[n++]=want[i];
 caps(label(u->screen,in_language(m,"Salud del motor","Engine health","Состояние двигателя"),24,top,gw,&n57_font_14,MUTED));
 {lv_obj_t *s=bar(u->screen,24,top+22,60,3,M_LIGHT);lv_obj_set_style_radius(s,0,0);
  s=bar(u->screen,88,top+22,24,3,M_RED);lv_obj_set_style_radius(s,0,0);}
 top+=34;hh-=34;
 if(n==3 && (gw-24)/3-12<230)n=2;               /* narrow screens: two large gauges rather than three small ones */
 size=n?(gw-24)/n-12:0;if(size>hh)size=hh;
 for(i=0;i<n;i++){
  unsigned id=ids[i],t=id==N57_BOOST?N57_BOOST_TARGET:(id==N57_RAIL?N57_RAIL_TARGET:N57_SIGNALS);
  float lo=0,hi=100,sc=1;const char *name=NULL;
  x=24+i*(gw-24)/n+((gw-24)/n-size)/2;
  if(id==N57_BOOST){hi=2.0f;sc=100;name="Turbo";}
  else if(id==N57_RAIL){hi=m->available&N57_FILTER_MASK?2000.0f:200.0f;}
  else if(id==N57_LAMBDA1){lo=0.6f;hi=1.4f;sc=100;name="Lambda";}
  else if(id==N57_MAF){hi=m->available&N57_FILTER_MASK?600.0f:250.0f;}
  else if(id==N57_IGNITION){lo=-10;hi=50;}
  tick_gauge(u,m,(unsigned)i,id,t,x,top+(hh-size)/2,size,lo,hi,sc,name);
 }
 /* right: temperatures the engine gives */
 for(i=0;i<3;i++)if(m->available&N57_BIT(temps[i]))shown[nt++]=temps[i];
 if(!nt)return;
 x=gw+12;cw=w-24-x;ch=(hh-(nt-1)*10)/nt;if(ch>130)ch=130;
 for(i=0;i<nt;i++){
  int y=top+(hh-nt*ch-(nt-1)*10)/2+i*(ch+10);
  card(u,shown[i],x,y,cw,ch);
  level(u,lv_obj_get_child(u->screen,-1),shown[i],14,ch-16,cw-28,5,shown[i]==N57_IAT?-20.0f:40.0f,shown[i]==N57_IAT?80.0f:(shown[i]==N57_OIL?150.0f:130.0f));
 }
}
static void drive_temperatures(N57Ui *u,const N57Model *m,int top,int bottom)
{
 static const unsigned temps[]={N57_COOLANT,N57_OIL,N57_IAT,N57_EGT};
 int w=u->width,hh=bottom-top,size,i,n=0;unsigned ids[4];
 for(i=0;i<4 && n<3;i++)if(m->available&N57_BIT(temps[i]))ids[n++]=temps[i];
 caps(label(u->screen,in_language(m,"Temperaturas","Temperatures","Температуры"),24,top,w-48,&n57_font_14,MUTED));
 {lv_obj_t *s=bar(u->screen,24,top+22,60,3,M_LIGHT);lv_obj_set_style_radius(s,0,0);
  s=bar(u->screen,88,top+22,24,3,M_RED);lv_obj_set_style_radius(s,0,0);}
 top+=34;hh-=34;
 u->tick_plain=1;
 if(!n){label(u->screen,"--",24,top+hh/2,w-48,&n57_font_28,MUTED);return;}
 size=(w-48)/n-20;if(size>hh)size=hh;
 for(i=0;i<n;i++){
  unsigned id=ids[i];float lo=40,hi=130;
  if(id==N57_OIL)hi=160;else if(id==N57_COOLANT)hi=120;else if(id==N57_IAT){lo=-20;hi=100;}else if(id==N57_EGT){lo=0;hi=1000;}
  tick_gauge(u,m,(unsigned)i,id,N57_SIGNALS,24+i*(w-48)/n+((w-48)/n-size)/2,top+(hh-size)/2,size,lo,hi,1,NULL);
 }
}
/* G-Force: the force felt in the seat, from the change of the GPS speed and direction (about once a second). */
static void drive_gforce(N57Ui *u,const N57Model *m,int top,int bottom)
{
 int w=u->width,hh=bottom-top,r=(hh-40)/2,cx,cy,i,x,pw;lv_obj_t *o,*p;
 static const char *const names[3][3]={{"Aceleracion","Acceleration","Разгон"},{"Frenada","Braking","Торможение"},{"Lateral","Lateral","Боковое"}};
 if(r>w*22/100)r=w*22/100;
 cx=24+r+20;cy=top+hh/2+6;
 caps(label(u->screen,"G-Force",24,top,2*r+40,&n57_font_14,MUTED));
 {lv_obj_t *s=bar(u->screen,24,top+22,60,3,M_LIGHT);lv_obj_set_style_radius(s,0,0);
  s=bar(u->screen,88,top+22,24,3,M_RED);lv_obj_set_style_radius(s,0,0);}
 { /* the 1 g ring holds the 0.5 g ring, the cross and the dot: nothing lies on top of another panel */
  lv_obj_t *ring=lv_obj_create(u->screen),*in;int rr=r/2;
  lv_obj_remove_style_all(ring);lv_obj_set_pos(ring,cx-r,cy-r);lv_obj_set_size(ring,2*r,2*r);
  lv_obj_set_style_radius(ring,LV_RADIUS_CIRCLE,0);lv_obj_clear_flag(ring,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_border_color(ring,lv_color_hex(LINE),0);lv_obj_set_style_border_width(ring,3,0);
  lv_obj_set_style_bg_color(ring,lv_color_hex(PANEL),0);lv_obj_set_style_bg_opa(ring,LV_OPA_COVER,0);
  in=lv_obj_create(ring);lv_obj_remove_style_all(in);lv_obj_set_pos(in,r-rr,r-rr);lv_obj_set_size(in,2*rr,2*rr);
  lv_obj_set_style_radius(in,LV_RADIUS_CIRCLE,0);lv_obj_set_style_border_color(in,lv_color_hex(EDGE),0);lv_obj_set_style_border_width(in,2,0);
  o=bar(ring,8,r,2*r-16,1,EDGE);lv_obj_set_style_radius(o,0,0);
  o=bar(ring,r,8,1,2*r-16,EDGE);lv_obj_set_style_radius(o,0,0);
  label(ring,"1.0",r+r*7/10-10,r-r*7/10-6,36,&n57_font_14,MUTED);
  label(ring,"0.5",r+r*35/100+2,r-r*35/100-18,36,&n57_font_14,MUTED);
  o=lv_obj_create(ring);lv_obj_remove_style_all(o);lv_obj_set_size(o,26,26);lv_obj_set_pos(o,r-13,r-13);
  lv_obj_set_style_radius(o,LV_RADIUS_CIRCLE,0);lv_obj_set_style_bg_color(o,lv_color_hex(M_LIGHT),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
  lv_obj_set_style_border_color(o,lv_color_hex(TEXT),0);lv_obj_set_style_border_width(o,2,0);
  u->g_dot=o;u->g_cx=r;u->g_cy=r;u->g_r=r-16;u->g_x=u->g_y=0x7fff;
 }
 /* right: now and the highest of this drive */
 x=cx+r+40;pw=w-24-x;
 p=panel(u->screen,x,top+34,pw,hh-34);
 for(i=0;i<3;i++){
  int y=16+i*(hh-34-32)/3;
  caps(label(p,names[i][m->spanish?0:(n57_russian?2:1)],16,y,pw/2,&n57_font_14,MUTED));
  u->g_text[i]=label(p,"--",16,y+20,pw/2-16,&n57_font_40,TEXT);
  caps(label(p,in_language(m,"Maximo","Peak","Максимум"),pw/2+8,y,pw/2-24,&n57_font_14,MUTED));
  u->g_peak_text[i]=label(p,"--",pw/2+8,y+26,pw/2-24,&n57_font_28,LIT);
 }
 u->g_source=label(p,in_language(m,"Fuente: GPS, cada segundo","Source: GPS, once a second","Источник: GPS, раз в секунду"),16,hh-34-28,pw-32,&n57_font_14,MUTED);
}

/* 0-100 km/h: stop, then full throttle. The clock runs from 0.5 km/h; 100-200 follows in the same run. */
static void drive_sprint(N57Ui *u,const N57Model *m,int top,int bottom)
{
 int w=u->width,hh=bottom-top,lw=w*58/100,pw,i;lv_obj_t *p,*l;
 static const char *const names[4][3]={{"0-60 km/h","0-60 km/h","0-60 км/ч"},{"0-100 km/h","0-100 km/h","0-100 км/ч"},
                                        {"100-200 km/h","100-200 km/h","100-200 км/ч"},{"Mejor 0-100","Best 0-100","Лучшее 0-100"}};
 caps(label(u->screen,"0-100",24,top,lw,&n57_font_14,MUTED));
 {lv_obj_t *s=bar(u->screen,24,top+22,60,3,M_LIGHT);lv_obj_set_style_radius(s,0,0);
  s=bar(u->screen,88,top+22,24,3,M_RED);lv_obj_set_style_radius(s,0,0);}
 top+=34;hh-=34;
 p=panel(u->screen,24,top,lw-36,hh);
 u->sprint_state=label(p,"",20,16,lw-76,&n57_font_20,M_LIGHT);
 u->sprint_clock=label(p,"0.00",20,hh/2-60,lw-76,&n57_font_48,TEXT);
 lv_obj_set_style_text_align(u->sprint_clock,LV_TEXT_ALIGN_CENTER,0);
 l=label(p,"s",20,hh/2-6,lw-76,&n57_font_20,MUTED);lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);
 u->speed=label(p,"--",20,hh-58,lw/2,&n57_font_40,TEXT);u->speed_font=&n57_font_40;
 label(p,n57_russian?"км/ч":"km/h",130,hh-42,120,&n57_font_14,MUTED);
 l=bar(p,20,hh/2+30,lw-76,4,EDGE);lv_obj_set_style_radius(l,2,0);
 u->sprint_bar=bar(p,20,hh/2+30,1,4,M_LIGHT);lv_obj_set_style_radius(u->sprint_bar,2,0);u->sprint_bar_w=lw-76;
 /* right: the results */
 pw=w-24-lw;p=panel(u->screen,lw,top,pw,hh);
 for(i=0;i<4;i++){
  int y=14+i*(hh-20)/4;
  caps(label(p,names[i][m->spanish?0:(n57_russian?2:1)],16,y,pw-32,&n57_font_14,MUTED));
  u->sprint_result[i]=label(p,"--",16,y+18,pw-32,&n57_font_28,i==3?M_LIGHT:TEXT);
 }
}

static void drive_layout(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count,int top,int bottom)
{
 int gap=10,left=24,span=u->width-48,hh=bottom-top;unsigned i;
 switch(m->layout){
 case 1:{ /* Digital: large RPM with shift bar, a second bar, up to four small cards */
  int big=count>2?hh*58/100:hh-gap,first=count>1?span*62/100:span,n=(int)count-2;
  bar_card(u,m,ids[0],left,top,first,big);
  if(count>1)bar_card(u,m,ids[1],left+first+gap,top,span*38/100-gap,big);
  for(i=2;i<count;i++){
   int k=(int)i-2;
   card(u,ids[i],left+span*k/n,top+big+gap,span/n-(k+1<n?gap:0),hh-big-gap);
  }
  break;}
 case 2:drive_bars(u,m,ids,count,top,bottom);break;
 case 4:drive_m(u,m,top,bottom);break;
 case 5:drive_overview(u,m,top,bottom);break;
 case 6:drive_health(u,m,top,bottom);break;
 case 7:drive_temperatures(u,m,top,bottom);break;
 case 8:drive_gforce(u,m,top,bottom);break;
 case 9:drive_sprint(u,m,top,bottom);break;
 case 3:{ /* Minimal: up to three large numbers */
  int n=count<3?(int)count:3,cw=(span-(n-1)*gap)/n;
  for(i=0;i<(unsigned)n;i++)bar_card(u,m,ids[i],left+(int)i*(cw+gap),top,cw,hh-gap);
  break;}
 default:drive_gauges(u,m,ids,count,top,bottom);
 }
}
static void meter(N57Ui *u,const N57Model *m,unsigned index,unsigned signal,int x,int y,int size)
{
 Dial d;
 lv_meter_scale_t *scale;lv_obj_t *o=lv_meter_create(u->screen);u->gauge[index]=o;
 dial_scale(m,signal,&d);u->gauge_id[index]=signal;
 u->dial_min[index]=d.min;u->dial_max[index]=d.max;u->dial_scale[index]=d.scale;
 lv_obj_set_pos(o,x,y);lv_obj_set_size(o,size,size);
 lv_obj_set_style_bg_opa(o,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(o,0,0);
 lv_obj_set_style_pad_all(o,10,0);lv_obj_set_style_text_color(o,lv_color_hex(MUTED),0);
 lv_obj_set_style_text_font(o,&n57_font_14,0);
 lv_obj_set_style_bg_color(o,lv_color_hex(HOT),LV_PART_INDICATOR);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_PART_INDICATOR);
 lv_obj_set_style_size(o,16,LV_PART_INDICATOR);lv_obj_set_style_radius(o,LV_RADIUS_CIRCLE,LV_PART_INDICATOR);
 scale=lv_meter_add_scale(o);lv_meter_set_scale_ticks(o,scale,41,2,8,lv_color_hex(LINE));
 lv_meter_set_scale_major_ticks(o,scale,5,3,14,lv_color_hex(TEXT),12);
 lv_meter_set_scale_range(o,scale,d.min,d.max,250,145);
 if(signal==N57_BOOST)lv_obj_add_event_cb(o,boost_ticks,LV_EVENT_DRAW_PART_BEGIN,NULL);
 {
  /* Static colour zones: drawn once, the needle repaints only its own area. */
  int edge[4];unsigned z;
  edge[0]=d.min;edge[1]=d.edge[0];edge[2]=d.edge[1];edge[3]=d.max;
  for(z=0;z<3;z++){
   lv_meter_indicator_t *arc=lv_meter_add_arc(o,scale,8,lv_color_hex(d.zone[z]),0);
   lv_meter_set_indicator_start_value(o,arc,edge[z]);lv_meter_set_indicator_end_value(o,arc,edge[z+1]);
  }
 }
 u->needle[index]=lv_meter_add_needle_line(o,scale,5,lv_color_hex(HOT),-14);
 u->values[signal]=label(u->screen,"--",x+10,y+size*3/5,size-20,&n57_font_48,TEXT);
 u->value_fonts[signal]=&n57_font_48;
 lv_obj_set_style_text_align(u->values[signal],LV_TEXT_ALIGN_CENTER,0);
 {lv_obj_t *l=label(u->screen,signal==N57_BOOST?"TURBO / BAR":n57_definition[signal].name,x+10,y+size*3/5+49,size-20,&n57_font_14,MUTED);
 if(signal!=N57_RPM && signal!=N57_BOOST)caps(l);
 lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);}
}
static void set_text(lv_obj_t *o,const char *s){char text[192];s=display_text(s,spanish,text,sizeof text);if(strcmp(lv_label_get_text(o),s))lv_label_set_text(o,s);}
static void set_color(lv_obj_t *o,unsigned rgb)
{lv_color_t c=lv_color_hex(rgb);if(lv_obj_get_style_text_color(o,0).full!=c.full)lv_obj_set_style_text_color(o,c,0);}
/* A valid value as text; plain: without the unit. */
static void value_text(const N57Model *m,unsigned i,int plain,char b[128])
{
 double value=n57_display_value(m,i);
 int two=i==N57_BOOST || (i>=N57_CORR1 && i<=N57_CORR6) || i==N57_LAMBDA1 || i==N57_LAMBDA2 || i==N57_FUEL_LOW;
 if(i==N57_REGEN)snprintf(b,128,"%s",value>=0.5?(spanish?"Activa":n57_russian?"Активна":"Active"):(spanish?"Inactiva":n57_russian?"Неактивна":"Inactive"));
 else if(plain)snprintf(b,128,two?"%.2f":i==N57_IGNITION?"%.1f":"%.0f",value);
 else snprintf(b,128,two?"%.2f %s":i==N57_IGNITION?"%.1f %s":"%.0f %s",value,!spanish && i==N57_POWER && m->units_cv?"PS":
               !spanish && !strcmp(n57_display_unit(m,i),"mg/ciclo")?"mg/cycle":n57_display_unit(m,i));
}
/* The largest font up to the given one that fits. Unchanged: no repaint, no refit. */
static void put_value(lv_obj_t *o,const lv_font_t *font,const char *b)
{
 static const lv_font_t *const smaller[]={&n57_font_40,&n57_font_28,&n57_font_20,&n57_font_14};
 lv_point_t size;unsigned f;
 if(!strcmp(lv_label_get_text(o),b))return;
 lv_label_set_text(o,b);
 for(f=0;;f++){
  lv_txt_get_size(&size,b,font,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  if(size.x<=lv_obj_get_width(o) || f==4)break;
  if(smaller[f]->line_height<font->line_height)font=smaller[f];
 }
 if(lv_obj_get_style_text_font(o,0)!=font)lv_obj_set_style_text_font(o,font,0);
}
#define PAGE_TOP 8              /* above it nothing, below it the tabs */
#define PAGE_BOTTOM(height) ((height)-50)
#include "screens_ui.h"
static void build_page(N57Ui *u,const N57Model *m)
{
 int w=u->width,h=u->height,top=PAGE_TOP,bottom=PAGE_BOTTOM(h);unsigned i,tabs=0,tab=0,order[N57_TABS],count=n57_page_order(m,order);
 lv_obj_clean(u->screen);memset(u->values,0,sizeof u->values);memset(u->gauge,0,sizeof u->gauge);
 memset(u->needle,0,sizeof u->needle);
 memset(u->value_fonts,0,sizeof u->value_fonts);memset(u->bars,0,sizeof u->bars);
 memset(u->seg,0,sizeof u->seg);u->seg_count=u->seg_lit=0;
 u->user=NULL;memset(u->widget,0,sizeof u->widget);u->speed=NULL;u->speed_font=NULL;memset(u->ring,0,sizeof u->ring);
 memset(u->tick,0,sizeof u->tick);memset(u->tyre_p,0,sizeof u->tyre_p);memset(u->lamp,0,sizeof u->lamp);memset(u->tick_target_text,0,sizeof u->tick_target_text);u->g_dot=NULL;u->tick_plain=0;u->sprint_clock=NULL;
 memset(u->series,0,sizeof u->series);u->chart=NULL;u->fps=NULL;u->detail=NULL;u->page=m->page;u->detail_id=m->detail;
 /* No header: the whole screen above the tabs is data. The identity is in Settings. */
 for(i=0;i<count;i++)tabs+=n57_visible(m,order[i]);
 for(i=0;i<count;i++)if(n57_visible(m,order[i])){
  unsigned page=order[i];
  int x=(int)tab++*w/(int)tabs;lv_obj_t *p=panel(u->screen,x+3,h-43,w/(int)tabs-6,39);
  lv_obj_set_style_bg_color(p,lv_color_hex(m->page==page?SELECT:BG),0);
  if(m->page!=page)lv_obj_set_style_border_width(p,0,0);
  {lv_obj_t *t=caps(page>=N57_PAGES?
    raw_label(p,m->screens->page[page-N57_PAGES].title,2,10,w/(int)tabs-10,&n57_font_14,m->page==page?TEXT:MUTED):
    label(p,page_name(m,page),2,10,w/(int)tabs-10,&n57_font_14,m->page==page?TEXT:MUTED));
   lv_obj_set_style_text_align(t,LV_TEXT_ALIGN_CENTER,0);}
  if(m->page==page){bar(p,0,36,w/(int)tabs-6,3,HOT);lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);}
 }

 if(m->page>=N57_PAGES)user_build(u,m);
 else if(m->page==N57_DRIVE){
  unsigned ids[N57_DRIVE_SLOTS],count=n57_drive_signals(m,ids);
  if(count || m->layout>=6)drive_layout(u,m,ids,count,top,bottom); /* health, temperatures and G-force check what they have */
 }else if(m->page<=N57_DPF){
  static const unsigned engine[]={N57_MAP,N57_BOOST_TARGET,N57_RAIL,N57_RAIL_TARGET,N57_IAT,N57_MAF,N57_INJECTION,N57_PEDAL,N57_CORR1,N57_CORR2,N57_CORR3,N57_CORR4,N57_CORR5,N57_CORR6};
  static const unsigned dpf[]={N57_REGEN,N57_SOOT,N57_ASH,N57_DPF_DIFF,N57_EGT,N57_EGT_DPF,N57_REGEN_DISTANCE,
   N57_IGNITION,N57_LAMBDA1,N57_LAMBDA2,N57_THROTTLE,N57_WASTEGATE,N57_FUEL_LOW};
  const unsigned *list=m->page==N57_ENGINE?engine:dpf;
  unsigned ids[14],count=0,n=m->page==N57_ENGINE?14u:13u;
  for(i=0;i<n && count<14u;i++)if(m->available>>list[i]&1u)ids[count++]=list[i];
  if(!count)return;
  {
   unsigned cols=count<=6?3u:(w>=1100?5u:4u),rows=(count+cols-1)/cols;
   int ch=(bottom-top)/(int)rows;
   for(i=0;i<count;i++){
    unsigned left=count-(i/cols)*cols;
    int cw=(w-48)/(int)(left<cols?left:cols);
    card(u,ids[i],24+(int)(i%cols)*cw,top+(int)(i/cols)*ch,cw-8,ch-8);
   }
  }
 }else if(m->page==N57_CHARTS){
  static const unsigned colors[]={HOT,CYAN,LIT};
  u->chart=lv_chart_create(u->screen);lv_obj_set_pos(u->chart,26,top+45);lv_obj_set_size(u->chart,w-52,bottom-top-55);
  lv_obj_set_style_bg_color(u->chart,lv_color_hex(PANEL),0);lv_obj_set_style_border_width(u->chart,0,0);
  /* Explicit styles: this app does not load LVGL's default theme. */
  lv_obj_set_style_bg_opa(u->chart,LV_OPA_COVER,LV_PART_MAIN);
  lv_obj_set_style_line_width(u->chart,1,LV_PART_MAIN);
  lv_obj_set_style_line_opa(u->chart,LV_OPA_COVER,LV_PART_MAIN);
  lv_obj_set_style_line_width(u->chart,2,LV_PART_ITEMS);
  lv_obj_set_style_line_opa(u->chart,LV_OPA_COVER,LV_PART_ITEMS);
  lv_obj_set_style_line_color(u->chart,lv_color_hex(LINE),LV_PART_MAIN);
  lv_obj_set_style_size(u->chart,0,LV_PART_INDICATOR);
  lv_chart_set_point_count(u->chart,N57_HISTORY);lv_chart_set_range(u->chart,LV_CHART_AXIS_PRIMARY_Y,0,1000);
  lv_chart_set_div_line_count(u->chart,5,6);
  for(i=0;i<3;i++){
   if((i && m->favorites[i]==m->favorites[0]) || (i==2 && m->favorites[i]==m->favorites[1]))continue;
   label(u->screen,n57_definition[m->favorites[i]].name,26+(int)i*(w-52)/3,top,(w-52)/3,&n57_font_14,colors[i]);
   u->series[i]=lv_chart_add_series(u->chart,lv_color_hex(colors[i]),LV_CHART_AXIS_PRIMARY_Y);
  }
  label(u->screen,"Escala normalizada 0-100%  /  ventana de 5 minutos",26,top+23,w-52,&n57_font_14,MUTED);
 }else {
  const char *items[N57_SETTINGS_ITEMS];static const char *layouts[]={"Presentacion: relojes","Presentacion: digital","Presentacion: barras","Presentacion: minima","Presentacion: M Performance","Presentacion: vista general","Presentacion: salud","Presentacion: temperaturas","Presentacion: fuerza G","Presentacion: 0-100"};char limits[3][96],import[128],ecu[160];items[0]=m->units_cv?"Potencia: CV":"Potencia: kW";
  snprintf(import,sizeof import,"%s%s%s","Importar pantallas del USB",m->screens_note[0]?": ":"",m->screens_note);
  items[9]=import;items[10]="Volver a las pantallas de serie";
  items[8]=layouts[m->layout%N57_LAYOUTS];
  {static const char *langs[]={"Idioma: automatico","Idioma: ingles","Idioma: ruso"};items[11]=langs[m->language%3u];}
  snprintf(ecu,sizeof ecu,"%s: %.95s",m->secondary?(spanish?"Centralita secundaria (13)":n57_russian?"Второй ЭБУ (13)":"Secondary ECU (13)"):
   (spanish?"Centralita principal (12)":n57_russian?"Основной ЭБУ (12)":"Primary ECU (12)"),m->identity);
  items[7]=ecu;
  items[1]=m->logging?"Registro CSV: activado":"Registro CSV: desactivado";
  items[2]="Exportar registros a USB";items[3]="Reiniciar maximos de sesion";
  for(i=0;i<3;i++){
   static const char *names[]={"Aviso personal refrigerante","Aviso personal aceite","Aviso personal turbo"};
   if(m->limits[i]>0)snprintf(limits[i],sizeof limits[i],"%s: %.1f %s",names[i],m->limits[i],i==2?"bar":"C");
   else snprintf(limits[i],sizeof limits[i],"%s: desactivado",names[i]);
   items[4+i]=limits[i];
  }
  tab=0;
  for(i=0;i<N57_SETTINGS_ITEMS;i++)if(n57_setting_visible(m,i)){
   /* all the rows must fit between header and tabs */
   int row=(bottom-top)/(int)N57_SETTINGS_ITEMS;
   lv_obj_t *p=panel(u->screen,24,top+(int)tab++*row,w-48,row-3);
   lv_obj_set_style_bg_color(p,lv_color_hex(m->selected==i?SELECT:PANEL),0);
   label(p,items[i],18,(row-3-24)/2,w-84,&n57_font_20,m->selected==i?HOT:TEXT);
  }
 }
 if(m->detail){
  lv_obj_t *p=panel(u->screen,24,top,w-48,bottom-top-8);u->detail=p;
  char meta[128];
  label(p,n57_definition[m->selected].name,20,20,w-88,&n57_font_28,HOT);
  u->values[m->selected]=label(p,"--",20,78,w-88,&n57_font_48,TEXT);
  u->value_fonts[m->selected]=&n57_font_48;
  if(m->peak_valid[m->selected])snprintf(meta,sizeof meta,"Maximo de sesion: %.2f %s",m->peaks[m->selected]*
   (m->selected==N57_POWER && m->units_cv?1.3596216173:1.0),n57_display_unit(m,m->selected));
  else strcpy(meta,"Sin maximo registrado");
  label(p,meta,20,144,w-88,&n57_font_20,MUTED);
  snprintf(meta,sizeof meta,"Origen: %s  /  favorito %u de 3",SOURCE_LABEL(m,m->sample[m->selected].source==N57_CIC?"CIC":"Diagnosis"),m->favorite_slot+1);
  label(p,meta,20,182,w-88,&n57_font_14,MUTED);
  label(p,"Arriba/abajo: indicador   Der: asignar favorito   Izq: cambiar hueco",20,bottom-top-67,w-88,&n57_font_14,MUTED);
 }
}
/* build_page may return early; the status pill always exists, n57_ui_update relies on it. */
static void build(N57Ui *u,const N57Model *m)
{
 build_page(u,m);
 /* Status pill above the tabs: only for alerts and missing data. */
 u->status=label(u->screen,m->status,u->width/2-320,u->height-84,640,&n57_font_14,TEXT);
 lv_obj_set_style_text_align(u->status,LV_TEXT_ALIGN_CENTER,0);
 lv_obj_set_style_bg_color(u->status,lv_color_hex(PANEL2),0);lv_obj_set_style_bg_opa(u->status,LV_OPA_COVER,0);
 lv_obj_set_style_border_color(u->status,lv_color_hex(EDGE),0);lv_obj_set_style_border_width(u->status,1,0);
 lv_obj_set_style_pad_ver(u->status,5,0);lv_obj_set_style_radius(u->status,4,0);
 lv_obj_add_flag(u->status,LV_OBJ_FLAG_HIDDEN);
}
/* FNV-1a over everything build() draws that is not refreshed in place. */
static unsigned long mix(unsigned long h,const void *p,size_t n)
{const unsigned char *b=p;while(n--){h^=*b++;h*=16777619UL;h&=0xffffffffUL;}return h;}
static unsigned long build_key(const N57Model *m)
{
 unsigned long h=2166136261UL;
 h=mix(h,&m->secondary,sizeof m->secondary);
 h=mix(h,&m->screens_serial,sizeof m->screens_serial);h=mix(h,m->screens_note,strlen(m->screens_note));
 h=mix(h,&m->available,sizeof m->available);
 h=mix(h,&m->spanish,sizeof m->spanish);
 h=mix(h,&m->page,sizeof m->page);h=mix(h,&m->detail,sizeof m->detail);
 h=mix(h,&m->selected,sizeof m->selected);h=mix(h,&m->demo,sizeof m->demo);
 h=mix(h,m->favorites,sizeof m->favorites);h=mix(h,&m->favorite_slot,sizeof m->favorite_slot);
 h=mix(h,&m->units_cv,sizeof m->units_cv);h=mix(h,&m->layout,sizeof m->layout);h=mix(h,&m->language,sizeof m->language);h=mix(h,&m->logging,sizeof m->logging);
 h=mix(h,m->limits,sizeof m->limits);h=mix(h,m->identity,strlen(m->identity));
 if(m->detail && m->selected<N57_SIGNALS){
  h=mix(h,&m->peak_valid[m->selected],sizeof(unsigned));h=mix(h,&m->peaks[m->selected],sizeof(double));
  h=mix(h,&m->sample[m->selected].source,sizeof(unsigned));
 }
 return h;
}
int n57_ui_init(N57Ui *u,int w,int h)
{
 memset(u,0,sizeof *u);if(w<640 || h<400 || w>2048 || h>1024)return -1;
 u->width=w;u->height=h;u->ease=1;u->page=999;u->detail_id=999;
 u->screen=lv_obj_create(NULL);lv_obj_set_style_bg_color(u->screen,lv_color_hex(BG),0);

 lv_obj_set_style_bg_opa(u->screen,LV_OPA_COVER,0);lv_obj_clear_flag(u->screen,LV_OBJ_FLAG_SCROLLABLE);
 lv_scr_load(u->screen);return 0;
}
void n57_ui_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 unsigned i;char b[128];
 spanish=m->spanish;
 /* Settings and detail contain selection/identity text: rebuild on update. */
 {
  /* Rebuilding repaints the whole 1280x480 overlay: only when its content changed. */
  unsigned long key=build_key(m);
  if(u->page!=m->page || u->detail_id!=m->detail || u->key!=key){
   build(u,m);u->key=key;u->chart_key=0;u->needle_value[0]=u->needle_value[1]=-1;
   /* Resolve newly built geometry before fitting text or updating chart points. */
   lv_obj_update_layout(u->screen);
  }
 }
 {
  unsigned alert=n57_alert(m,now);
  set_text(u->status,alert?(alert&1u?"AVISO PERSONAL / refrigerante":(alert&2u?"AVISO PERSONAL / aceite":"AVISO PERSONAL / turbo")):m->status);
  set_color(u->status,alert?TEXT:MUTED);
  {lv_color_t bg=lv_color_hex(alert?HOT:PANEL2);
   if(lv_obj_get_style_bg_color(u->status,0).full!=bg.full)lv_obj_set_style_bg_color(u->status,bg,0);}
  /* Clearing or setting the flag repaints even when it does not change. */
  {int hide=!(alert || !m->available);
   if(hide!=(int)lv_obj_has_flag(u->status,LV_OBJ_FLAG_HIDDEN)){
    if(hide)lv_obj_add_flag(u->status,LV_OBJ_FLAG_HIDDEN);else lv_obj_clear_flag(u->status,LV_OBJ_FLAG_HIDDEN);
   }}
 }
 for(i=0;i<N57_SIGNALS;i++)if(u->values[i]){
  if(n57_valid(m,i,now)){
   value_text(m,i,(u->tick[0] && u->values[i] && i!=N57_IAT && i!=N57_OIL && i!=N57_COOLANT) || u->tick_plain || ((u->gauge[0] || u->ring[0]) && (i==N57_RPM || i==N57_BOOST)),b);
   set_color(u->values[i],i==N57_POWER?HOT:TEXT);
  }else {strcpy(b,"--");set_color(u->values[i],MUTED);}
  put_value(u->values[i],u->value_fonts[i],b);
 }
 {
  unsigned k;
  for(k=0;k<2 && u->ring[k];k++){
   unsigned id=u->ring_id[k];float v=n57_valid(m,id,now)?(float)n57_display_value(m,id):u->ring_min[k];
   float f=(v-u->ring_min[k])/(u->ring_max[k]-u->ring_min[k]);int pos=f<0?0:(f>1?1000:(int)(f*1000.0f));
   if(pos==u->ring_pos[k])continue;
   {int hot=v>=u->ring_limit[k],was=u->ring_pos[k]>=0 && (float)u->ring_pos[k]/1000.0f*(u->ring_max[k]-u->ring_min[k])+u->ring_min[k]>=u->ring_limit[k];
    if(hot!=was || u->ring_pos[k]<0)lv_obj_set_style_arc_color(u->ring[k],lv_color_hex(hot?M_RED:M_LIGHT),LV_PART_INDICATOR);}
   u->ring_pos[k]=pos;lv_arc_set_value(u->ring[k],(int16_t)pos);
  }
 }
 {
  unsigned k;
  for(k=0;k<3 && u->tick[k];k++){
   unsigned id=u->tick_id[k];float t;int at=u->tick_min[k]-1,mark=u->tick_max[k]+1;
   if(n57_valid(m,id,now)){float v=(float)n57_display_value(m,id)*u->tick_scale[k];at=(int)(v+(v<0?-0.5f:0.5f));
    if(at>u->tick_max[k])at=u->tick_max[k];
    if(at<u->tick_min[k])at=u->tick_min[k];}
   if(at!=u->tick_at[k]){u->tick_at[k]=at;lv_meter_set_indicator_end_value(u->tick[k],u->tick_lit[k],at);}
   if(tick_target_value(m,u->tick_target[k],now,&t)){
    float half=(float)(u->tick_max[k]-u->tick_min[k])/80.0f,c=t*u->tick_scale[k];
    mark=(int)(c+0.5f);
    if(u->tick_target_text[k]){
     snprintf(b,sizeof b,u->tick_scale[k]>=10.0f?"%s %.2f":"%s %.0f",in_language(m,"OBJETIVO","TARGET","ЦЕЛЬ"),(double)t);
     set_color(u->tick_target_text[k],LIT);put_value(u->tick_target_text[k],&n57_font_14,b);
    }
    if(mark!=u->tick_mark_at[k]){u->tick_mark_at[k]=mark;
     lv_meter_set_indicator_start_value(u->tick[k],u->tick_mark[k],(int)(c-half));lv_meter_set_indicator_end_value(u->tick[k],u->tick_mark[k],(int)(c+half+0.5f));}
   }else if(u->tick_mark_at[k]!=u->tick_max[k]+1){
    u->tick_mark_at[k]=u->tick_max[k]+1;
    lv_meter_set_indicator_start_value(u->tick[k],u->tick_mark[k],u->tick_max[k]+1);lv_meter_set_indicator_end_value(u->tick[k],u->tick_mark[k],u->tick_max[k]+1);
    if(u->tick_target_text[k])put_value(u->tick_target_text[k],&n57_font_14,"");
   }
  }
 }
 if(u->lamp[0]){ /* a side is on for 1.2 s after its last lit read; the screen flashes it at its own pace */
  unsigned k;int phase=(int)((now/330u)%2u)==0;
  for(k=0;k<4;k++){
   unsigned side=k%2;int on=m->blink_seen[side] && (uint32_t)(now-m->blink_at[side])<1200u && phase;
   if(on!=u->lamp_on[k]){u->lamp_on[k]=on;lv_obj_set_style_bg_color(u->lamp[k],lv_color_hex(on?0xffa000:0x2a3442),0);}
  }
 }
 if(u->tyre_p[0]){
  unsigned k;
  for(k=0;k<4;k++)if(m->tyre_known&(1u<<k)){
   snprintf(b,sizeof b,"%.1f bar",m->tyre_bar[k]);set_color(u->tyre_p[k],m->tyre_bar[k]<1.5?M_RED:TEXT);put_value(u->tyre_p[k],u->tyre_font,b);
   snprintf(b,sizeof b,"%d C",m->tyre_c[k]);set_color(u->tyre_t[k],LIT);put_value(u->tyre_t[k],&n57_font_14,b);
  }
 }
 if(u->sprint_clock){
  const N57Sprint *sp=&m->sprint;unsigned k;double live=0;
  const char *st=sp->state==2?in_language(m,"Midiendo","Timing","Замер"):sp->state==1?in_language(m,"Listo: acelera a fondo","Ready: full throttle","Готово: газ в пол"):
                 in_language(m,"Para el coche para empezar","Stop the car to start","Остановитесь для старта");
  put_value(u->sprint_state,&n57_font_20,st);
  if(sp->state==2){live=((double)now-sp->t0)/1000.0;if(sp->run100)live=sp->run100;}
  else if(sp->state==1)live=0;else live=sp->run100;
  snprintf(b,sizeof b,"%.2f",live<0?0.0:live);put_value(u->sprint_clock,&n57_font_48,b);
  {int bw=(int)(sp->v/100.0*u->sprint_bar_w);if(bw<1)bw=1;if(bw>u->sprint_bar_w)bw=u->sprint_bar_w;
   if(bw!=lv_obj_get_width(u->sprint_bar))lv_obj_set_width(u->sprint_bar,bw);}
  for(k=0;k<4;k++){
   double v=k==0?sp->at60:k==1?sp->run100:k==2?sp->run200:sp->best100;
   if(v>0)snprintf(b,sizeof b,"%.2f s",v);else strcpy(b,"--");
   put_value(u->sprint_result[k],&n57_font_28,b);
  }
 }
 if(u->g_dot){
  int fresh=m->place.g_known && (uint32_t)(now-m->place.g_stamp)<4000u,x=0,y=0,k;
  if(fresh){ /* felt force: braking pushes forward (up), a left turn pushes right */
   double fx=-m->place.g_lat,fy=m->place.g_long; /* g_lat is to the left: the force is the other way */
   double d=fx*fx+fy*fy;
   if(d>1.0){double r=1.0,q;for(k=0;k<30;k++)r=0.5*(r+d/r);q=1.0/r;fx*=q;fy*=q;} /* stay inside the 1 g ring */
   x=(int)(fx*u->g_r);y=(int)(fy*u->g_r);
  }
  if(x!=u->g_x || y!=u->g_y){u->g_x=x;u->g_y=y;lv_obj_set_pos(u->g_dot,u->g_cx+x-13,u->g_cy+y-13);}
  lv_obj_set_style_bg_color(u->g_dot,lv_color_hex(fresh?M_LIGHT:LINE),0);
  for(k=0;k<3;k++){
   double v=k==0?m->place.g_long:(k==1?-m->place.g_long:(m->place.g_lat<0?-m->place.g_lat:m->place.g_lat));
   if(fresh)snprintf(b,sizeof b,"%.2f g",v>0?v:0.0);else strcpy(b,"--");
   set_color(u->g_text[k],fresh?TEXT:MUTED);put_value(u->g_text[k],&n57_font_40,b);
   if(m->place.g_known)snprintf(b,sizeof b,"%.2f g",m->place.g_peak[k]);else strcpy(b,"--");
   put_value(u->g_peak_text[k],&n57_font_28,b);
  }
 }
 if(u->speed){
  if(m->place.speed_known && (uint32_t)(now-m->place.speed_stamp)<4000u)snprintf(b,sizeof b,"%.0f",m->place.speed);
  else strcpy(b,"--");
  set_color(u->speed,strcmp(b,"--")?TEXT:MUTED);put_value(u->speed,u->speed_font?u->speed_font:&n57_font_48,b);
 }
 user_trace(u,m,now);
 if(u->user)user_update(u,m,now);
 for(i=0;i<N57_SIGNALS;i++)if(u->bars[i]){
  float v=n57_valid(m,i,now)?(float)n57_display_value(m,i):u->bar_min[i];
  float f=(v-u->bar_min[i])/(u->bar_max[i]-u->bar_min[i]);
  int pos=f<0?0:(f>1?1000:(int)(f*1000.0f));
  if(lv_bar_get_value(u->bars[i])!=pos)lv_bar_set_value(u->bars[i],pos,LV_ANIM_OFF);
 }
 if(u->seg_count){
  float v=n57_valid(m,N57_RPM,now)?(float)m->sample[N57_RPM].value:0.0f;
  float f=(v-u->bar_min[N57_RPM])/(u->bar_max[N57_RPM]-u->bar_min[N57_RPM]);
  unsigned lit=f<=0?0u:(f>=1?u->seg_count:(unsigned)(f*(float)u->seg_count+0.5f)),k;
  if(lit!=u->seg_lit){
   for(k=0;k<u->seg_count;k++)if((k<lit)!=(k<u->seg_lit)){
    unsigned c=k<lit?(k*100u<u->seg_count*60u?LIT:(k*100u<u->seg_count*85u?MID:RED)):SEG_OFF;
    lv_obj_set_style_bg_color(u->seg[k],lv_color_hex(c),0);
   }
   u->seg_lit=lit;
  }
 }
 if(u->gauge[0]){
  unsigned g;
  for(g=0;g<2 && u->gauge[g];g++){
   unsigned id=u->gauge_id[g];int valid=n57_valid(m,id,now),value,cached;
   float target=valid?(float)m->sample[id].value*u->dial_scale[g]:0.0f;
   if(target<(float)u->dial_min[g])target=(float)u->dial_min[g];
   if(target>(float)u->dial_max[g])target=(float)u->dial_max[g];
   /* Ease toward the latest sample: ECU data arrives at ~10 Hz, the needle moves every frame. */
   if(u->needle_value[g]<0 || !valid || !u->ease)u->needle_shown[g]=target;
   else {
    float step=(target-u->needle_shown[g])*0.45f;
    u->needle_shown[g]+=step;
    if(step<0.5f && step>-0.5f)u->needle_shown[g]=target;
   }
   value=(int)(u->needle_shown[g]+0.5f);cached=valid?value:-2;
   if(u->needle_value[g]==cached)continue;
   if((u->needle_value[g]==-2)!=(cached==-2) || u->needle_value[g]==-1){
    /* visibility change: the indicator opacity is not part of the needle's own invalidation */
    u->needle[g]->opa=valid?LV_OPA_COVER:LV_OPA_TRANSP;lv_obj_invalidate(u->gauge[g]);
   }
   u->needle_value[g]=cached;
   lv_meter_set_indicator_value(u->gauge[g],u->needle[g],value); /* invalidates old+new needle only */
  }
 }
 if(u->chart){
  unsigned long ck=mix(mix(2166136261UL,&m->history_stamp,sizeof m->history_stamp),&m->history_count,sizeof m->history_count);
  ck=mix(ck,m->favorites,sizeof m->favorites);
  if(ck==u->chart_key)return;
  u->chart_key=ck;
 }
 if(u->chart){
  unsigned series,j;
  for(series=0;series<3;series++){
   const N57Definition *def=&n57_definition[m->favorites[series]];
   lv_coord_t *points;
   if(!u->series[series])continue;
   points=lv_chart_get_y_array(u->chart,u->series[series]);
   for(j=0;j<N57_HISTORY;j++){
    if(j<N57_HISTORY-m->history_count)points[j]=LV_CHART_POINT_NONE;
    else {
     unsigned index=(m->history_head+N57_HISTORY-m->history_count+j-(N57_HISTORY-m->history_count))%N57_HISTORY;
     const N57Point *p=&m->history[index];
     points[j]=(p->valid&(1u<<series))?(lv_coord_t)((p->value[series]-def->min)*1000.0/(def->max-def->min)):LV_CHART_POINT_NONE;
    }
   }
  }
  lv_chart_refresh(u->chart);
 }
}
void n57_ui_fps(N57Ui *u,unsigned tenths)
{
 snprintf(u->fps_text,sizeof u->fps_text,"%u.%u fps",tenths/10u,tenths%10u);
 if(u->fps)lv_label_set_text(u->fps,u->fps_text);
}
void n57_ui_finish(N57Ui *u)
{
 if(u->screen){
  if(lv_scr_act()==u->screen)lv_scr_load(lv_obj_create(NULL));
  lv_obj_del(u->screen);u->screen=NULL;
 }
}
