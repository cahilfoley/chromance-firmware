import { LEDCoordinate, StripOrientation, STRIP_COUNT, STRIP_LED_COUNT, NODE_COUNT } from './types';

interface NodeConfig {
  stripIndexes: number[];
  borderNode: boolean;
  row: number;
  column: number;
}

interface StripConfig {
  channelIndex: number;
  topNodeIndex: number;
  bottomNodeIndex: number;
  topLEDIndex: number;
  bottomLEDIndex: number;
  row: number;
  column: number;
  orientation: StripOrientation;
}

// Channel lengths and offsets
const lengths = [154, 168, 84, 154];
const channelOffsets = [
  0,
  lengths[0],
  lengths[0] + lengths[1],
  lengths[0] + lengths[1] + lengths[2],
];

const headof = (s: number) => (s - 1) * 14;
const tailof = (s: number) => headof(s) + 13;

// Node connections from firmware
const nodeConnections: NodeConfig[] = [
  { stripIndexes: [-1, -1, 1, -1, 0, -1], borderNode: true, row: 0, column: 5 },
  { stripIndexes: [-1, -1, 3, -1, 2, -1], borderNode: true, row: 0, column: 3 },
  { stripIndexes: [-1, -1, 5, -1, 4, -1], borderNode: true, row: 0, column: 1 },

  { stripIndexes: [-1, 0, 6, 12, -1, -1], borderNode: true, row: 1, column: 6 },
  { stripIndexes: [-1, 2, 8, 14, 7, 1], borderNode: false, row: 1, column: 4 },
  { stripIndexes: [-1, 4, 10, 16, 9, 3], borderNode: false, row: 1, column: 2 },
  { stripIndexes: [-1, -1, -1, 18, 11, 5], borderNode: true, row: 1, column: 0 },

  { stripIndexes: [-1, 7, -1, 13, -1, 6], borderNode: false, row: 2, column: 5 },
  { stripIndexes: [-1, 9, -1, 15, -1, 8], borderNode: false, row: 2, column: 3 },
  { stripIndexes: [-1, 11, -1, 17, -1, 10], borderNode: false, row: 2, column: 1 },

  { stripIndexes: [12, -1, 19, -1, -1, -1], borderNode: true, row: 3, column: 6 },
  { stripIndexes: [14, -1, 21, -1, 20, -1], borderNode: false, row: 3, column: 4 },
  { stripIndexes: [16, -1, 23, -1, 22, -1], borderNode: false, row: 3, column: 2 },
  { stripIndexes: [18, -1, -1, -1, 24, -1], borderNode: true, row: 3, column: 0 },

  { stripIndexes: [13, 20, 25, 29, -1, 19], borderNode: true, row: 4, column: 5 },
  { stripIndexes: [15, 22, 27, 31, 26, 21], borderNode: false, row: 4, column: 3 },
  { stripIndexes: [17, 24, -1, 33, 28, 23], borderNode: true, row: 4, column: 1 },

  { stripIndexes: [-1, 26, -1, 30, -1, 25], borderNode: false, row: 5, column: 4 },
  { stripIndexes: [-1, 28, -1, 32, -1, 27], borderNode: false, row: 5, column: 2 },

  { stripIndexes: [29, -1, 34, -1, -1, -1], borderNode: true, row: 6, column: 5 },
  { stripIndexes: [31, -1, 36, -1, 35, -1], borderNode: false, row: 6, column: 3 },
  { stripIndexes: [33, -1, -1, -1, 37, -1], borderNode: true, row: 6, column: 1 },

  { stripIndexes: [30, 35, 38, -1, -1, 34], borderNode: true, row: 7, column: 4 },
  { stripIndexes: [32, 37, -1, -1, 39, 36], borderNode: true, row: 7, column: 2 },

  { stripIndexes: [-1, 39, -1, -1, -1, 38], borderNode: true, row: 8, column: 3 },
];

