/*
 * Runs a compiled sketch on the simulated robot without a browser, for example to
 * check the sketches of a whole class. Needs Node.js 18 or later.
 *
 *   node run.cjs SKETCH.ino.hex [options]
 *
 *   --world "Race track"   floor, see --worlds for the list
 *   --press A@500          press button A after 500 ms, may be repeated
 *   --send "text@1000"     send a line over the serial port
 *   --time 20000           length of the run in ms
 *   --set noise=5          change the robot model, see DEFAULTS in src/robot.js
 *   --csv FILE             write time, position, wheels, LEDs and floor sensors
 *   --eeprom FILE          keep the EEPROM in this file from run to run
 *   --expect "x>300"       result to check, may be repeated
 *
 * Names for --expect: x, y (mm), heading (degrees, whole turns count), way (distance driven, mm),
 * led1 to led4, blocked (ms at a wall), crashed (0 or 1), stack (largest size in
 * bytes), serial (text, with = for "contains"). The exit code is 1 if a result is
 * not as expected.
 */
'use strict';
const fs = require('fs'), path = require('path');
require(path.join(__dirname, 'src/avr.js'));
require(path.join(__dirname, 'src/robot.js'));
const { Robot, WORLDS, parseHex, DEFAULTS, RAMEND } = globalThis.Nibo;

const fail = text => { console.error(text); process.exit(2); };
const options = { world: 'Empty floor', press: [], send: [], time: '10000', set: [], csv: '', eeprom: '', expect: [] };
const words = process.argv.slice(2), files = [];
while (words.length) {
    const word = words.shift();
    if (word === '--worlds') { console.log(Object.keys(WORLDS).join('\n')); process.exit(0); }
    if (!word.startsWith('--')) { files.push(word); continue; }
    const name = word.slice(2);
    if (!Object.hasOwn(options, name) || !words.length) fail(`Unknown or incomplete option ${word}`);
    if (Array.isArray(options[name])) options[name].push(words.shift()); else options[name] = words.shift();
}
if (files.length !== 1) fail('Usage: node run.cjs SKETCH.ino.hex [options], see the beginning of this file');
if (!Object.hasOwn(WORLDS, options.world)) fail(`Unknown world. Choose one of: ${Object.keys(WORLDS).join(', ')}`);
const length = Number(options.time);
if (!(length > 0)) fail('--time needs a number of ms');

const settings = {};
for (const text of options.set) {
    const [name, value] = text.split('=');
    if (!Object.hasOwn(DEFAULTS, name) || !Number.isFinite(parseFloat(value))) fail(`Unknown setting ${text}. Choose one of: ${Object.keys(DEFAULTS).join(', ')}`);
    settings[name] = parseFloat(value);
}
const when = text => {
    const at = text.lastIndexOf('@'), time = Number(text.slice(at + 1));
    if (at < 1 || !Number.isFinite(time)) fail(`${text} needs a time, for example A@500`);
    return [text.slice(0, at), time];
};
const events = [];
for (const text of options.press) {
    const [keys, time] = when(text);
    if (!/^[ABC]+$/.test(keys)) fail(`Unknown button ${keys}`);
    const mask = [...keys].reduce((sum, key) => sum | { A: 1, B: 2, C: 4 }[key], 0);
    events.push([time, robot => { robot.keys |= mask; }], [time + 150, robot => { robot.keys &= ~mask; }]);
}
for (const text of options.send) {
    const [line, time] = when(text);
    events.push([time, robot => robot.cpu.receive(Buffer.from(line + '\n'))]);
}
events.sort((a, b) => a[0] - b[0]);

const robot = new Robot(WORLDS[options.world](), settings);
robot.load(parseHex(fs.readFileSync(files[0], 'utf8')));
if (options.eeprom && fs.existsSync(options.eeprom)) robot.cpu.eeprom.set(fs.readFileSync(options.eeprom).subarray(0, 512));
const rows = ['time_ms,x_mm,y_mm,heading_deg,left_mm_s,right_mm_s,leds,floor_left,floor_middle,floor_right'];
let blocked = 0;
while (robot.time < length && !robot.cpu.stopped) {
    while (events.length && events[0][0] <= robot.time) events.shift()[1](robot);
    robot.step();
    if (robot.blocked) ++blocked;
    if (options.csv && robot.time % 20 === 0) {
        rows.push([robot.time, robot.x.toFixed(1), robot.y.toFixed(1), (robot.heading * 180 / Math.PI).toFixed(1),
            ...robot.wheels.map(w => (w.speed * 1000 / robot.settings.ticksPerMeter).toFixed(0)), robot.leds().map(Number).join(''),
            ...['BL', 'BC', 'BR'].map(name => robot.reflection(name).toFixed(2))].join(','));
    }
}
if (options.csv) fs.writeFileSync(options.csv, rows.join('\n') + '\n');
if (options.eeprom) fs.writeFileSync(options.eeprom, robot.cpu.eeprom);

const leds = robot.leds().map(Number);
const result = {
    x: Math.round(robot.x), y: Math.round(robot.y), heading: Math.round(robot.heading * 180 / Math.PI), way: Math.round(robot.travelled),
    led1: leds[0], led2: leds[1], led3: leds[2], led4: leds[3], blocked, crashed: robot.cpu.stopped ? 1 : 0,
    stack: RAMEND - robot.cpu.lowestStack, serial: robot.serial
};
console.log(JSON.stringify(result));
let wrong = 0;
for (const text of options.expect) {
    const m = text.match(/^(\w+)\s*(<=|>=|=|<|>)\s*(.*)$/);
    if (!m || !Object.hasOwn(result, m[1])) fail(`Cannot check ${text}`);
    const [, name, sign, wanted] = m, value = result[name], number = Number(wanted);
    if (name !== 'serial' && !Number.isFinite(number)) fail(`Cannot check ${text}`);
    const ok = name === 'serial' ? value.includes(wanted)
        : { '<': value < number, '>': value > number, '<=': value <= number, '>=': value >= number, '=': value === number }[sign];
    console.log(`${ok ? 'PASS' : 'FAIL'} ${text}${ok || name === 'serial' ? '' : `, but it is ${value}`}`);
    if (!ok) ++wrong;
}
process.exitCode = wrong ? 1 : 0;
