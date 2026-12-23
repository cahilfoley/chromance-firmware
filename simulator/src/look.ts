// How the wall looks, shared by the live simulator (renderer.ts) and the snapshot tool (scripts/snapshot.ts).
// Lengths are in strips.

/** Space around the wall. */
export const MARGIN = 0.55
export const TUBE_HALF_WIDTH = 0.032
export const JOINT_RADIUS = 0.085
/** Distance from the LEDs to the wall. Smaller gives tighter, brighter spots. */
export const STANDOFF = 0.085
/** How far each LED's light is drawn before it is too dim to matter. */
export const REACH = 1.1
/** How bright the LEDs look compared with the room. */
export const EXPOSURE = 6
/** The LED driver applies about this gamma on top of the animation's colours. */
export const LED_GAMMA = 2.8
/** Light that has bounced around between wall and tube, which spreads much wider than direct light. */
export const BOUNCE = 0.012
