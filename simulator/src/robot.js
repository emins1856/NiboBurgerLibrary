/*
 * NiboBurgerLib simulator: the robot and its world. BSD licence, see LICENSE.
 *
 * Motors, wheels, sensors and floor are simple models. Positions of the sensors
 * and their sensitivity are ASSUMED, because the manual does not give them. The
 * defaults of the motors are assumed, too. RobotTest measures the real ones.
 *
 * Lengths in mm, angles in radians, x to the right, y up, left turns positive.
 */
(function (root) {
'use strict';
const { Avr, registers: R } = root.Nibo;

const CLOCK = 15e6;
const STEP = 15000; // cycles between two steps of the model: 1 ms

const DEFAULTS = {
    topSpeedLeft: 110, topSpeedRight: 105, // encoder ticks per second at full power
    frictionLeft: 120, frictionRight: 120, // power 0 to 1022 at which a wheel starts
    timeConstant: 60,      // ms
    ticksPerMeter: 705,    // nominal values of the original library
    ticksPerTurn: 500,
    slip: 0,               // percent of the distance that is lost, random
    noise: 1,              // sensor noise in ADC steps
    battery: 4900,         // mV, 4 NiMH cells
    irAt30mm: 100          // reading of an infrared sensor at a wall 30 mm away
};

// Assumed places relative to the middle of the axle: ahead, left, direction.
const FRONT = {
    FLL: { channel: 5, port: 2, bit: 2, ahead: 45, left: 50, angle: Math.PI / 4 },
    FL: { channel: 0, port: 2, bit: 4, ahead: 50, left: 30, angle: 0 },
    FR: { channel: 1, port: 2, bit: 5, ahead: 50, left: -30, angle: 0 },
    FRR: { channel: 7, port: 2, bit: 3, ahead: 45, left: -50, angle: -Math.PI / 4 }
};
// Coloured light sources: the left brick is blue, the middle green, the right red.
const FLOOR = {
    BL: { channel: 2, port: 2, bit: 6, ahead: 40, left: 15, colour: 2, white: 512 },
    BC: { channel: 6, port: 1, bit: 0, ahead: 40, left: 0, colour: 1, white: 768 },
    BR: { channel: 3, port: 2, bit: 7, ahead: 40, left: -15, colour: 0, white: 512 }
};
const RADIUS = 63; // half of the width
const KEYS = [1000, 420, 600, 335, 700, 363, 505, 290]; // readings for the 8 combinations

/* Repeatable random numbers, so that every run can be repeated exactly. */
function randomizer(seed) {
    return () => {
        seed = seed + 0x6d2b79f5 | 0;
        let t = Math.imul(seed ^ seed >>> 15, 1 | seed);
        t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t;
        return ((t ^ t >>> 14) >>> 0) / 4294967296;
    };
}

/* The floor is a picture with 2 mm per point. Walls are lines. */
class World {
    constructor(width = 1600, height = 1200) {
        this.scale = 2;
        this.resize(width, height);
        this.start = { x: 200, y: 200, heading: 0 };
        this.lights = []; // infrared light sources {x, y, power}
    }
    resize(width, height) {
        Object.assign(this, { width, height, columns: Math.ceil(width / 2), rows: Math.ceil(height / 2) });
        this.floor = new Uint8Array(this.columns * this.rows * 3).fill(255);
        this.walls = [];
        this.border();
    }
    border() {
        const { width: w, height: h } = this;
        this.walls.push([0, 0, w, 0], [w, 0, w, h], [w, h, 0, h], [0, h, 0, 0]);
    }
    box(x, y, width, height) {
        this.walls.push([x, y, x + width, y], [x + width, y, x + width, y + height],
            [x + width, y + height, x, y + height], [x, y + height, x, y]);
        return this;
    }
    paint(x0, y0, x1, y1, inside, colour) {
        const s = this.scale;
        for (let row = Math.max(0, Math.floor(y0 / s)); row < Math.min(this.rows, Math.ceil(y1 / s)); ++row) {
            for (let column = Math.max(0, Math.floor(x0 / s)); column < Math.min(this.columns, Math.ceil(x1 / s)); ++column) {
                if (inside((column + 0.5) * s, (row + 0.5) * s)) this.floor.set(colour, (row * this.columns + column) * 3);
            }
        }
        return this;
    }
    rectangle(x, y, width, height, colour = [10, 10, 10]) {
        return this.paint(x, y, x + width, y + height, () => true, colour);
    }
    line(points, width = 19, colour = [10, 10, 10]) {
        const half = width / 2;
        for (let i = 0; i + 1 < points.length || i === 0; ++i) {
            const [ax, ay] = points[i], [bx, by] = points[i + 1] || points[i];
            const dx = bx - ax, dy = by - ay, length = dx * dx + dy * dy || 1;
            this.paint(Math.min(ax, bx) - half, Math.min(ay, by) - half, Math.max(ax, bx) + half, Math.max(ay, by) + half,
                (x, y) => {
                    const t = Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / length));
                    return Math.hypot(x - ax - t * dx, y - ay - t * dy) <= half;
                }, colour);
        }
        return this;
    }
    /* Brightness 0 to 1 of one colour, averaged over a spot of about 6 mm below a sensor. */
    brightness(x, y, colour) {
        // Interpolate between the points of the picture, so that edges are not steps.
        const point = (column, row) => column < 0 || row < 0 || column >= this.columns || row >= this.rows ? 0 :
            this.floor[(row * this.columns + column) * 3 + colour];
        let sum = 0;
        for (let j = -1; j <= 1; ++j) {
            for (let i = -1; i <= 1; ++i) {
                const px = (x + 2 * i) / this.scale - 0.5, py = (y + 2 * j) / this.scale - 0.5;
                const column = Math.floor(px), row = Math.floor(py), u = px - column, v = py - row;
                sum += (point(column, row) * (1 - u) + point(column + 1, row) * u) * (1 - v) +
                    (point(column, row + 1) * (1 - u) + point(column + 1, row + 1) * u) * v;
            }
        }
        return sum / (9 * 255);
    }
    /* Distance to the next wall or robot in a direction. */
    ray(x, y, angle, others = []) {
        const dx = Math.cos(angle), dy = Math.sin(angle);
        let best = Infinity;
        for (const [ax, ay, bx, by] of this.walls) {
            const wx = bx - ax, wy = by - ay, area = dx * wy - dy * wx;
            if (Math.abs(area) < 1e-9) continue;
            const t = ((ax - x) * wy - (ay - y) * wx) / area, u = ((ax - x) * dy - (ay - y) * dx) / area;
            if (t > 0 && t < best && u >= 0 && u <= 1) best = t;
        }
        for (const other of others) {
            const ox = other.x - x, oy = other.y - y, along = ox * dx + oy * dy;
            const square = RADIUS * RADIUS - (ox * ox + oy * oy - along * along);
            if (square > 0 && along > 0) best = Math.min(best, Math.max(0, along - Math.sqrt(square)));
        }
        return best;
    }
    /* Distance from a point to the nearest wall. */
    clearance(x, y) {
        let best = Infinity;
        for (const [ax, ay, bx, by] of this.walls) {
            const dx = bx - ax, dy = by - ay;
            const t = Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy || 1)));
            best = Math.min(best, Math.hypot(x - ax - t * dx, y - ay - t * dy));
        }
        return best;
    }
}