// Strip configurations from firmware
const stripConfigs: StripConfig[] = [
  { channelIndex: 2, topNodeIndex: 0, bottomNodeIndex: 3, topLEDIndex: headof(3), bottomLEDIndex: tailof(3), row: 0, column: 5, orientation: StripOrientation.DownRight },
  { channelIndex: 2, topNodeIndex: 0, bottomNodeIndex: 4, topLEDIndex: tailof(2), bottomLEDIndex: headof(2), row: 0, column: 4, orientation: StripOrientation.DownLeft },
  { channelIndex: 1, topNodeIndex: 1, bottomNodeIndex: 4, topLEDIndex: headof(10), bottomLEDIndex: tailof(10), row: 0, column: 3, orientation: StripOrientation.DownRight },
  { channelIndex: 1, topNodeIndex: 1, bottomNodeIndex: 5, topLEDIndex: tailof(9), bottomLEDIndex: headof(9), row: 0, column: 2, orientation: StripOrientation.DownLeft },
  { channelIndex: 1, topNodeIndex: 2, bottomNodeIndex: 5, topLEDIndex: headof(4), bottomLEDIndex: tailof(4), row: 0, column: 1, orientation: StripOrientation.DownRight },
  { channelIndex: 1, topNodeIndex: 2, bottomNodeIndex: 6, topLEDIndex: tailof(3), bottomLEDIndex: headof(3), row: 0, column: 0, orientation: StripOrientation.DownLeft },

  { channelIndex: 2, topNodeIndex: 3, bottomNodeIndex: 7, topLEDIndex: tailof(6), bottomLEDIndex: headof(6), row: 1, column: 5, orientation: StripOrientation.DownLeft },
  { channelIndex: 3, topNodeIndex: 4, bottomNodeIndex: 7, topLEDIndex: tailof(11), bottomLEDIndex: headof(11), row: 1, column: 4, orientation: StripOrientation.DownRight },
  { channelIndex: 1, topNodeIndex: 4, bottomNodeIndex: 8, topLEDIndex: headof(11), bottomLEDIndex: tailof(11), row: 1, column: 3, orientation: StripOrientation.DownLeft },
  { channelIndex: 1, topNodeIndex: 5, bottomNodeIndex: 8, topLEDIndex: tailof(8), bottomLEDIndex: headof(8), row: 1, column: 2, orientation: StripOrientation.DownRight },
  { channelIndex: 1, topNodeIndex: 5, bottomNodeIndex: 9, topLEDIndex: headof(12), bottomLEDIndex: tailof(12), row: 1, column: 1, orientation: StripOrientation.DownLeft },
  { channelIndex: 0, topNodeIndex: 6, bottomNodeIndex: 9, topLEDIndex: tailof(11), bottomLEDIndex: headof(11), row: 1, column: 0, orientation: StripOrientation.DownRight },

  { channelIndex: 2, topNodeIndex: 3, bottomNodeIndex: 10, topLEDIndex: headof(4), bottomLEDIndex: tailof(4), row: 2, column: 6, orientation: StripOrientation.Vertical },
  { channelIndex: 3, topNodeIndex: 7, bottomNodeIndex: 14, topLEDIndex: tailof(10), bottomLEDIndex: headof(10), row: 2, column: 5, orientation: StripOrientation.Vertical },
  { channelIndex: 2, topNodeIndex: 4, bottomNodeIndex: 11, topLEDIndex: tailof(1), bottomLEDIndex: headof(1), row: 2, column: 4, orientation: StripOrientation.Vertical },
  { channelIndex: 1, topNodeIndex: 8, bottomNodeIndex: 15, topLEDIndex: tailof(7), bottomLEDIndex: headof(7), row: 2, column: 3, orientation: StripOrientation.Vertical },
  { channelIndex: 1, topNodeIndex: 5, bottomNodeIndex: 12, topLEDIndex: headof(5), bottomLEDIndex: tailof(5), row: 2, column: 2, orientation: StripOrientation.Vertical },
  { channelIndex: 0, topNodeIndex: 9, bottomNodeIndex: 16, topLEDIndex: tailof(10), bottomLEDIndex: headof(10), row: 2, column: 1, orientation: StripOrientation.Vertical },
  { channelIndex: 1, topNodeIndex: 6, bottomNodeIndex: 13, topLEDIndex: tailof(2), bottomLEDIndex: headof(2), row: 2, column: 0, orientation: StripOrientation.Vertical },

  { channelIndex: 2, topNodeIndex: 10, bottomNodeIndex: 14, topLEDIndex: headof(5), bottomLEDIndex: tailof(5), row: 3, column: 5, orientation: StripOrientation.DownLeft },
  { channelIndex: 3, topNodeIndex: 11, bottomNodeIndex: 14, topLEDIndex: tailof(4), bottomLEDIndex: headof(4), row: 3, column: 4, orientation: StripOrientation.DownRight },
  { channelIndex: 3, topNodeIndex: 11, bottomNodeIndex: 15, topLEDIndex: headof(5), bottomLEDIndex: tailof(5), row: 3, column: 3, orientation: StripOrientation.DownLeft },
  { channelIndex: 0, topNodeIndex: 12, bottomNodeIndex: 15, topLEDIndex: headof(5), bottomLEDIndex: tailof(5), row: 3, column: 2, orientation: StripOrientation.DownRight },
  { channelIndex: 0, topNodeIndex: 12, bottomNodeIndex: 16, topLEDIndex: tailof(4), bottomLEDIndex: headof(4), row: 3, column: 1, orientation: StripOrientation.DownLeft },
  { channelIndex: 1, topNodeIndex: 13, bottomNodeIndex: 16, topLEDIndex: tailof(1), bottomLEDIndex: headof(1), row: 3, column: 0, orientation: StripOrientation.DownRight },

  { channelIndex: 3, topNodeIndex: 14, bottomNodeIndex: 17, topLEDIndex: tailof(9), bottomLEDIndex: headof(9), row: 4, column: 3, orientation: StripOrientation.DownLeft },
  { channelIndex: 0, topNodeIndex: 15, bottomNodeIndex: 17, topLEDIndex: headof(6), bottomLEDIndex: tailof(6), row: 4, column: 2, orientation: StripOrientation.DownRight },
  { channelIndex: 1, topNodeIndex: 15, bottomNodeIndex: 18, topLEDIndex: tailof(6), bottomLEDIndex: headof(6), row: 4, column: 1, orientation: StripOrientation.DownLeft },
  { channelIndex: 0, topNodeIndex: 16, bottomNodeIndex: 18, topLEDIndex: tailof(9), bottomLEDIndex: headof(9), row: 4, column: 0, orientation: StripOrientation.DownRight },

  { channelIndex: 3, topNodeIndex: 14, bottomNodeIndex: 19, topLEDIndex: tailof(3), bottomLEDIndex: headof(3), row: 5, column: 4, orientation: StripOrientation.Vertical },
  { channelIndex: 3, topNodeIndex: 17, bottomNodeIndex: 22, topLEDIndex: tailof(8), bottomLEDIndex: headof(8), row: 5, column: 3, orientation: StripOrientation.Vertical },
  { channelIndex: 3, topNodeIndex: 15, bottomNodeIndex: 20, topLEDIndex: headof(6), bottomLEDIndex: tailof(6), row: 5, column: 2, orientation: StripOrientation.Vertical },
  { channelIndex: 0, topNodeIndex: 18, bottomNodeIndex: 23, topLEDIndex: tailof(8), bottomLEDIndex: headof(8), row: 5, column: 1, orientation: StripOrientation.Vertical },
  { channelIndex: 0, topNodeIndex: 16, bottomNodeIndex: 21, topLEDIndex: tailof(3), bottomLEDIndex: headof(3), row: 5, column: 0, orientation: StripOrientation.Vertical },

  { channelIndex: 3, topNodeIndex: 19, bottomNodeIndex: 22, topLEDIndex: tailof(2), bottomLEDIndex: headof(2), row: 6, column: 3, orientation: StripOrientation.DownLeft },
  { channelIndex: 3, topNodeIndex: 20, bottomNodeIndex: 22, topLEDIndex: headof(7), bottomLEDIndex: tailof(7), row: 6, column: 2, orientation: StripOrientation.DownRight },
  { channelIndex: 0, topNodeIndex: 20, bottomNodeIndex: 23, topLEDIndex: headof(7), bottomLEDIndex: tailof(7), row: 6, column: 1, orientation: StripOrientation.DownLeft },
  { channelIndex: 0, topNodeIndex: 21, bottomNodeIndex: 23, topLEDIndex: tailof(2), bottomLEDIndex: headof(2), row: 6, column: 0, orientation: StripOrientation.DownRight },

  { channelIndex: 3, topNodeIndex: 22, bottomNodeIndex: 24, topLEDIndex: tailof(1), bottomLEDIndex: headof(1), row: 7, column: 1, orientation: StripOrientation.DownLeft },
  { channelIndex: 0, topNodeIndex: 23, bottomNodeIndex: 24, topLEDIndex: tailof(1), bottomLEDIndex: headof(1), row: 7, column: 0, orientation: StripOrientation.DownRight },
];

