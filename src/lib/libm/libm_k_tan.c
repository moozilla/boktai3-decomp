/* Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this software is freely
 * granted, provided that this notice is preserved.
 */
/* Adapted from newlib 1.8.2 k_tan.c; see docs/LIBM.md. */
// COMPILER: old_agbcc
// CFLAGS: -O2 -fno-builtin
#include "lib/libm/libm_compat.h"

#define one (1.00000000000000000000e+00)
#define pio4 (7.85398163397448278999e-01)
#define pio4lo (3.06161699786838301793e-17)
extern const double __kernel_tan_T[];
 double __kernel_tan(double x, double y, int iy)
{
 double z,r,v,w,s;
 __int32_t ix,hx;
 GET_HIGH_WORD(hx, x);
 ix = hx&0x7fffffff;
 if(ix<0x3e300000)
     {if((int)x==0) {
         __uint32_t low;
  GET_LOW_WORD(low, x);
  if(((ix|low)|(iy+1))==0) return one/fabs(x);
  else return (iy==1)? x: -one/x;
     }
     }
 if(ix>=0x3FE59428) {
     if(hx<0) {x = -x; y = -y;}
     z = pio4-x;
     w = pio4lo-y;
     x = z+w; y = 0.0;
 }
 z = x*x;
 w = z*z;
 r = __kernel_tan_T[1]+w*(__kernel_tan_T[3]+w*(__kernel_tan_T[5]+w*(__kernel_tan_T[7]+w*(__kernel_tan_T[9]+w*__kernel_tan_T[11]))));
 v = z*(__kernel_tan_T[2]+w*(__kernel_tan_T[4]+w*(__kernel_tan_T[6]+w*(__kernel_tan_T[8]+w*(__kernel_tan_T[10]+w*__kernel_tan_T[12])))));
 s = z*x;
 r = y + z*(s*(r+v)+y);
 r += __kernel_tan_T[0]*s;
 w = x+r;
 if(ix>=0x3FE59428) {
     v = (double)iy;
     return (double)(1-((hx>>30)&2))*(v-2.0*(x-(w*w/(w+v)-r)));
 }
 if(iy==1) return w;
 else {
     double a,t;
     z = w;
     SET_LOW_WORD(z, 0);
     v = r-(z - x);
     t = a = -1.0/w;
     SET_LOW_WORD(t, 0);
     s = 1.0+t*z;
     return t+a*(s+t*v);
 }
}