class Wheel {
    constructor(bit) { this.bit = bit; this.reset(); }
    reset() { this.speed = this.position = this.half = 0; }
}

class Robot {
    constructor(world, settings = {}) {
        this.world = world;
        this.settings = { ...DEFAULTS, ...settings };
        this.others = [];
        this.cpu = new Avr();
        this.cpu.analog = (channel, reference) => this.measure(channel, reference);
        this.wheels = [new Wheel(2), new Wheel(3)];
        this.keys = 0;          // buttons held: 1 A, 2 B, 4 C
        this.held = -1;         // wheel held by hand: 0 left, 1 right, 2 both
        this.serial = '';
        this.cpu.onSerial = byte => { this.serial += String.fromCharCode(byte); };
        this.place(world.start.x, world.start.y, world.start.heading);
        this.restart();
    }
    load(bytes) { this.cpu.load(bytes); this.restart(); }
    restart() {
        this.cpu.reset();
        for (const wheel of this.wheels) wheel.reset();
        this.random = randomizer(1);
        this.time = 0;          // ms since the reset
        this.offset = this.cpu.cycles;
        this.travelled = 0;
        this.blocked = false;
        this.lifted = false;
        this.serial = '';
    }
    place(x, y, heading) { Object.assign(this, { x, y, heading }); }
    leds() { return [1, 2, 3, 4].map(bit => this.cpu.pin(1, bit) === 1 && !!(this.cpu.data[R.DDRB] & 1 << bit)); }
    at(sensor) {
        const c = Math.cos(this.heading), s = Math.sin(this.heading);
        return [this.x + sensor.ahead * c - sensor.left * s, this.y + sensor.ahead * s + sensor.left * c];
    }