export class Node {
  index: number;
  strips: (Strip | null)[] = [null, null, null, null, null, null];
  borderNode: boolean;
  row: number;
  column: number;
  x: number;
  y: number;

  constructor(index: number) {
    this.index = index;
    const config = nodeConnections[index];
    this.row = config.row;
    this.column = config.column;
    this.borderNode = config.borderNode;
    this.x = this.column * (STRIP_LED_COUNT + 1);
    this.y = this.row * (STRIP_LED_COUNT + 1);
  }

  getStripCount(): number {
    return this.strips.filter(s => s !== null).length;
  }
}

export class Strip {
  index: number;
  length = STRIP_LED_COUNT;
  channel: number;
  row: number;
  column: number;
  orientation: StripOrientation;
  ledCoordinates: LEDCoordinate[] = [];
  topNode!: Node;
  bottomNode!: Node;

  private stripStartLED: number;
  private stripEndLED: number;

  constructor(index: number) {
    this.index = index;
    const config = stripConfigs[index];
    this.row = config.row;
    this.column = config.column;
    this.orientation = config.orientation;
    this.channel = config.channelIndex;

    const channelOffset = channelOffsets[this.channel];
    this.stripStartLED = channelOffset + config.topLEDIndex;
    this.stripEndLED = channelOffset + config.bottomLEDIndex;
  }

