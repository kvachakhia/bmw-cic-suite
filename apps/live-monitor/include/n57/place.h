#ifndef N57_PLACE_H
#define N57_PLACE_H
#include "core.h"
/* Position and speed that the CIC sends to its apps (CICFW_DATA_LOCATION and CICFW_DATA_SPEED), for the CSV log.
 * bytes is the raw Parcel. 0 = a value; -1 = none yet or not understood. */
int n57_place_position(const unsigned char *bytes,unsigned size,int32_t *lat,int32_t *lon); /* 2^32 = 360 degrees */
int n57_place_speed(const unsigned char *bytes,unsigned size,double *kmh);
/* Speed from two navigation fixes at least a second apart (the speed the CIC sends is not km/h).
   1 = *kmh is new; jumps over 300 km/h and gaps over 5 s start again. */
typedef struct { int32_t lat, lon; uint32_t at; int have, moving; double kmh;
 int have_v, g_new; double vx, vy, g_long, g_lat, raw; } N57Gps; /* g: forward and to the left, in g */
int n57_place_gps_speed(N57Gps *g,int32_t lat,int32_t lon,uint32_t now,double *kmh);
/* 0-100 and 100-200 km/h on each speed of the car. States: 0 waiting for a stop, 1 stopped and ready,
   2 timing. The crossings are placed between two samples. A drop of 5 km/h or 60 s end the run. */
void n57_sprint(N57Model *m,double kmh,uint32_t now);
/* Packets of the view for the collector: POS and SPEED. 1 = it was one of them. */
int n57_place_read(N57Model *m,const char *packet,uint32_t now);
#endif
