/* Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this software is freely
 * granted, provided that this notice is preserved.
 */
/* Adapted from newlib 1.8.2 s_atan.c; see docs/LIBM.md. */
// COMPILER: old_agbcc
// CFLAGS: -O2 -fno-builtin
#include "lib/libm/libm_compat.h"

static const double atanhi[] = {
          0.4636476090008061, /* 0x3FDDAC67, 0x0561BB4F */
          0.7853981633974483, /* 0x3FE921FB, 0x54442D18 */
           0.982793723247329, /* 0x3FEF730B, 0xD281F69B */
          1.5707963267948966, /* 0x3FF921FB, 0x54442D18 */
};

static const double atanlo[] = {
      2.2698777452961687e-17, /* 0x3C7A2B7F, 0x222F65E2 */
       3.061616997868383e-17, /* 0x3C81A626, 0x33145C07 */
      1.3903311031230998e-17, /* 0x3C700788, 0x7AF0CBBD */
       6.123233995736766e-17, /* 0x3C91A626, 0x33145C07 */
};

static const double aT[] = {
          0.3333333333333293, /* 0x3FD55555, 0x5555550D */
        -0.19999999999876483, /* 0xBFC99999, 0x9998EBC4 */
         0.14285714272503466, /* 0x3FC24924, 0x920083FF */
        -0.11111110405462356, /* 0xBFBC71C6, 0xFE231671 */
         0.09090887133436507, /* 0x3FB745CD, 0xC54C206E */
         -0.0769187620504483, /* 0xBFB3B0F2, 0xAF749A6D */
         0.06661073137387531, /* 0x3FB10D66, 0xA0D03D51 */
       -0.058335701337905735, /* 0xBFADDE2D, 0x52DEFD9A */
        0.049768779946159324, /* 0x3FA97B4B, 0x24760DEB */
       -0.036531572744216916, /* 0xBFA2B444, 0x2C6A6C2F */
        0.016285820115365782, /* 0x3F90AD3A, 0xE322DA11 */
};

static const double one = 1.0, huge = 1.0e300;

 double atan(double x)
{
 double w,s1,s2,z;
 __int32_t ix,hx,id;
 GET_HIGH_WORD(hx, x);
 ix = hx&0x7fffffff;
 if(ix>=0x44100000) {
     __uint32_t low;
     GET_LOW_WORD(low, x);
     if(ix>0x7ff00000||
  (ix==0x7ff00000&&(low!=0)))
  return x+x;
     if(hx>0) return atanhi[3]+atanlo[3];
     else return -atanhi[3]-atanlo[3];
 } if (ix < 0x3fdc0000) {
     if (ix < 0x3e200000) {
  if(huge+x>one) return x;
     }
     id = -1;
 } else {
 x = fabs(x);
 if (ix < 0x3ff30000) {
     if (ix < 0x3fe60000) {
  id = 0; x = (2.0*x-one)/(2.0+x);
     } else {
  id = 1; x = (x-one)/(x+one);
     }
 } else {
     if (ix < 0x40038000) {
  id = 2; x = (x-1.5)/(one+1.5*x);
     } else {
  id = 3; x = -1.0/x;
     }
 }}
 z = x*x;
 w = z*z;
 s1 = z*(aT[0]+w*(aT[2]+w*(aT[4]+w*(aT[6]+w*(aT[8]+w*aT[10])))));
 s2 = w*(aT[1]+w*(aT[3]+w*(aT[5]+w*(aT[7]+w*aT[9]))));
 if (id<0) return x - x*(s1+s2);
 else {
     z = atanhi[id] - ((x*(s1+s2) - atanlo[id]) - x);
     return (hx<0)? -z:z;
 }
}
