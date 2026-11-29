#ifndef GUARD_SHOP_CALLBACK_H
#define GUARD_SHOP_CALLBACK_H
/* Controller states return an s32; each takes its own view of the shop panel. */
typedef s32 (*ShopCallback)();
void Shop_SetControllerCallback(void *, ShopCallback);
#endif