    /* Enable lines are low active outputs. */
    lit(sensor) {
        const base = R.PORTA - 3 * sensor.port, mask = 1 << sensor.bit;
        return !!(this.cpu.data[base - 1] & mask) && !(this.cpu.data[base] & mask);
    }

    measure(channel, reference) {
        const battery = this.settings.battery;
        const volts = reference === 1 ? battery / 1000 : 2.56;
        if (channel === 0x1e) return 1.22 / volts * 1024;
        if (channel === 0x1f || channel > 7) return 0;
        if (channel === 4) return KEYS[this.keys];
        let value = 40 + (this.random() - 0.5) * 2 * this.settings.noise; // some light from outside
        for (const sensor of Object.values(FRONT)) if (sensor.channel === channel) return value + this.infrared(sensor);
        for (const [name, sensor] of Object.entries(FLOOR)) {
            if (sensor.channel !== channel || this.lifted) continue;
            const [x, y] = this.at(sensor);
            if (this.lit(sensor)) value += 5 + this.world.brightness(x, y, sensor.colour) * (sensor.white - 5);
            // The outer sensors also see the light of the middle one.
            if (name !== 'BC' && this.lit(FLOOR.BC)) value += 5 + this.world.brightness(x, y, 1) * 75;
        }
        return value;
    }
    infrared(sensor) {
        const [x, y] = this.at(sensor), angle = this.heading + sensor.angle;
        let light = 0;
        const limit = this.world.ray(x, y, angle, this.others);
        if (this.lit(sensor)) light += limit < 12 ? 600 : Math.min(600, this.settings.irAt30mm * 900 / (limit * limit));
        // Light of other robots and lamps, if it comes from ahead and nothing is in between.
        const receive = (sx, sy, power, facing) => {
            const distance = Math.max(20, Math.hypot(sx - x, sy - y)), direction = Math.atan2(sy - y, sx - x);
            const own = Math.cos(direction - angle), his = facing === null ? 1 : Math.cos(direction + Math.PI - facing);
            if (own < 0.5 || his < 0.5 || this.world.ray(x, y, direction) < distance) return;
            light += power * own * his / (distance * distance);
        };
        for (const other of this.others) {
            for (const source of Object.values(FRONT)) {
                if (other.lit(source)) receive(...other.at(source), this.settings.irAt30mm * 36000, other.heading + source.angle);
            }
        }
        for (const lamp of this.world.lights) receive(lamp.x, lamp.y, lamp.power, null);
        return light;
    }

