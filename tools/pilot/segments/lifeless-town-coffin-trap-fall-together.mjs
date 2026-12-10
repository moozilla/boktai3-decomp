import { trapFall } from './lifeless-town-coffin-trap-fall.mjs';

// See lifeless-town-coffin-trap-fall.mjs: Django parks by the west edge of the trap at (4,3)
// and steps into its box when the roaming coffin arms it, so both fall (state 7).
export default trapFall({ together: true });
