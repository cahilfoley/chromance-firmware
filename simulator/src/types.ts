export interface RGB {
  r: number;
  g: number;
  b: number;
}

export function rgb(r: number, g: number, b: number): RGB {
  return { r, g, b };
}

export function rgbBlend(c1: RGB, c2: RGB, amount: number): RGB {
  // amount 0 = c1, amount 255 = c2
  const t = amount / 255;
  return {
    r: Math.round(c1.r + (c2.r - c1.r) * t),
    g: Math.round(c1.g + (c2.g - c1.g) * t),
    b: Math.round(c1.b + (c2.b - c1.b) * t),
  };
}

export function rgbScale(color: RGB, scale: number): RGB {
  return {
    r: Math.round((color.r * scale) / 255),
    g: Math.round((color.g * scale) / 255),
    b: Math.round((color.b * scale) / 255),
  };
}

export function rgbAdd(c1: RGB, c2: RGB): RGB {
  return {
    r: Math.min(255, c1.r + c2.r),
    g: Math.min(255, c1.g + c2.g),
    b: Math.min(255, c1.b + c2.b),
  };
}

export interface LEDCoordinate {
  x: number;
  y: number;
  globalIndex: number;
}

export enum StripOrientation {
  DownLeft = 0,
  Vertical = 1,
  DownRight = 2,
}

// Configuration constants matching the firmware
export const STRIP_COUNT = 40;
export const STRIP_LED_COUNT = 14;
export const TOTAL_LEDS = STRIP_COUNT * STRIP_LED_COUNT;
export const NODE_COUNT = 25;

// Christmas colors
export const christmasColors: RGB[] = [
  rgb(255, 0, 0),     // Red
  rgb(0, 255, 0),     // Green
  rgb(255, 255, 255), // White
  rgb(255, 200, 50),  // Gold
];

export const festivePulseColors: RGB[] = [
  rgb(255, 0, 0), // Red
  rgb(0, 255, 0), // Green
];

export const rainbowColors: RGB[] = [
  rgb(255, 0, 0),     // Red
  rgb(255, 255, 0),   // Yellow
  rgb(0, 255, 0),     // Green
  rgb(0, 255, 255),   // Cyan
  rgb(0, 0, 255),     // Blue
  rgb(255, 0, 255),   // Magenta
];