    /* What a sensor would read with its own light. Front: ADC steps, floor: 0 to 1. For displays. */
    reflection(name) {
        const front = FRONT[name], sensor = front || FLOOR[name], [x, y] = this.at(sensor);
        if (!front) return this.lifted ? 0 : this.world.brightness(x, y, sensor.colour);
        const length = Math.max(12, this.world.ray(x, y, this.heading + sensor.angle, this.others));
        return Math.min(600, this.settings.irAt30mm * 900 / (length * length));
    }

    /* Advance the program and then the model by one millisecond. */
    step() {
        ++this.time;
        this.cpu.run(this.offset + this.time * STEP);
        const s = this.settings, moved = [0, 0];
        this.wheels.forEach((wheel, side) => {
            const direction = this.cpu.output(3, side ? 7 : 6), forward = side ? direction : !direction;
            const power = this.cpu.lowShare(side ? 5 : 4) * 1022;
            const friction = side ? s.frictionRight : s.frictionLeft, top = side ? s.topSpeedRight : s.topSpeedLeft;
            let goal = power > friction ? top * (power - friction) / (1022 - friction) * s.battery / 4900 : 0;
            if (!forward) goal = -goal;
            // Without power the bridge shorts the motor, which brakes it.
            wheel.speed += (goal - wheel.speed) / (power ? s.timeConstant : Math.min(25, s.timeConstant));
            if (this.held === side || this.held === 2) wheel.speed = 0;
            moved[side] = wheel.speed / 1000;
        });
        this.drive(moved);
        this.wheels.forEach((wheel, side) => {
            wheel.position += moved[side];
            const half = Math.floor(wheel.position * 2); // one period of the signal is one tick
            if (half !== wheel.half) {
                wheel.half = half;
                this.cpu.drive(3, wheel.bit, !(half & 1));
            }
        });
    }

    drive(moved) {
        if (this.lifted) return;
        const s = this.settings;
        const [left, right] = moved.map(ticks => ticks * (1 - s.slip / 100 * 2 * this.random()));
        const way = (left + right) * 500 / s.ticksPerMeter, turn = (right - left) * 2 * Math.PI / s.ticksPerTurn;
        const middle = this.heading + turn / 2;
        const x = this.x + way * Math.cos(middle), y = this.y + way * Math.sin(middle);
        const room = (px, py) => Math.min(this.world.clearance(px, py) - RADIUS,
            ...this.others.map(other => Math.hypot(other.x - px, other.y - py) - 2 * RADIUS));
        const before = room(this.x, this.y), after = room(x, y);
        this.blocked = after < 0 && after < before - 1e-9;
        if (this.blocked) { // the wheels stand still at the wall
            moved[0] = moved[1] = 0;
            for (const wheel of this.wheels) wheel.speed = 0;
            return;
        }
        this.x = x;
        this.y = y;
        this.heading += turn;
        this.travelled += Math.abs(way);
    }

    run(ms) { for (let i = 0; i < ms && !this.cpu.stopped; ++i) this.step(); }
}

/* Several robots in one world see each other. */
function meet(...robots) {
    for (const robot of robots) robot.others = robots.filter(other => other !== robot);
}

/* Colours of the NIBO colour card: hue, saturation and brightness from color.h. */
function card(hsv) {
    const h = (hsv >> 16) / 256 * 6, s = (hsv >> 8 & 255) / 255, v = hsv & 255;
    const channel = n => { const k = (n + h) % 6; return Math.round(v - v * s * Math.max(0, Math.min(k, 4 - k, 1))); };
    return [channel(5), channel(3), channel(1)];
}
const CARD = { red: card(0xfff4b7), green: card(0x3acfaa), blue: card(0x8ab558), yellow: card(0x0cebfc), black: [10, 10, 10] };

function oval(x, y, straight, radius) {
    const points = [[x, y], [x + straight, y]];
    for (let i = 1; i <= 40; ++i) points.push([x + straight + radius * Math.sin(i * Math.PI / 40), y + radius - radius * Math.cos(i * Math.PI / 40)]);
    points.push([x, y + 2 * radius]);
    for (let i = 1; i <= 40; ++i) points.push([x - radius * Math.sin(i * Math.PI / 40), y + radius + radius * Math.cos(i * Math.PI / 40)]);
    return points;
}

