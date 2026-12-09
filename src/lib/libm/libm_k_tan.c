/* Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this software is freely
 * granted, provided that this notice is preserved.
 */
/* Adapted from newlib 1.8.2 k_tan.c; see docs/LIBM.md. */
// COMPILER: old_agbcc
// CFLAGS: -O2 -fno-builtin
#include "lib/libm/libm_compat.h"

static const double
one = 1.00000000000000000000e+00,
pio4 = 7.85398163397448278999e-01,
pio4lo = 3.06161699786838301793e-17;
static const double T[] = {
  0.3333333333333341, /* 0x3FD55555, 0x55555563 */
  0.13333333333320124, /* 0x3FC11111, 0x1110FE7A */
  0.05396825397622605, /* 0x3FABA1BA, 0x1BB341FE */
  0.021869488294859542, /* 0x3F9664F4, 0x8406D637 */
  0.0088632398235993, /* 0x3F8226E3, 0xE96E8493 */
  0.0035920791075913124, /* 0x3F6D6D22, 0xC9560328 */
  0.0014562094543252903, /* 0x3F57DBC8, 0xFEE08315 */
  0.0005880412408202641, /* 0x3F4344D8, 0xF2F26501 */
  0.0002464631348184699, /* 0x3F3026F7, 0x1A8D1068 */
  7.817944429395571e-05, /* 0x3F147E88, 0xA03792A6 */
  7.140724913826082e-05, /* 0x3F12B80F, 0x32F0A7E9 */
  -1.8558637485527546e-05, /* 0xBEF375CB, 0xDB605373 */
  2.590730518636337e-05, /* 0x3EFB2A70, 0x74BF7AD4 */
};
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
 r = T[1]+w*(T[3]+w*(T[5]+w*(T[7]+w*(T[9]+w*T[11]))));
 v = z*(T[2]+w*(T[4]+w*(T[6]+w*(T[8]+w*(T[10]+w*T[12])))));
 s = z*x;
 r = y + z*(s*(r+v)+y);
 r += T[0]*s;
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
