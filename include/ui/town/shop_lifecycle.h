#ifndef GUARD_SHOP_LIFECYCLE_H
#define GUARD_SHOP_LIFECYCLE_H
#include "ui/town/shop.h"
#include "global.h"
s32 Shop_TickController(struct Shop *);
s32 Shop_DestroyController(struct Shop *);
s32 Shop_InitializeController(struct Shop *);
#include "ui/town/shop_tail.h"
/* Store the argument count without reading the unspecified upper-half padding. */
struct ShopScriptArgs {
    u32 purchased, sold;
};
struct ShopScriptCall {
    u32 argumentCount : 16;
    u32 reserved : 16;
    struct ShopScriptArgs *args;
};
#endif