/* Ready-made worlds. Every function returns a new one. */
const WORLDS = {
    'Empty floor': () => new World(),
    'Race track': () => {
        const world = new World(1400, 800);
        world.line(oval(350, 150, 700, 230)).rectangle(590, 105, 19, 90);
        world.start = { x: 420, y: 150, heading: 0 };
        return world;
    },
    'Winding line': () => {
        const world = new World(1800, 1000), points = [];
        for (let i = 0; i <= 120; ++i) points.push([150 + i * 12.5, 500 + 260 * Math.sin(i / 120 * 4 * Math.PI)]);
        world.line(points);
        world.start = { x: 160, y: 520, heading: 1.15 };
        return world;
    },
    'Corners and gaps': () => {
        const world = new World(1500, 900);
        // Two right angles, one of 120 degrees, gaps of 20 and 50 mm.
        world.line([[200, 200], [600, 200], [600, 420], [900, 420], [900, 200], [1250, 200], [1000, 633], [840, 633]])
            .line([[820, 633], [600, 633]]).line([[550, 633], [200, 633], [200, 200]]);
        world.start = { x: 260, y: 203, heading: 0 };
        return world;
    },
    'Room to clean': () => {
        // Nine by six squares of 150 mm, as in the FloorCleaner example.
        const world = new World(1380, 930);
        world.box(560, 300, 150, 300).box(1000, 620, 310, 130);
        world.start = { x: 90, y: 90, heading: 0 };
        return world;
    },
    'Tape grid': () => {
        const world = new World(1250, 1250);
        for (let i = 0; i < 4; ++i) world.line([[200, 250 + i * 250], [1050, 250 + i * 250]]).line([[250 + i * 250, 200], [250 + i * 250, 1050]]);
        world.start = { x: 250, y: 250, heading: 0 };
        return world;
    },
    'Maze': () => {
        const world = new World(1000, 1000);
        // Four by four cells of 250 mm, as in the Micromouse example.
        world.walls.push([250, 0, 250, 500], [500, 250, 500, 750], [250, 750, 500, 750], [750, 0, 750, 250],
            [750, 500, 1000, 500], [750, 500, 750, 750]);
        world.start = { x: 125, y: 125, heading: 0 };
        return world;
    },
    'Room with boxes': () => {
        const world = new World(1600, 1200);
        world.box(600, 300, 200, 120).box(1050, 700, 150, 250).box(300, 800, 260, 120);
        world.start = { x: 200, y: 360, heading: 0 };
        return world;
    },
    'Colour fields': () => {
        const world = new World(1600, 600);
        Object.values(CARD).forEach((colour, i) => world.rectangle(300 + i * 250, 150, 120, 300, colour));
        world.start = { x: 150, y: 300, heading: 0 };
        return world;
    },
    'Arena with border': () => {
        const world = new World(1300, 1300), points = [];
        for (let i = 0; i <= 90; ++i) points.push([650 + 450 * Math.cos(i * Math.PI / 45), 650 + 450 * Math.sin(i * Math.PI / 45)]);
        world.line(points, 40);
        world.start = { x: 650, y: 650, heading: 0 };
        return world;
    },
    'Calibration lines': () => {
        const world = new World(1500, 900);
        world.line([[400, 450], [400, 850]]).line([[900, 450], [900, 850]]).line([[200, 200], [1300, 200]]);
        world.start = { x: 250, y: 650, heading: 0 };
        return world;
    }
};

Object.assign(root.Nibo, { World, Robot, WORLDS, CARD, FRONT, FLOOR, DEFAULTS, RADIUS, CLOCK, meet });
})(typeof globalThis !== 'undefined' ? globalThis : this);
