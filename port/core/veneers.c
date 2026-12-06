/* Thumb-to-IWRAM ARM call veneers become ordinary C calls in the source port. */
void AnimSprite_RenderProjectedListArm(void);
void AnimSprite_RenderCameraRelativeListArm(void);
void AnimSprite_RenderFlaggedListArm(void);
void AnimSprite_RenderOverlayListArm(void);
void sub_08219624(void) { AnimSprite_RenderProjectedListArm(); }
void sub_0821964C(void) { AnimSprite_RenderCameraRelativeListArm(); }
void sub_08219674(void) { AnimSprite_RenderFlaggedListArm(); }
void sub_0821969C(void) { AnimSprite_RenderOverlayListArm(); }
