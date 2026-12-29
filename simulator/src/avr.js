/*
 * NiboBurgerLib simulator: ATmega16A at instruction level. BSD licence, see LICENSE.
 *
 * It runs the machine code of a compiled sketch and counts CPU cycles. Modelled:
 * the whole instruction set except SPM, ports, Timer0 to Timer2, external
 * interrupts, ADC, serial port, EEPROM and idle sleep. Not modelled: SPI, I2C,
 * watchdog, analog comparator, input capture and fuses.
 */
(function (root) {
'use strict';

const RAMEND = 0x45f;
const FLASH_WORDS = 8192;

// Data addresses of the registers, which are I/O address + 0x20.
const R = {
    TWCR: 0x56, OCR0: 0x5c, SPL: 0x5d, SPH: 0x5e, SREG: 0x5f, GICR: 0x5b, GIFR: 0x5a, TIMSK: 0x59, TIFR: 0x58,
    MCUCR: 0x55, MCUCSR: 0x54, TCCR0: 0x53, TCNT0: 0x52, SFIOR: 0x50,
    TCCR1A: 0x4f, TCCR1B: 0x4e, TCNT1H: 0x4d, TCNT1L: 0x4c, OCR1AH: 0x4b, OCR1AL: 0x4a, OCR1BH: 0x49, OCR1BL: 0x48,
    ICR1H: 0x47, ICR1L: 0x46, TCCR2: 0x45, TCNT2: 0x44, OCR2: 0x43, UBRRH: 0x40,
    EEARH: 0x3f, EEARL: 0x3e, EEDR: 0x3d, EECR: 0x3c,
    PORTA: 0x3b, DDRA: 0x3a, PINA: 0x39, PORTB: 0x38, DDRB: 0x37, PINB: 0x36,
    PORTC: 0x35, DDRC: 0x34, PINC: 0x33, PORTD: 0x32, DDRD: 0x31, PIND: 0x30,
    UDR: 0x2c, UCSRA: 0x2b, UCSRB: 0x2a, UBRRL: 0x29, ADMUX: 0x27, ADCSRA: 0x26, ADCH: 0x25, ADCL: 0x24
};

// Interrupt vectors, as word addresses.
const V = { INT0: 2, INT1: 4, T2COMP: 6, T2OVF: 8, T1CAPT: 10, T1A: 12, T1B: 14, T1OVF: 16, T0OVF: 18,
    RXC: 22, UDRE: 24, TXC: 26, ADC: 28, EERDY: 30, INT2: 36, T0COMP: 38 };

const NAMES = ['ADD', 'ADC', 'SUB', 'SBC', 'SUBI', 'SBCI', 'AND', 'ANDI', 'OR', 'ORI', 'EOR', 'COM', 'NEG', 'INC',
    'DEC', 'MUL', 'MULS', 'MULSU', 'FMUL', 'FMULS', 'FMULSU', 'CP', 'CPC', 'CPI', 'CPSE', 'MOV', 'MOVW', 'LDI',
    'LDS', 'STS', 'LDX', 'LDXP', 'LDMX', 'LDYP', 'LDMY', 'LDDY', 'LDZP', 'LDMZ', 'LDDZ', 'STX', 'STXP', 'STMX',
    'STYP', 'STMY', 'STDY', 'STZP', 'STMZ', 'STDZ', 'LPM', 'LPMP', 'IN', 'OUT', 'PUSH', 'POP', 'RJMP', 'IJMP',
    'JMP', 'RCALL', 'ICALL', 'CALL', 'RET', 'RETI', 'SBRC', 'SBRS', 'SBIC', 'SBIS', 'BRBS', 'BRBC', 'LSR', 'ROR',
    'ASR', 'SWAP', 'BSET', 'BCLR', 'SBI', 'CBI', 'BST', 'BLD', 'ADIW', 'SBIW', 'NOP', 'SLEEP', 'BAD'];
const O = {};
NAMES.forEach((name, index) => { O[name] = index; });

/* Operation and two operands of one instruction word. */
function decode(word, next, pc) {
    const d = (word >> 4) & 31, r = (word & 15) | ((word >> 5) & 16);
    const high = 16 + ((word >> 4) & 15), k = (word & 15) | ((word >> 4) & 0xf0);
    switch (word >> 12) {
    case 0x0:
        if (word === 0) return [O.NOP, 0, 0];
        if ((word & 0xff00) === 0x0100) return [O.MOVW, ((word >> 4) & 15) * 2, (word & 15) * 2];
        if ((word & 0xff00) === 0x0200) return [O.MULS, high, 16 + (word & 15)];
        if ((word & 0xff00) === 0x0300) {
            const a = 16 + ((word >> 4) & 7), b = 16 + (word & 7);
            return [[O.MULSU, O.FMUL, O.FMULS, O.FMULSU][((word >> 6) & 2) | ((word >> 3) & 1)], a, b];
        }
        return [[0, O.CPC, O.SBC, O.ADD][(word >> 10) & 3], d, r];
    case 0x1: return [[O.CPSE, O.CP, O.SUB, O.ADC][(word >> 10) & 3], d, r];
    case 0x2: return [[O.AND, O.EOR, O.OR, O.MOV][(word >> 10) & 3], d, r];
    case 0x3: return [O.CPI, high, k];
    case 0x4: return [O.SBCI, high, k];
    case 0x5: return [O.SUBI, high, k];
    case 0x6: return [O.ORI, high, k];
    case 0x7: return [O.ANDI, high, k];
    case 0x8: case 0xa: {
        const q = (word & 7) | ((word >> 7) & 0x18) | ((word >> 8) & 0x20);
        const y = word & 8;
        return word & 0x200 ? [y ? O.STDY : O.STDZ, d, q] : [y ? O.LDDY : O.LDDZ, d, q];
    }
    case 0x9:
        switch ((word >> 9) & 7) {
        case 0: return [{ 0: O.LDS, 1: O.LDZP, 2: O.LDMZ, 4: O.LPM, 5: O.LPMP, 9: O.LDYP, 10: O.LDMY, 12: O.LDX,
            13: O.LDXP, 14: O.LDMX, 15: O.POP }[word & 15] ?? O.BAD, d, next];
        case 1: return [{ 0: O.STS, 1: O.STZP, 2: O.STMZ, 9: O.STYP, 10: O.STMY, 12: O.STX, 13: O.STXP, 14: O.STMX,
            15: O.PUSH }[word & 15] ?? O.BAD, d, next];
        case 2:
            if ((word & 0xff0f) === 0x9408) return [word & 0x80 ? O.BCLR : O.BSET, (word >> 4) & 7, 0];
            if ((word & 0xfe0e) === 0x940c) return [O.JMP, next, 0]; // 16 KB need no upper bits
            if ((word & 0xfe0e) === 0x940e) return [O.CALL, next, 0];
            switch (word) {
            case 0x9409: return [O.IJMP, 0, 0];
            case 0x9509: return [O.ICALL, 0, 0];
            case 0x9508: return [O.RET, 0, 0];
            case 0x9518: return [O.RETI, 0, 0];
            case 0x9588: return [O.SLEEP, 0, 0];
            case 0x9598: case 0x95a8: return [O.NOP, 0, 0]; // BREAK, WDR
            case 0x95c8: return [O.LPM, 0, 0];
            }
            return [{ 0: O.COM, 1: O.NEG, 2: O.SWAP, 3: O.INC, 5: O.ASR, 6: O.LSR, 7: O.ROR, 10: O.DEC }[word & 15] ??
                O.BAD, d, 0];
        case 3: return [word & 0x100 ? O.SBIW : O.ADIW, 24 + ((word >> 3) & 6), (word & 15) | ((word >> 2) & 0x30)];
        case 4: return [word & 0x100 ? O.SBIC : O.CBI, 0x20 + ((word >> 3) & 31), 1 << (word & 7)];
        case 5: return [word & 0x100 ? O.SBIS : O.SBI, 0x20 + ((word >> 3) & 31), 1 << (word & 7)];
        default: return [O.MUL, d, r];
        }
    case 0xb: return [word & 0x800 ? O.OUT : O.IN, d, 0x20 + ((word & 15) | ((word >> 5) & 0x30))];
    case 0xc: case 0xd: {
        const offset = ((word & 0xfff) << 20) >> 20;
        return [word & 0x1000 ? O.RCALL : O.RJMP, (pc + 1 + offset) & (FLASH_WORDS - 1), 0];
    }
    case 0xe: return [O.LDI, high, k];
    default: {
        const bit = 1 << (word & 7);
        if (word & 0x800) {
            if (word & 8) return [O.BAD, 0, 0];
            return [[O.BLD, O.BST, O.SBRC, O.SBRS][(word >> 9) & 3], d, bit];
        }
        const offset = (((word >> 3) & 0x7f) << 25) >> 25;
        return [word & 0x400 ? O.BRBC : O.BRBS, (pc + 1 + offset) & (FLASH_WORDS - 1), bit];
    }
    }
}

/*
 * A timer is calculated only when something reads it or an interrupt is due.
 * "ticks" are periods of its prescaled clock. Position 0 is the bottom. In the
 * phase-correct modes one period counts up and down again.
 */
class Timer {
    constructor(cpu, bits, flags, prescalers) {
        Object.assign(this, { cpu, max: (1 << bits) - 1, flags, prescalers, mask: flags.overflow | flags.a | flags.b });
        this.reset();
    }
    reset() {
        this.divider = 0;   // 0: stopped
        this.frozen = 0;    // position while stopped
        this.origin = 0;    // tick with position 0
        this.synced = 0;    // flags are up to date until this tick
        this.top = this.max;
        this.phase = false;
        this.buffered = false;
        this.ctc = false;
        this.compare = [0, 0];
        this.waiting = [-1, -1]; // values that a PWM mode takes over at the top
        this.applyAt = 0;
    }
    get period() { return this.phase ? 2 * this.top || 1 : this.top + 1; }
    tick() { return this.divider ? Math.floor(this.cpu.cycles / this.divider) : 0; }
    position(tick) {
        return this.divider ? (((tick - this.origin) % this.period) + this.period) % this.period : this.frozen;
    }
    count() {
        const p = this.position(this.tick());
        return this.phase && p > this.top ? 2 * this.top - p : p;
    }
    /* First tick after "from" with this position. */
    after(from, position) {
        const period = this.period;
        const ahead = (((position - (from - this.origin)) % period) + period) % period;
        return from + (ahead || period);
    }
    nextMatch(from, value) {
        if (value > this.top) return Infinity;
        const up = this.after(from, value);
        if (!this.phase || value === 0 || value === this.top) return up;
        return Math.min(up, this.after(from, 2 * this.top - value));
    }
    takeOver(tick) {
        if (this.applyAt && tick >= this.applyAt) {
            for (let i = 0; i < 2; ++i) if (this.waiting[i] >= 0) this.compare[i] = this.waiting[i];
            this.waiting = [-1, -1];
            this.applyAt = 0;
        }
    }
    sync() {
        if (!this.divider) return;
        const now = this.tick();
        while (this.synced < now) {
            // Compare values may change on the way.
            const until = this.applyAt && this.applyAt > this.synced && this.applyAt < now ? this.applyAt : now;
            const from = this.synced;
            let raised = 0;
            if (!this.ctc && this.after(from, 0) <= until) raised |= this.flags.overflow;
            if (this.nextMatch(from, this.compare[0]) <= until) raised |= this.flags.a;
            if (this.flags.b && this.nextMatch(from, this.compare[1]) <= until) raised |= this.flags.b;
            this.cpu.data[R.TIFR] |= raised;
            this.synced = until;
            this.takeOver(until);
        }
    }
    /* Cycle of the next interrupt, given the enabled ones. */
    nextEvent() {
        if (!this.divider) return Infinity;
        const enabled = this.cpu.data[R.TIMSK];
        let next = Infinity;
        if (enabled & this.flags.overflow && !this.ctc) next = this.after(this.synced, 0);
        if (enabled & this.flags.a) next = Math.min(next, this.nextMatch(this.synced, this.compare[0]));
        if (enabled & this.flags.b) next = Math.min(next, this.nextMatch(this.synced, this.compare[1]));
        if (this.applyAt && next !== Infinity) next = Math.min(next, this.applyAt);
        return next * this.divider;
    }
    setCount(value) {
        this.sync();
        value &= this.max;
        if (this.divider) this.origin = this.tick() - value; else this.frozen = value;
    }
    setCompare(index, value) {
        this.sync();
        value &= this.max;
        if (this.buffered && this.divider) {
            this.waiting[index] = value;
            this.applyAt = this.after(this.tick(), this.phase ? this.top : 0);
        } else {
            this.compare[index] = value;
        }
    }
    configure(select, mode) {
        this.sync();
        const count = this.count();
        Object.assign(this, mode); // top, phase, buffered, ctc
        this.divider = this.prescalers[select];
        if (!this.buffered) this.takeOver(this.applyAt || 0);
        this.synced = this.tick();
        if (this.divider) this.origin = this.synced - Math.min(count, this.top); else this.frozen = count;
    }
}

class Avr {
    constructor() {
        this.flash = new Uint16Array(FLASH_WORDS);
        this.op = new Uint8Array(FLASH_WORDS);
        this.a = new Uint16Array(FLASH_WORDS);
        this.b = new Uint16Array(FLASH_WORDS);
        this.eeprom = new Uint8Array(512).fill(0xff);
        this.data = new Uint8Array(0x10000);
        this.outside = [0xff, 0xff, 0xff, 0xff]; // levels at the pins A to D
        this.analog = () => 0; // (channel, reference) => 0 to 1023
        this.onSerial = () => {};
        this.onPort = null; // (port 0 to 3) after every write to PORTx or DDRx
        this.cycles = 0;
        const slow = [0, 1, 8, 64, 256, 1024, 0, 0];
        this.timers = [
            new Timer(this, 8, { overflow: 1, a: 2, b: 0 }, slow),
            new Timer(this, 16, { overflow: 4, a: 16, b: 8 }, slow),
            new Timer(this, 8, { overflow: 64, a: 128, b: 0 }, [0, 1, 8, 32, 64, 128, 256, 1024])
        ];
        this.load(new Uint8Array(0));
    }

    /* Program memory as bytes. The EEPROM keeps its content, as with the EESAVE fuse. */
    load(bytes) {
        if (bytes.length > FLASH_WORDS * 2) throw new Error('The program does not fit into 16 KB.');
        for (let i = 0; i < FLASH_WORDS; ++i) {
            this.flash[i] = (bytes[2 * i] ?? 0xff) | (bytes[2 * i + 1] ?? 0xff) << 8;
        }
        for (let i = 0; i < FLASH_WORDS; ++i) {
            const [op, a, b] = decode(this.flash[i], this.flash[(i + 1) % FLASH_WORDS], i);
            this.op[i] = op;
            this.a[i] = a;
            this.b[i] = b;
        }
        this.reset();
    }

    reset() {
        this.data.fill(0);
        this.pc = 0;
        this.sreg = 0;
        this.sleeping = false;
        this.stopped = '';       // reason, if the program went wrong
        this.check = true;       // interrupts or events need attention
        this.next = 0;           // cycle of the next event
        this.lowestStack = RAMEND;
        this.adcDone = Infinity;
        this.adcValue = 0;
        this.adcFirst = true;
        this.eeDone = Infinity;
        this.eeUnlocked = -1;
        this.txDone = Infinity;
        this.txNext = -1;
        this.rx = [];
        this.rxNext = Infinity;
        this.interrupts = 0;
        this.asleep = 0;         // cycles
        this.hold = false;       // one more instruction before the next interrupt
        this.high = 0;           // buffer for the upper byte of 16-bit registers
        for (const timer of this.timers) timer.reset();
        this.data[R.UCSRA] = 0x20;
        this.data[R.MCUCSR] = 1;
    }

    /* A pin seen from outside: 0 or 1, or null for an input without pull-up. */
    pin(port, bit) {
        const mask = 1 << bit, base = R.PORTA - 3 * port;
        if (this.data[base - 1] & mask) return this.output(port, bit);
        return this.data[base] & mask ? 1 : null;
    }
    output(port, bit) {
        if (port === 3 && (bit === 4 || bit === 5)) {
            const mode = this.data[R.TCCR1A] >> (bit === 4 ? 4 : 6) & 3;
            if (mode > 1) {
                const timer = this.timers[1];
                timer.sync();
                const below = timer.count() < timer.compare[bit === 4 ? 1 : 0];
                return below === (mode === 2) ? 1 : 0;
            }
        }
        return this.data[R.PORTA - 3 * port] >> bit & 1;
    }
    /* Share of the time in which a PWM pin of Timer1 is low, 0 to 1. */
    lowShare(bit) {
        const mode = this.data[R.TCCR1A] >> (bit === 4 ? 4 : 6) & 3;
        if (!(this.data[R.DDRD] & 1 << bit)) return 0;
        const timer = this.timers[1];
        if (mode < 2 || !timer.divider) return 1 - (this.data[R.PORTD] >> bit & 1);
        timer.sync();
        const share = Math.min(1, timer.compare[bit === 4 ? 1 : 0] / timer.top);
        return mode === 3 ? share : 1 - share;
    }

    /* Change the level at a pin from outside, for example by an encoder. */
    drive(port, bit, level) {
        const mask = 1 << bit, before = this.outside[port] & mask;
        this.outside[port] = level ? this.outside[port] | mask : this.outside[port] & ~mask;
        if (!!before === !!level) return;
        if (port === 3 && (bit === 2 || bit === 3)) {
            const mode = this.data[R.MCUCR] >> (bit === 2 ? 0 : 2) & 3;
            if (mode === 1 || (mode === 2 && !level) || (mode === 3 && level)) {
                this.data[R.GIFR] |= bit === 2 ? 0x40 : 0x80;
            }
        } else if (port === 1 && bit === 2 && !!(this.data[R.MCUCSR] & 0x40) === !!level) {
            this.data[R.GIFR] |= 0x20;
        }
        this.check = true;
    }

    /* Send characters to the serial port of the robot. */
    receive(bytes) {
        this.rx.push(...bytes);
        if (this.rxNext === Infinity) this.rxNext = this.cycles + this.frame();
        this.check = true;
    }
    frame() { // cycles for one character with start and stop bit
        const rate = (this.ubrrh & 15) << 8 | this.data[R.UBRRL];
        return (rate + 1) * (this.data[R.UCSRA] & 2 ? 8 : 16) * 10;
    }

    read(address) {
        const data = this.data;
        switch (address) {
        case R.PINA: case R.PINB: case R.PINC: case R.PIND: {
            const port = (R.PINA - address) / 3, direction = data[address + 1];
            let value = this.outside[port] & ~direction | data[address + 2] & direction;
            if (port === 3) {
                for (const bit of [4, 5]) {
                    if (direction & 1 << bit) value = value & ~(1 << bit) | this.output(3, bit) << bit;
                }
            }
            return value;
        }
        case R.SREG: return this.sreg;
        case R.TIFR: for (const timer of this.timers) timer.sync(); return data[R.TIFR];
        case R.TCNT0: return this.timers[0].count();
        case R.TCNT2: return this.timers[2].count();
        case R.TCNT1L: { const count = this.timers[1].count(); this.high = count >> 8; return count & 255; }
        case R.TCNT1H: return this.high;
        case R.ADCL: case R.ADCH: {
            const value = data[R.ADMUX] & 0x20 ? this.adcValue << 6 : this.adcValue;
            return address === R.ADCL ? value & 255 : value >> 8;
        }
        case R.UDR:
            data[R.UCSRA] &= 0x7f;
            this.check = true;
            return this.rxByte;
        }
        return data[address];
    }

    write(address, value) {
        const data = this.data, before = data[address], timers = this.timers;
        if (address < R.PINC - 3 || address > R.PORTA) this.check = true; // everything but the ports
        switch (address) {
        case R.SREG: this.sreg = value; return;
        case R.PINA: case R.PINB: case R.PINC: case R.PIND: return;
        case R.PORTA: case R.PORTB: case R.PORTC: case R.PORTD:
        case R.DDRA: case R.DDRB: case R.DDRC: case R.DDRD:
            data[address] = value;
            if (this.onPort) this.onPort(Math.floor((R.PORTA - address) / 3), before, value);
            return;
        case R.TIFR: for (const timer of timers) timer.sync(); data[address] &= ~value; return;
        case R.GIFR: data[address] &= ~value; return;
        case R.TIMSK: for (const timer of timers) timer.sync(); break;
        case R.TCCR0: case R.TCCR2: {
            data[address] = value & 0x7f;
            const timer = timers[address === R.TCCR0 ? 0 : 2];
            const mode = value >> 6 & 1 | value >> 2 & 2; // WGMx0, WGMx1
            timer.configure(value & 7, { top: mode === 2 ? timer.compare[0] : 255, phase: mode === 1,
                buffered: mode & 1, ctc: mode === 2 });
            return;
        }
        case R.TCNT0: timers[0].setCount(value); return;
        case R.TCNT2: timers[2].setCount(value); return;
        case R.OCR0: case R.OCR2: {
            data[address] = value;
            const timer = timers[address === R.OCR0 ? 0 : 2];
            timer.setCompare(0, value);
            if (timer.ctc) this.write(address === R.OCR0 ? R.TCCR0 : R.TCCR2, data[address === R.OCR0 ? R.TCCR0 : R.TCCR2]);
            return;
        }
        case R.TCCR1A: case R.TCCR1B: data[address] = value; this.modeOfTimer1(); return;
        case R.TCNT1H: case R.OCR1AH: case R.OCR1BH: case R.ICR1H: this.high = value; return;
        case R.TCNT1L: timers[1].setCount(this.high << 8 | value); return;
        case R.OCR1AL: case R.OCR1BL: case R.ICR1L:
            data[address] = value;
            data[address + 1] = this.high;
            if (address !== R.ICR1L) timers[1].setCompare(address === R.OCR1AL ? 0 : 1, this.high << 8 | value);
            if (timers[1].top !== this.topOfTimer1()) this.modeOfTimer1();
            return;
        case R.ADCSRA: {
            data[address] = value & 0xaf | before & 0x50 & ~(value & 0x10) | value & 0x40;
            if (!(value & 0x80)) {
                data[address] &= 0xbf;
                this.adcDone = Infinity;
                this.adcFirst = true;
            } else if (value & 0x40 && !(before & 0x40)) {
                this.startConversion();
            }
            return;
        }
        case R.UDR:
            if (!(data[R.UCSRA] & 0x20) || !(data[R.UCSRB] & 8)) return;
            if (this.txDone === Infinity) {
                this.txDone = this.cycles + this.frame();
                this.txByte = value;
            } else {
                this.txNext = value;
                data[R.UCSRA] &= ~0x20;
            }
            return;
        case R.UCSRA: data[address] = before & 0xbc & ~(value & 0x40) | value & 3 | before & 0x40 & ~value; return;
        case R.UBRRH: if (!(value & 0x80)) this.ubrrh = value; return;
        case R.EECR:
            data[address] = value & 0x0c | before & 2;
            if (value & 1) {
                if (this.eeDone === Infinity) data[R.EEDR] = this.eeprom[this.eeAddress()];
                this.cycles += 4;
            }
            if ((value & 6) === 4) this.eeUnlocked = this.cycles;
            if (value & 2 && !(before & 2) && this.eeUnlocked >= 0 && this.cycles - this.eeUnlocked <= 6) {
                data[address] |= 2;
                this.eeprom[this.eeAddress()] = data[R.EEDR];
                this.eeDone = this.cycles + 127500; // 8.5 ms
                this.cycles += 2;
                data[address] &= ~4;
            }
            return;
        }
        data[address] = value;
    }
    eeAddress() { return (this.data[R.EEARH] & 1) << 8 | this.data[R.EEARL]; }

    topOfTimer1() {
        const mode = this.data[R.TCCR1A] & 3 | this.data[R.TCCR1B] >> 1 & 12;
        const compare = this.data[R.OCR1AH] << 8 | this.data[R.OCR1AL];
        const capture = this.data[R.ICR1H] << 8 | this.data[R.ICR1L];
        return [65535, 255, 511, 1023, compare, 255, 511, 1023, capture, compare, capture, compare, capture, 65535,
            capture, compare][mode];
    }
    modeOfTimer1() {
        const mode = this.data[R.TCCR1A] & 3 | this.data[R.TCCR1B] >> 1 & 12;
        this.timers[1].configure(this.data[R.TCCR1B] & 7, {
            top: this.topOfTimer1(), phase: [1, 2, 3, 8, 9, 10, 11].includes(mode),
            buffered: ![0, 4, 12, 13].includes(mode), ctc: mode === 4 || mode === 12
        });
    }

    startConversion() {
        const clock = 1 << ((this.data[R.ADCSRA] & 7) || 1);
        const channel = this.data[R.ADMUX] & 31;
        this.adcSample = Math.max(0, Math.min(1023, Math.floor(this.analog(channel, this.data[R.ADMUX] >> 6))));
        // Starts with the next edge of the ADC clock. The first one takes longer.
        this.adcDone = (Math.ceil(this.cycles / clock) + (this.adcFirst ? 25 : 13)) * clock;
        this.adcFirst = false;
    }

    /* Bring all peripherals up to date and find out when the next one needs attention. */
    events() {
        const data = this.data, now = this.cycles, enabled = data[R.TIMSK];
        let next = Infinity;
        for (let i = 0; i < 3; ++i) { // the others wait until the program reads them
            const timer = this.timers[i];
            if (enabled & timer.mask) {
                timer.sync();
                next = Math.min(next, timer.nextEvent());
            }
        }
        if (now >= this.adcDone) {
            this.adcValue = this.adcSample;
            this.adcDone = Infinity;
            data[R.ADCSRA] = data[R.ADCSRA] & 0xbf | 0x10;
            if (data[R.ADCSRA] & 0x20 && !(data[R.SFIOR] & 0xe0)) { // free running
                data[R.ADCSRA] |= 0x40;
                this.startConversion();
            }
        }
        if (now >= this.eeDone) {
            this.eeDone = Infinity;
            data[R.EECR] &= ~2;
        }
        if (now >= this.txDone) {
            this.onSerial(this.txByte);
            if (this.txNext >= 0) {
                this.txByte = this.txNext;
                this.txNext = -1;
                this.txDone += this.frame();
                data[R.UCSRA] |= 0x20;
            } else {
                this.txDone = Infinity;
                data[R.UCSRA] |= 0x40;
            }
        }
        if (now >= this.rxNext) {
            if (data[R.UCSRB] & 0x10 && !(data[R.UCSRA] & 0x80)) {
                this.rxByte = this.rx.shift();
                data[R.UCSRA] |= 0x80;
            }
            this.rxNext = this.rx.length ? now + this.frame() : Infinity;
        }
        this.next = Math.min(next, this.adcDone, this.eeDone, this.txDone, this.rxNext);
    }

    /* The vector of the most urgent interrupt, or 0. Clears its flag like the hardware. */
    interrupt() {
        const data = this.data;
        const external = data[R.GIFR] & data[R.GICR];
        if (external & 0x40) { data[R.GIFR] &= ~0x40; return V.INT0; }
        if (external & 0x80) { data[R.GIFR] &= ~0x80; return V.INT1; }
        const timer = data[R.TIFR] & data[R.TIMSK];
        if (timer) {
            for (const [mask, vector] of [[128, V.T2COMP], [64, V.T2OVF], [16, V.T1A], [8, V.T1B], [4, V.T1OVF], [1, V.T0OVF]]) {
                if (timer & mask) { data[R.TIFR] &= ~mask; return vector; }
            }
        }
        const serial = data[R.UCSRA] & data[R.UCSRB];
        if (serial & 0x80) return V.RXC;
        if (serial & 0x20) return V.UDRE;
        if (serial & 0x40) { data[R.UCSRA] &= ~0x40; return V.TXC; }
        if ((data[R.ADCSRA] & 0x18) === 0x18) { data[R.ADCSRA] &= ~0x10; return V.ADC; }
        if ((data[R.EECR] & 0x0a) === 0x08) return V.EERDY;
        if (external & 0x20) { data[R.GIFR] &= ~0x20; return V.INT2; }
        if (timer & 2) { data[R.TIFR] &= ~2; return V.T0COMP; }
        return 0;
    }

    fail(text) {
        this.stopped = text;
        return this.cycles;
    }

    push(value) {
        const data = this.data;
        const pointer = data[R.SPL] | data[R.SPH] << 8;
        if (pointer < 0x60 || pointer > RAMEND) { this.fail('The stack left the memory.'); return; }
        data[pointer] = value;
        const lower = pointer - 1;
        data[R.SPL] = lower;
        data[R.SPH] = lower >> 8;
        if (lower < this.lowestStack) this.lowestStack = lower;
    }
    pop() {
        const data = this.data;
        const pointer = (data[R.SPL] | data[R.SPH] << 8) + 1 & 0xffff;
        data[R.SPL] = pointer;
        data[R.SPH] = pointer >> 8;
        return data[pointer];
    }

    /* Load and store with check for registers. */
    load8(address) {
        return address < 0x60 && address >= 0x20 ? this.read(address) : address <= RAMEND ? this.data[address] : 0xff;
    }
    store8(address, value) {
        if (address >= 0x60) {
            if (address <= RAMEND) this.data[address] = value;
        } else if (address >= 0x20) {
            this.write(address, value);
        } else {
            this.data[address] = value;
        }
    }

    /*
     * Execute until this number of cycles. Returns the cycles reached. The numbers are
     * indices of NAMES. Written out, the browser turns them into a fast jump table.
     */
    run(until) {
        const { data, op, a: opA, b: opB, flash } = this;
        while (this.cycles < until && !this.stopped) {
            if (this.check || this.cycles >= this.next) {
                this.check = false;
                this.events();
                // The instruction after SEI and RETI always runs first.
                if (this.hold) {
                    this.hold = false;
                    this.check = true;
                } else if (this.sreg & 0x80) {
                    const vector = this.interrupt();
                    if (vector) {
                        this.push(this.pc & 255);
                        this.push(this.pc >> 8);
                        this.sreg &= 0x7f;
                        this.pc = vector;
                        this.cycles += this.sleeping ? 8 : 4;
                        this.sleeping = false;
                        this.check = true;
                        ++this.interrupts;
                    }
                }
                if (this.sleeping) {
                    const wake = Math.min(this.next, until);
                    this.asleep += Math.max(0, wake - this.cycles);
                    this.cycles = Math.max(this.cycles, wake);
                    continue;
                }
            }
            const pc = this.pc, a = opA[pc], b = opB[pc];
            let cycles = 1, target = pc + 1;
            switch (op[pc]) {
            case 0 /* ADD */: case 1 /* ADC */: {
                const x = data[a], y = data[b], carry = op[pc] === 1 /* ADC */ ? this.sreg & 1 : 0;
                const sum = x + y + carry, result = sum & 255;
                const h = (x & 15) + (y & 15) + carry > 15 ? 32 : 0;
                const v = (x ^ result) & (y ^ result) & 128, n = result & 128;
                data[a] = result;
                this.sreg = this.sreg & 0xc0 | (sum > 255 ? 1 : 0) | (result ? 0 : 2) | n >> 5 | v >> 4 | (n ^ v) >> 3 | h;
                break;
            }
            case 2 /* SUB */: case 21 /* CP */: case 4 /* SUBI */: case 23 /* CPI */:
            case 3 /* SBC */: case 22 /* CPC */: case 5 /* SBCI */: {
                const code = op[pc], x = data[a];
                const y = code === 4 /* SUBI */ || code === 23 /* CPI */ || code === 5 /* SBCI */ ? b : data[b];
                const chained = code === 3 /* SBC */ || code === 22 /* CPC */ || code === 5 /* SBCI */;
                const carry = chained ? this.sreg & 1 : 0;
                const difference = x - y - carry, result = difference & 255;
                const h = (x & 15) - (y & 15) - carry < 0 ? 32 : 0;
                const v = (x ^ y) & (x ^ result) & 128, n = result & 128;
                const z = result ? 0 : chained ? this.sreg & 2 : 2;
                this.sreg = this.sreg & 0xc0 | (difference < 0 ? 1 : 0) | z | n >> 5 | v >> 4 | (n ^ v) >> 3 | h;
                if (code !== 21 /* CP */ && code !== 22 /* CPC */ && code !== 23 /* CPI */) data[a] = result;
                break;
            }
            case 6 /* AND */: this.logic(data[a] &= data[b]); break;
            case 7 /* ANDI */: this.logic(data[a] &= b); break;
            case 8 /* OR */: this.logic(data[a] |= data[b]); break;
            case 9 /* ORI */: this.logic(data[a] |= b); break;
            case 10 /* EOR */: this.logic(data[a] ^= data[b]); break;
            case 11 /* COM */: this.logic(data[a] ^= 255); this.sreg |= 1; break;
            case 12 /* NEG */: {
                const x = data[a], result = -x & 255, n = result & 128, v = result === 128 ? 128 : 0;
                data[a] = result;
                this.sreg = this.sreg & 0xc0 | (result ? 1 : 2) | n >> 5 | v >> 4 | (n ^ v) >> 3 | ((result | x) & 8) << 2;
                break;
            }
            case 13 /* INC */: case 14 /* DEC */: {
                const up = op[pc] === 13 /* INC */, result = data[a] + (up ? 1 : -1) & 255;
                const v = result === (up ? 128 : 127) ? 128 : 0, n = result & 128;
                data[a] = result;
                this.sreg = this.sreg & 0xe1 | (result ? 0 : 2) | n >> 5 | v >> 4 | (n ^ v) >> 3;
                break;
            }
            case 15 /* MUL */: this.product(data[a] * data[b], 0); cycles = 2; break;
            case 16 /* MULS */: this.product((data[a] << 24 >> 24) * (data[b] << 24 >> 24), 0); cycles = 2; break;
            case 17 /* MULSU */: this.product((data[a] << 24 >> 24) * data[b], 0); cycles = 2; break;
            case 18 /* FMUL */: this.product(data[a] * data[b], 1); cycles = 2; break;
            case 19 /* FMULS */: this.product((data[a] << 24 >> 24) * (data[b] << 24 >> 24), 1); cycles = 2; break;
            case 20 /* FMULSU */: this.product((data[a] << 24 >> 24) * data[b], 1); cycles = 2; break;
            case 68 /* LSR */: case 69 /* ROR */: case 70 /* ASR */: {
                const x = data[a], code = op[pc];
                const result = x >> 1 | (code === 69 /* ROR */ ? (this.sreg & 1) << 7 : code === 70 /* ASR */ ? x & 128 : 0);
                const c = x & 1, n = result >> 7, v = n ^ c;
                data[a] = result;
                this.sreg = this.sreg & 0xe0 | c | (result ? 0 : 2) | n << 2 | v << 3 | (n ^ v) << 4;
                break;
            }
            case 71 /* SWAP */: data[a] = data[a] >> 4 | data[a] << 4; break;
            case 25 /* MOV */: data[a] = data[b]; break;
            case 26 /* MOVW */: data[a] = data[b]; data[a + 1] = data[b + 1]; break;
            case 27 /* LDI */: data[a] = b; break;
            case 78 /* ADIW */: case 79 /* SBIW */: {
                const x = data[a] | data[a + 1] << 8, add = op[pc] === 78 /* ADIW */;
                const result = (add ? x + b : x - b) & 0xffff;
                const n = result >> 15, v = (add ? ~x & result : x & ~result) >> 15 & 1;
                const c = (add ? ~result & x : result & ~x) >> 15 & 1;
                data[a] = result;
                data[a + 1] = result >> 8;
                this.sreg = this.sreg & 0xe0 | c | (result ? 0 : 2) | n << 2 | v << 3 | (n ^ v) << 4;
                cycles = 2;
                break;
            }
            case 66 /* BRBS */: if (this.sreg & b) { target = a; cycles = 2; } break;
            case 67 /* BRBC */: if (!(this.sreg & b)) { target = a; cycles = 2; } break;
            case 54 /* RJMP */: target = a; cycles = 2; break;
            case 56 /* JMP */: target = a; cycles = 3; break;
            case 55 /* IJMP */: target = data[30] | data[31] << 8; cycles = 2; break;
            case 57 /* RCALL */: case 59 /* CALL */: case 58 /* ICALL */: {
                const back = op[pc] === 59 /* CALL */ ? pc + 2 : pc + 1;
                this.push(back & 255);
                this.push(back >> 8);
                target = op[pc] === 58 /* ICALL */ ? data[30] | data[31] << 8 : a;
                cycles = op[pc] === 59 /* CALL */ ? 4 : 3;
                break;
            }
            case 60 /* RET */: target = this.pop() << 8; target |= this.pop(); cycles = 4; break;
            case 61 /* RETI */:
                target = this.pop() << 8;
                target |= this.pop();
                this.sreg |= 0x80;
                this.check = this.hold = true;
                cycles = 4;
                break;
            case 28 /* LDS */: data[a] = this.load8(b); target = pc + 2; cycles = 2; break;
            case 29 /* STS */: this.store8(b, data[a]); target = pc + 2; cycles = 2; break;
            case 30 /* LDX */: data[a] = this.load8(data[26] | data[27] << 8); cycles = 2; break;
            case 31 /* LDXP */: data[a] = this.load8(this.step(26, 0, 1)); cycles = 2; break;
            case 32 /* LDMX */: data[a] = this.load8(this.step(26, -1, -1)); cycles = 2; break;
            case 33 /* LDYP */: data[a] = this.load8(this.step(28, 0, 1)); cycles = 2; break;
            case 34 /* LDMY */: data[a] = this.load8(this.step(28, -1, -1)); cycles = 2; break;
            case 36 /* LDZP */: data[a] = this.load8(this.step(30, 0, 1)); cycles = 2; break;
            case 37 /* LDMZ */: data[a] = this.load8(this.step(30, -1, -1)); cycles = 2; break;
            case 35 /* LDDY */: data[a] = this.load8((data[28] | data[29] << 8) + b & 0xffff); cycles = 2; break;
            case 38 /* LDDZ */: data[a] = this.load8((data[30] | data[31] << 8) + b & 0xffff); cycles = 2; break;
            case 39 /* STX */: this.store8(data[26] | data[27] << 8, data[a]); cycles = 2; break;
            case 40 /* STXP */: this.store8(this.step(26, 0, 1), data[a]); cycles = 2; break;
            case 41 /* STMX */: this.store8(this.step(26, -1, -1), data[a]); cycles = 2; break;
            case 42 /* STYP */: this.store8(this.step(28, 0, 1), data[a]); cycles = 2; break;
            case 43 /* STMY */: this.store8(this.step(28, -1, -1), data[a]); cycles = 2; break;
            case 45 /* STZP */: this.store8(this.step(30, 0, 1), data[a]); cycles = 2; break;
            case 46 /* STMZ */: this.store8(this.step(30, -1, -1), data[a]); cycles = 2; break;
            case 44 /* STDY */: this.store8((data[28] | data[29] << 8) + b & 0xffff, data[a]); cycles = 2; break;
            case 47 /* STDZ */: this.store8((data[30] | data[31] << 8) + b & 0xffff, data[a]); cycles = 2; break;
            case 48 /* LPM */: case 49 /* LPMP */: {
                const address = op[pc] === 48 /* LPM */ ? data[30] | data[31] << 8 : this.step(30, 0, 1);
                const word = flash[address >> 1 & FLASH_WORDS - 1];
                data[a] = address & 1 ? word >> 8 : word;
                cycles = 3;
                break;
            }
            case 50 /* IN */: data[a] = this.read(b); break;
            case 51 /* OUT */:
                if (b === R.SREG && data[a] & 0x80 && !(this.sreg & 0x80)) this.hold = true;
                this.write(b, data[a]);
                break;
            case 52 /* PUSH */: this.push(data[a]); cycles = 2; break;
            case 53 /* POP */: data[a] = this.pop(); cycles = 2; break;
            case 74 /* SBI */: this.write(a, this.read(a) | b); cycles = 2; break;
            case 75 /* CBI */: this.write(a, this.read(a) & ~b); cycles = 2; break;
            case 24 /* CPSE */: case 62 /* SBRC */: case 63 /* SBRS */: case 64 /* SBIC */: case 65 /* SBIS */: {
                const code = op[pc];
                const skip = code === 24 /* CPSE */ ? data[a] === data[b] : code === 62 /* SBRC */ ? !(data[a] & b) :
                    code === 63 /* SBRS */ ? data[a] & b : code === 64 /* SBIC */ ? !(this.read(a) & b) : this.read(a) & b;
                if (skip) {
                    const after = op[target];
                    const long = after === 56 /* JMP */ || after === 59 /* CALL */ || after === 28 /* LDS */ || after === 29 /* STS */;
                    target += long ? 2 : 1;
                    cycles = long ? 3 : 2;
                }
                break;
            }
            case 76 /* BST */: this.sreg = data[a] & b ? this.sreg | 64 : this.sreg & ~64; break;
            case 77 /* BLD */: data[a] = this.sreg & 64 ? data[a] | b : data[a] & ~b; break;
            case 72 /* BSET */:
                this.sreg |= 1 << a;
                if (a === 7) this.check = this.hold = true;
                break;
            case 73 /* BCLR */: this.sreg &= ~(1 << a); break;
            case 81 /* SLEEP */:
                if (data[R.MCUCR] & 0x40) this.sleeping = this.check = true;
                break;
            case 80 /* NOP */: break;
            default:
                return this.fail('The program reached memory without instructions.');
            }
            this.pc = target & FLASH_WORDS - 1;
            this.cycles += cycles;
        }
        return this.cycles;
    }

    logic(result) {
        const n = result & 128;
        this.sreg = this.sreg & 0xe1 | (result ? 0 : 2) | n >> 5 | n >> 3;
    }
    product(value, shift) {
        value &= 0xffff;
        const carry = value >> 15;
        value = value << shift & 0xffff;
        this.data[0] = value;
        this.data[1] = value >> 8;
        this.sreg = this.sreg & 0xfc | carry | (value ? 0 : 2);
    }
    /* Pointer register with increment or decrement. Returns the address to use. */
    step(register, before, change) {
        const data = this.data, pointer = data[register] | data[register + 1] << 8;
        const changed = pointer + change & 0xffff;
        data[register] = changed;
        data[register + 1] = changed >> 8;
        return pointer + before & 0xffff;
    }
}

/* Intel HEX as exported by the Arduino IDE. Returns the bytes of the flash. */
function parseHex(text) {
    const bytes = [];
    let base = 0, ended = false;
    text.split(/\r?\n/).forEach((line, number) => {
        line = line.trim();
        if (!line || ended) return;
        const values = /^:([0-9a-f]{2}){5,}$/i.test(line) ? line.slice(1).match(/../g).map(v => parseInt(v, 16)) : null;
        if (!values || values.length !== values[0] + 5 || values.reduce((x, y) => x + y) & 255) {
            throw new Error(`Line ${number + 1} is not valid Intel HEX.`);
        }
        const address = base + (values[1] << 8 | values[2]);
        if (values[3] === 0) values.slice(4, -1).forEach((v, i) => { bytes[address + i] = v; });
        else if (values[3] === 1) ended = true;
        else if (values[3] === 2) base = (values[4] << 8 | values[5]) << 4;
        else if (values[3] === 4) base = (values[4] << 8 | values[5]) * 65536;
    });
    if (!ended) throw new Error('The HEX file is not complete.');
    if (bytes.length > FLASH_WORDS * 2) throw new Error('The program does not fit into 16 KB.');
    return Uint8Array.from({ length: bytes.length }, (_, i) => bytes[i] ?? 0xff);
}

root.Nibo = Object.assign(root.Nibo || {}, { Avr, parseHex, registers: R, RAMEND });
})(typeof globalThis !== 'undefined' ? globalThis : this);