  calculateLEDPositions(): void {
    for (let i = 0; i < STRIP_LED_COUNT; i++) {
      const coord = this.getLEDCoordinates(i);
      const ledIndex = Math.round(
        this.stripEndLED + (this.stripStartLED - this.stripEndLED) * (i / (this.length - 1))
      );
      this.ledCoordinates[i] = { x: coord.x, y: coord.y, globalIndex: ledIndex };
    }
  }

  private getLEDCoordinates(stripIndex: number): { x: number; y: number } {
    let x: number, y: number;

    if (this.orientation === StripOrientation.Vertical) {
      x = this.bottomNode.x;
      y = this.topNode.y + (this.length - stripIndex) * 2;
    } else if (this.orientation === StripOrientation.DownRight) {
      x = this.topNode.x + this.length - stripIndex;
      y = this.bottomNode.y - stripIndex - 1;
    } else {
      // DownLeft
      x = this.bottomNode.x + stripIndex + 1;
      y = this.bottomNode.y - stripIndex - 1;
    }

    return { x, y };
  }
}

export class Graph {
  strips: Strip[] = [];
  nodes: Node[] = [];

  // Cube nodes for cube animations
  cubeNodes = [7, 8, 9, 11, 12, 17, 18];
  starburstNode = 15;

  constructor() {
    // Create all strips
    for (let i = 0; i < STRIP_COUNT; i++) {
      this.strips.push(new Strip(i));
    }

    // Create all nodes
    for (let i = 0; i < NODE_COUNT; i++) {
      this.nodes.push(new Node(i));
    }

    // Link strips to nodes
    for (let i = 0; i < STRIP_COUNT; i++) {
      const config = stripConfigs[i];
      this.strips[i].topNode = this.nodes[config.topNodeIndex];
      this.strips[i].bottomNode = this.nodes[config.bottomNodeIndex];
    }

    // Link nodes to strips
    for (let i = 0; i < NODE_COUNT; i++) {
      const config = nodeConnections[i];
      for (let dir = 0; dir < 6; dir++) {
        const stripIndex = config.stripIndexes[dir];
        if (stripIndex >= 0) {
          this.nodes[i].strips[dir] = this.strips[stripIndex];
        }
      }
    }

    // Calculate LED positions
    for (const strip of this.strips) {
      strip.calculateLEDPositions();
    }
  }
}

export const graph = new Graph();
