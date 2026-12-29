/*
 * Shows where a sketch spends its processor time, by function.
 * Usage: node profile.cjs SKETCH.ino.hex SYMBOLS.txt [button] [ms] [serial text]
 * SYMBOLS.txt is the output of: avr-nm -C --size-sort -S SKETCH.ino.elf
 */
'use strict';
const fs = require('fs'), path = require('path');
require(path.join(__dirname, 'src/avr.js'));
require(path.join(__dirname, 'src/robot.js'));
const { Robot, WORLDS, parseHex, CLOCK } = globalThis.Nibo;
const [hex, list, button = '', time = '1000', text = ''] = process.argv.slice(2);
if (!list) { console.error('Usage: node profile.cjs SKETCH.ino.hex SYMBOLS.txt [A|B|C] [ms] [serial text]'); process.exit(2); }

const symbols = fs.readFileSync(list, 'utf8').split(/\r?\n/).map(line => line.match(/^([0-9a-f]+) ([0-9a-f]+) [tTwW] (.+)$/)).filter(Boolean)
    .map(m => ({ from: parseInt(m[1], 16) >> 1, to: (parseInt(m[1], 16) + parseInt(m[2], 16)) >> 1, name: m[3], cycles: 0, calls: 0 }));
const rest = { name: '(other)', cycles: 0, calls: 0 };
const table = new Array(8192).fill(rest);
for (const symbol of symbols) for (let i = symbol.from; i < symbol.to; ++i) table[i] = symbol;

const robot = new Robot(WORLDS['Race track']());
robot.load(parseHex(fs.readFileSync(hex, 'utf8')));
robot.run(300);
robot.keys = { A: 1, B: 2, C: 4 }[button] || 0;
robot.run(150);
robot.keys = 0;
if (text) robot.cpu.receive(Buffer.from(text + '\n'));
robot.run(1500);

const cpu = robot.cpu, begin = cpu.cycles, asleep = cpu.asleep, end = +time;
for (let ms = 0; ms < end; ++ms) {
    const until = cpu.cycles + CLOCK / 1000;
    while (cpu.cycles < until && !cpu.stopped) {
        const symbol = table[cpu.pc], before = cpu.cycles, first = cpu.pc === symbol.from;
        cpu.run(before + 1);
        symbol.cycles += cpu.cycles - before;
        if (first) ++symbol.calls;
    }
    robot.run(1); // move the robot, this millisecond is not counted
}
const total = [...symbols, rest].reduce((sum, s) => sum + s.cycles, 0);
console.log('percent  calls/s  cycles/call  function');
for (const s of [...symbols, rest].filter(s => s.cycles > total / 1000).sort((a, b) => b.cycles - a.cycles)) {
    console.log(`${(s.cycles / total * 100).toFixed(1).padStart(7)}  ${Math.round(s.calls * 1000 / end).toString().padStart(7)}  ${(s.calls ? s.cycles / s.calls : 0).toFixed(0).padStart(11)}  ${s.name}`);
}
