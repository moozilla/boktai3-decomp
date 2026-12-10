import { replayed } from '../observed.mjs';

// pilot-hresvelgr-dark-fang's pad input again (bank 0023), sampled by an observer of Hresvelgr's
// action state instead of the boss projection. Early in the fight Hresvelgr runs
// ActorAction_WaitThenChangeBehavior (entered from poll 1191 for 61 frames): on entry it requests
// animation 0x24, counts its action timer to 60, then starts action 1 with
// Hresvelgr_UpdateFlaggedMotionBurst. The input stops at poll 1205, 14 frames into it and before
// the bite's drain reaches Django's life (poll 1207: the source take's +75 drain is no longer
// allowed by the standards). Reviewed: observer hresvelgr-action-v1 from Django's first
// poll in 3588 at every change of Hresvelgr's health, animation, action words, action timer or
// callback, or Django's life (and every 60 polls), and at the close.
export default replayed({
  recipe: 'pilot-hresvelgr-dark-fang',
  id: 'hresvelgr-dark-fang-actions',
  title: 'Hresvelgr - Black Django\'s fight, its action states observed',
  observer: 'hresvelgr-action-v1',
  startScene: 3588,
  polls: 1205,
});
