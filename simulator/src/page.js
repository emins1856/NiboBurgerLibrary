/* NiboBurgerLib simulator: user interface. BSD licence, see LICENSE. */
(function () {
'use strict';
const { Robot, World, WORLDS, FRONT, FLOOR, RADIUS, RAMEND, parseHex, meet } = globalThis.Nibo;
const EXAMPLES = globalThis.NIBO_EXAMPLES || {}; // name: [flash in base64, world, hint]
const $ = id => document.getElementById(id);
const arena = $('arena'), pen = arena.getContext('2d'), chart = $('chart'), chartPen = chart.getContext('2d');

let world = null, robots = [], selected = 0, bytes = null, programName = '';
let paused = false, tool = 'move', drag = null, trails = [], history = [], floorPicture = null, owed = 0, factor = 0;
const robot = () => robots[selected];

function say(text, problem = false) {
    $('message').textContent = text;
    $('message').className = problem ? 'problem' : '';
}

/* ---- Programs and worlds ---- */

function start(data, name, hint) {
    bytes = data;
    programName = name;
    for (const one of robots) one.load(bytes);
    afterReset();
    say(hint || `${name}: ${bytes.length} bytes of flash.`);
}
function afterReset() {
    trails = robots.map(() => []);
    history = [];
    owed = 0;
    shownText = null;
}
function readHexFile(file) {
    file.text().then(text => start(parseHex(text), file.name)).catch(error => say(`${file.name}: ${error.message}`, true));
}
function chooseExample(name) {
    const [data, place, hint] = EXAMPLES[name];
    if (place && place !== $('world').value) {
        $('world').value = place;
        chooseWorld();
    }
    start(Uint8Array.from(atob(data), c => c.charCodeAt(0)), name, hint);
}
function chooseWorld() {
    setWorld(WORLDS[$('world').value]());
}
function setWorld(next) {
    world = next;
    for (const one of robots) one.world = world;
    placeRobots();
    drawFloor();
    trails = robots.map(() => []);
    fit();
}
function placeRobots() {
    robots.forEach((one, i) => {
        const { x, y, heading } = world.start;
        // The second one stands opposite and looks at the first.
        one.place(x + i * 200 * Math.cos(heading), y + i * 200 * Math.sin(heading), heading + i * Math.PI);
    });
}
function setSecond(on) {
    if (on) {
        const other = new Robot(world, robots[0].settings);
        other.settings = robots[0].settings;
        if (bytes) other.load(bytes);
        robots = [robots[0], other];
        const { x, y, heading } = robots[0];
        other.place(x + 200 * Math.cos(heading), y + 200 * Math.sin(heading), heading + Math.PI);
    } else {
        robots = [robots[0]];
        selected = 0;
    }
    meet(...robots);
    trails = robots.map((_, i) => trails[i] || []);
}

/* ---- Drawing ---- */

function drawFloor() {
    floorPicture = document.createElement('canvas');
    floorPicture.width = world.columns;
    floorPicture.height = world.rows;
    const picture = new ImageData(world.columns, world.rows);
    for (let row = 0; row < world.rows; ++row) { // the picture starts at the top
        for (let column = 0; column < world.columns; ++column) {
            const from = (row * world.columns + column) * 3, to = ((world.rows - 1 - row) * world.columns + column) * 4;
            for (let i = 0; i < 3; ++i) picture.data[to + i] = world.floor[from + i];
            picture.data[to + 3] = 255;
        }
    }
    floorPicture.getContext('2d').putImageData(picture, 0, 0);
}
function sharpen(canvas) {
    const ratio = window.devicePixelRatio || 1;
    const width = Math.round(canvas.clientWidth * ratio), height = Math.round(canvas.clientHeight * ratio);
    if (canvas.width !== width || canvas.height !== height) { canvas.width = width; canvas.height = height; }
}
function fit() {
    const room = Math.max(280, window.innerHeight - arena.getBoundingClientRect().top - window.scrollY - 50);
    arena.style.aspectRatio = `${world.width} / ${world.height}`;
    arena.style.maxWidth = `${room * world.width / world.height}px`;
}
function drawArena() {
    sharpen(arena);
    const scale = arena.width / world.width;
    pen.setTransform(1, 0, 0, 1, 0, 0);
    pen.drawImage(floorPicture, 0, 0, arena.width, arena.height);
    pen.setTransform(scale, 0, 0, -scale, 0, arena.height);
    pen.lineCap = pen.lineJoin = 'round';
    pen.strokeStyle = '#8a5a2b';
    pen.lineWidth = 8;
    pen.beginPath();
    for (const [ax, ay, bx, by] of world.walls) { pen.moveTo(ax, ay); pen.lineTo(bx, by); }
    pen.stroke();
    trails.forEach((trail, i) => {
        pen.strokeStyle = i ? '#7b4fb5' : '#1f8f5f';
        pen.lineWidth = 3;
        pen.beginPath();
        trail.forEach(([x, y], n) => n ? pen.lineTo(x, y) : pen.moveTo(x, y));
        pen.stroke();
    });
    if (drag && drag.box) {
        const [x, y, w, h] = drag.box;
        pen.strokeStyle = '#8a5a2b';
        pen.strokeRect(x, y, w, h);
    }
    robots.forEach(drawRobot);
}
function drawRobot(one, index) {
    pen.save();
    pen.translate(one.x, one.y);
    pen.rotate(one.heading);
    if (robots.length > 1 && index === selected) {
        pen.strokeStyle = '#1f6fb2';
        pen.lineWidth = 3;
        pen.beginPath();
        pen.arc(0, 0, RADIUS + 14, 0, 7);
        pen.stroke();
    }
    pen.fillStyle = '#222';
    for (const side of [1, -1]) pen.fillRect(-22, side * 57 - 6, 45, 12); // wheels
    pen.fillStyle = one.blocked ? '#d08070' : '#b8402c';
    pen.beginPath();
    pen.roundRect(-54, -50, 108, 100, 14);
    pen.fill();
    pen.fillStyle = '#fff'; // points forward
    pen.beginPath();
    pen.moveTo(24, 0); pen.lineTo(4, 11); pen.lineTo(4, -11);
    pen.fill();
    one.leds().forEach((on, i) => {
        const colour = i === 0 || i === 3 ? '#ff5a45' : '#4c9bff';
        pen.fillStyle = on ? colour : '#6d2a20';
        pen.beginPath();
        pen.arc(-32, 27 - i * 18, on ? 8 : 5, 0, 7);
        pen.fill();
    });
    for (const [group, colour] of [[FRONT, '#f2d64b'], [FLOOR, '#7fe0b0']]) {
        for (const sensor of Object.values(group)) {
            pen.fillStyle = colour;
            pen.beginPath();
            pen.arc(sensor.ahead, sensor.left, 4, 0, 7);
            pen.fill();
        }
    }
    pen.restore();
}
function drawChart() {
    sharpen(chart);
    const { width, height } = chart, style = getComputedStyle(document.documentElement);
    chartPen.clearRect(0, 0, width, height);
    const middle = height / 2, up = v => middle - v / 170 * (middle - 2);
    chartPen.strokeStyle = style.getPropertyValue('--line');
    chartPen.lineWidth = 1;
    chartPen.beginPath();
    chartPen.moveTo(0, middle); chartPen.lineTo(width, middle);
    chartPen.stroke();
    chartPen.lineWidth = Math.max(1.5, width / 220);
    ['--left', '--right'].forEach((name, side) => {
        chartPen.strokeStyle = style.getPropertyValue(name);
        chartPen.beginPath();
        history.forEach((point, i) => {
            const x = width - (history.length - 1 - i) * width / 200;
            i ? chartPen.lineTo(x, up(point[side])) : chartPen.moveTo(x, up(point[side]));
        });
        chartPen.stroke();
    });
}

/* ---- Panel ---- */

const leds = [1, 2, 3, 4].map(n => {
    const box = document.createElement('div'), lamp = document.createElement('div');
    lamp.className = `led ${n === 1 || n === 4 ? 'red' : 'blue'}`;
    lamp.role = 'img';
    box.append(lamp);
    $('leds').append(box);
    return lamp;
});
['LED 1', 'LED 2', 'LED 3', 'LED 4'].forEach(text => { const label = document.createElement('span'); label.textContent = text; $('leds').append(label); });

const keyButtons = ['A', 'B', 'C'].map((name, i) => {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = name;
    button.addEventListener('pointerdown', event => { button.setPointerCapture(event.pointerId); hold(i, true); });
    for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) button.addEventListener(type, () => hold(i, false));
    button.addEventListener('keydown', event => { if ((event.key === ' ' || event.key === 'Enter') && !event.repeat) hold(i, true); });
    button.addEventListener('keyup', event => { if (event.key === ' ' || event.key === 'Enter') hold(i, false); });
    button.addEventListener('blur', () => hold(i, false));
    $('keys').append(button);
    return button;
});
/* A short click must last long enough for the program to see it. */
const releases = [0, 0, 0];
function hold(index, down) {
    const one = robot(), mask = 1 << index;
    keyButtons[index].setAttribute('aria-pressed', down);
    if (down) {
        one.keys |= mask;
        releases[index] = one.time + 120;
        one.release = (one.release || 0) & ~mask;
    } else if (one.keys & mask) {
        one.release = (one.release || 0) | mask;
    }
}
function releaseKeys(one) {
    for (let i = 0; i < 3; ++i) {
        if (one.release & 1 << i && (one.time >= releases[i] || one.time < 5)) {
            one.keys &= ~(1 << i);
            one.release &= ~(1 << i);
        }
    }
}

const sensorRows = Object.entries({ FLL: 'Front outer left', FL: 'Front left', FR: 'Front right', FRR: 'Front outer right',
    BL: 'Floor left', BC: 'Floor middle', BR: 'Floor right' }).map(([name, text]) => {
    const row = $('sensors').insertRow(), meter = document.createElement('meter');
    row.insertCell().textContent = text;
    row.insertCell().append(meter);
    const value = row.insertCell(), front = name in FRONT;
    meter.max = front ? 150 : 1;
    return () => {
        const one = robot(), reading = one.reflection(name);
        meter.value = reading;
        value.textContent = front ? Math.round(reading) : `${Math.round(reading * 100)} %`;
    };
});

const MODEL = { topSpeedLeft: 'Full speed left, ticks/s', topSpeedRight: 'Full speed right, ticks/s', frictionLeft: 'Friction left, power',
    frictionRight: 'Friction right, power', timeConstant: 'Time constant, ms', battery: 'Battery, mV', slip: 'Wheel slip, %',
    noise: 'Sensor noise, steps', irAt30mm: 'Infrared reading at 30 mm' };
const LIMITS = { topSpeedLeft: [10, 400], topSpeedRight: [10, 400], frictionLeft: [0, 900], frictionRight: [0, 900], timeConstant: [5, 1000],
    battery: [3000, 6000], slip: [0, 50], noise: [0, 50], irAt30mm: [0, 600] };
function showModel() {
    for (const [name, text] of Object.entries(MODEL)) {
        const label = document.createElement('label'), input = document.createElement('input');
        label.textContent = text;
        label.htmlFor = input.id = `model-${name}`;
        input.type = 'number';
        [input.min, input.max] = LIMITS[name];
        input.value = robots[0].settings[name];
        input.addEventListener('change', () => {
            const value = Math.min(input.max, Math.max(input.min, Number(input.value) || 0));
            input.value = robots[0].settings[name] = value; // shared by both robots
        });
        $('model').append(label, input);
    }
}

let shownText = null;
function showPanel() {
    const one = robot();
    one.leds().forEach((on, i) => {
        leds[i].classList.toggle('on', on);
        leds[i].setAttribute('aria-label', on ? 'on' : 'off');
    });
    $('name').textContent = `${robots.length > 1 ? `Robot ${selected + 1}: ` : ''}${programName}`;
    const speeds = one.wheels.map(wheel => wheel.speed * 1000 / one.settings.ticksPerMeter);
    $('speedLeft').textContent = speeds[0].toFixed(0);
    $('speedRight').textContent = speeds[1].toFixed(0);
    for (const update of sensorRows) update();
    if (one.serial !== shownText) {
        if (one.serial.length > 20000) one.serial = one.serial.slice(-10000);
        shownText = one.serial;
        const box = $('serial'), atEnd = box.scrollTop + box.clientHeight > box.scrollHeight - 8;
        box.textContent = shownText;
        if (atEnd) box.scrollTop = box.scrollHeight;
    }
    $('clock').textContent = `${(one.time / 1000).toFixed(1)} s   ${paused ? 'paused' : `${factor.toFixed(1)} x`}`;
    const cpu = one.cpu;
    $('memory').textContent = `Largest stack so far: ${RAMEND - cpu.lowestStack} bytes. Interrupts: ${cpu.interrupts}. Program: ${bytes ? bytes.length : 0} of 16384 bytes.`;
    if (cpu.stopped) say(`The program crashed after ${(one.time / 1000).toFixed(1)} s. ${cpu.stopped} Often a variable or array uses too much SRAM.`, true);
}

/* ---- Time ---- */

let lastFrame = 0;
function frame(now) {
    const passed = Math.min(100, now - lastFrame);
    lastFrame = now;
    if (!paused && bytes) {
        const wanted = Number($('speed').value);
        owed = Math.min(owed + passed * wanted, 400);
        const begun = performance.now();
        let steps = 0;
        while (owed >= 1 && performance.now() - begun < 24) {
            for (let i = 0; i < 4 && owed >= 1; ++i, --owed, ++steps) advance();
        }
        factor += (steps / Math.max(1, passed) - factor) * 0.05;
    }
    drawArena();
    drawChart();
    showPanel();
    requestAnimationFrame(frame);
}
function advance() {
    robots.forEach((one, i) => {
        if (one.cpu.stopped) return;
        one.step();
        releaseKeys(one);
        if (one.time % 50) return;
        const trail = trails[i], last = trail[trail.length - 1];
        if (!last || Math.hypot(last[0] - one.x, last[1] - one.y) > 2) trail.push([one.x, one.y]);
        if (trail.length > 6000) trail.shift();
        if (i === selected) {
            history.push(one.wheels.map(wheel => wheel.speed * 1000 / one.settings.ticksPerMeter));
            if (history.length > 200) history.shift();
        }
    });
}

/* ---- Mouse on the floor ---- */

function point(event) {
    const box = arena.getBoundingClientRect();
    return [(event.clientX - box.left) / box.width * world.width, (1 - (event.clientY - box.top) / box.height) * world.height];
}
arena.addEventListener('pointerdown', event => {
    const [x, y] = point(event);
    arena.setPointerCapture(event.pointerId);
    drag = { x, y };
    if (tool === 'move') {
        const hit = robots.findIndex(one => Math.hypot(one.x - x, one.y - y) < RADIUS + 10);
        if (hit < 0) { drag = null; return; }
        if (hit !== selected) { selected = hit; history = []; shownText = null; }
        Object.assign(drag, { x: robot().x - x, y: robot().y - y });
    }
});
arena.addEventListener('pointermove', event => {
    if (!drag) return;
    const [x, y] = point(event);
    if (tool === 'move') {
        const one = robot(), nx = x + drag.x, ny = y + drag.y;
        if (nx > RADIUS && ny > RADIUS && nx < world.width - RADIUS && ny < world.height - RADIUS && (nx !== one.x || ny !== one.y)) {
            one.place(nx, ny, one.heading);
            trails[selected] = [];
        }
    } else if (tool === 'box') {
        drag.box = [Math.min(drag.x, x), Math.min(drag.y, y), Math.abs(x - drag.x), Math.abs(y - drag.y)];
    } else {
        world.line([[drag.x, drag.y], [x, y]], tool === 'line' ? 19 : 60, tool === 'line' ? [10, 10, 10] : [255, 255, 255]);
        [drag.x, drag.y] = [x, y];
        drawFloor();
    }
});
for (const type of ['pointerup', 'pointercancel']) {
    arena.addEventListener(type, () => {
        if (drag && drag.box && drag.box[2] > 15 && drag.box[3] > 15) world.box(...drag.box);
        drag = null;
    });
}
function turnRobot(degrees) { robot().heading += degrees * Math.PI / 180; }

/* ---- Controls ---- */

function toggle(button, change) {
    button.addEventListener('click', () => {
        const on = button.getAttribute('aria-pressed') !== 'true';
        button.setAttribute('aria-pressed', on);
        change(on);
    });
}
function pickFile(button, input, use) {
    $(button).addEventListener('click', () => $(input).click());
    $(input).addEventListener('change', () => { if ($(input).files[0]) use($(input).files[0]); $(input).value = ''; });
}
for (const button of document.querySelectorAll('[data-tool]')) {
    button.addEventListener('click', () => {
        tool = button.dataset.tool;
        for (const other of document.querySelectorAll('[data-tool]')) other.setAttribute('aria-pressed', other === button);
        arena.className = tool === 'move' ? '' : 'drawing';
    });
}
$('turnLeft').addEventListener('click', () => turnRobot(15));
$('turnRight').addEventListener('click', () => turnRobot(-15));
$('clear').addEventListener('click', () => { trails = robots.map(() => []); });
$('program').addEventListener('change', () => { if ($('program').value) chooseExample($('program').value); });
$('world').addEventListener('change', chooseWorld);
toggle($('pause'), on => { paused = on; });
$('reset').addEventListener('click', () => {
    for (const one of robots) one.restart();
    placeRobots();
    afterReset();
    for (const name of ['holdLeft', 'holdRight', 'lift']) $(name).setAttribute('aria-pressed', false);
    for (const one of robots) one.held = -1;
    say('');
});
function holdWheels() {
    const left = $('holdLeft').getAttribute('aria-pressed') === 'true', right = $('holdRight').getAttribute('aria-pressed') === 'true';
    robot().held = left && right ? 2 : left ? 0 : right ? 1 : -1;
}
toggle($('holdLeft'), holdWheels);
toggle($('holdRight'), holdWheels);
toggle($('lift'), on => { robot().lifted = on; });
toggle($('second'), setSecond);
pickFile('open', 'file', readHexFile);
pickFile('loadEeprom', 'eepromFile', file => file.arrayBuffer().then(data => {
    if (data.byteLength !== 512) { say('An EEPROM file must have 512 bytes.', true); return; }
    robot().cpu.eeprom.set(new Uint8Array(data));
    say('EEPROM loaded. Press Reset so that the program reads it.');
}));
$('saveEeprom').addEventListener('click', () => {
    const link = document.createElement('a');
    link.href = URL.createObjectURL(new Blob([robot().cpu.eeprom]));
    link.download = 'eeprom.bin';
    link.click();
    setTimeout(() => URL.revokeObjectURL(link.href), 1000);
});
$('eraseEeprom').addEventListener('click', () => { robot().cpu.eeprom.fill(255); say('EEPROM erased. Press Reset so that the program reads it.'); });
pickFile('picture', 'pictureFile', file => createImageBitmap(file).then(image => {
    // The longer side becomes 1.6 m.
    const scale = 1600 / Math.max(image.width, image.height);
    const next = new World(Math.round(image.width * scale), Math.round(image.height * scale));
    const canvas = document.createElement('canvas');
    canvas.width = next.columns;
    canvas.height = next.rows;
    const context = canvas.getContext('2d');
    context.fillStyle = '#fff';
    context.fillRect(0, 0, next.columns, next.rows);
    context.drawImage(image, 0, 0, next.columns, next.rows);
    const { data } = context.getImageData(0, 0, next.columns, next.rows);
    for (let row = 0; row < next.rows; ++row) {
        for (let column = 0; column < next.columns; ++column) {
            const from = ((next.rows - 1 - row) * next.columns + column) * 4;
            next.floor.set(data.subarray(from, from + 3), (row * next.columns + column) * 3);
        }
    }
    setWorld(next);
    say(`${file.name}: ${next.width} x ${next.height} mm. Drag the robot to its start.`);
}).catch(() => say(`${file.name} is not a picture.`, true)));
$('send').addEventListener('submit', event => {
    event.preventDefault();
    robot().cpu.receive(new TextEncoder().encode($('text').value + '\n'));
    $('text').value = '';
});
addEventListener('dragover', event => event.preventDefault());
addEventListener('drop', event => {
    event.preventDefault();
    if (event.dataTransfer.files[0]) readHexFile(event.dataTransfer.files[0]);
});
const typing = event => event.target.matches('input, select, textarea');
addEventListener('keydown', event => {
    const index = ['1', '2', '3'].indexOf(event.key);
    if (index >= 0 && !event.repeat && !typing(event)) hold(index, true);
});
addEventListener('keyup', event => {
    const index = ['1', '2', '3'].indexOf(event.key);
    if (index >= 0) hold(index, false);
});
addEventListener('resize', fit);

/* ---- Start ---- */

const first = document.createElement('option');
first.value = '';
first.textContent = 'Choose an example';
$('program').append(first);
for (const name of Object.keys(EXAMPLES)) $('program').append(new Option(name, name));
for (const name of Object.keys(WORLDS)) $('world').append(new Option(name, name));
robots = [new Robot(WORLDS['Empty floor']())];
showModel();
chooseWorld();
if (EXAMPLES.DriveSquare) {
    $('program').value = 'DriveSquare';
    chooseExample('DriveSquare');
}
globalThis.niboSimulator = { robot, start, setWorld }; // for tests and experiments in the console
requestAnimationFrame(time => { lastFrame = time; frame(time); });
})();
