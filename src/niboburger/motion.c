/*
 * NiboBurgerLib drive controller.
 * Copyright (c) 2026 NiboBurgerLib contributors. BSD licence, see LICENSE.
 *
 * The encoders deliver at most about one tick per 10 ms, too coarse for a
 * direct speed measurement. Each wheel therefore follows a reference position
 * that advances at the commanded speed. The remaining error is the distance
 * the wheel lags behind, so the average speed is exact and two wheels with
 * equal references keep the robot straight.
 *
 * Units: one tick is 800 position units. With 100 updates per second, a speed
 * of 1 tick/s is 8 units per update. This keeps the arithmetic in integers.
 */
#include <avr/interrupt.h>
#include <avr/io.h>
#include <stdlib.h>
#include <util/atomic.h>

#include "niboburger/base.h"
#include "niboburger/clock.h"
#include "niboburger/iodefs.h"
#include "niboburger/motion.h"
#include "niboburger/motpwm.h"
#include "niboburger/odometry.h"

enum {
  UNITS_PER_TICK = 800,
  UNITS_PER_SPEED = 8,
  MAX_LAG = 16 * UNITS_PER_TICK, /* the reference waits beyond this error */
  ERROR_LIMIT = 32 * UNITS_PER_TICK, /* keeps the sums within 16 bits */
  STALL_LAG = 8 * UNITS_PER_TICK,
  STALL_UPDATES = 100,           /* 1 s without a tick while far behind */
  SETTLE_UPDATES = 50,           /* without a tick after the path ended */
  SHORT_UPDATES = 150,           /* the same, but still short of the target */
  STANDSTILL_UPDATES = 8,        /* motor off and no tick before reversing */
  MAX_WAIT_UPDATES = 50,         /* in case an encoder flickers at rest */
  MAX_CARRY = 4,                 /* ticks corrected in the next move */
  MIN_CARRY_LENGTH = 16,
  MIN_SPEED = 5 * UNITS_PER_SPEED,
  FRICTION_PWM = 40,             /* start-up offset of the original library */
  FEED_FORWARD = 64,             /* 8 PWM per tick/s */
  MAX_PWM = 1022,
  RATIO_ONE = 16384
};

typedef struct {
  int16_t target;     /* commanded speed, signed */
  int16_t speed;      /* ramped speed, signed */
  int16_t error;      /* reference minus wheel, positive when lagging */
  int32_t integral;   /* PWM << 16 */
  uint16_t ratio;     /* share of the leading wheel's path */
  uint16_t remainder;
  uint16_t friction;  /* PWM that only overcomes friction */
  uint8_t feed;       /* PWM per tick/s, times 8 */
  int8_t direction;   /* -1, 0 or 1 */
  uint8_t idle;       /* updates without a tick while far behind */
  uint8_t still;      /* updates without a tick and without power */
} wheel_t;

extern int16_t motpwm_motor_l; /* power without sign, 0 to 511 */
extern int16_t motpwm_motor_r;
extern volatile int8_t odometry_pid_left;
extern volatile int8_t odometry_pid_right;
extern volatile int16_t odometry_left;
extern volatile int16_t odometry_right;

static wheel_t wheels[2] = {
  {.friction = FRICTION_PWM, .feed = FEED_FORWARD},
  {.friction = FRICTION_PWM, .feed = FEED_FORWARD}
};
static volatile uint8_t state;
static uint8_t acceleration = 16;
static uint16_t gain_p = 24 * 82; /* PWM per unit << 16 */
static uint8_t gain_i = 33;       /* PWM per unit and update << 16 */

static uint32_t path_left;        /* units until the reference arrives */
static int16_t path_speed;
static int16_t path_cruise;
static uint16_t path_timeout;
static uint8_t settle;
static uint8_t waiting;           /* a new move waits for standstill */
static uint16_t command_timeout;  /* updates, 0 is off */
static uint16_t command_left;
void (*volatile motion_hook)(void);
static int16_t goal_left;
static int16_t goal_right;

static void wheel_start(wheel_t *wheel, int8_t direction)
{
  wheel->direction = direction;
  wheel->error = 0;
  wheel->integral = 0;
  wheel->idle = 0;
}

static void __attribute__((noinline)) halt(uint8_t new_state)
{
  state = new_state;
  motpwm_stop();
}

static int8_t sign(int16_t value)
{
  return (value > 0) - (value < 0);
}

/*
 * The encoder has no direction signal. Ticks get their sign from the bridge
 * direction, so it may only change while the wheel stands still.
 */
static uint8_t blocks_reversal(const wheel_t *wheel, int8_t direction, uint8_t backward)
{
  return direction && (direction < 0) != backward && wheel->still < STANDSTILL_UPDATES;
}

static uint8_t __attribute__((noinline)) must_wait(int16_t left, int16_t right)
{
  static uint8_t waited;
  if ((blocks_reversal(&wheels[0], sign(left),
                       get_output_groupbit(IO_MOTOR, DIR_LEFT) != 0) ||
       blocks_reversal(&wheels[1], sign(right),
                       get_output_groupbit(IO_MOTOR, DIR_RIGHT) == 0)) &&
      waited < MAX_WAIT_UPDATES) {
    ++waited;
    return 1;
  }
  waited = 0;
  return 0;
}

static void __attribute__((noinline)) observe(wheel_t *wheel, int8_t ticks, int16_t pwm)
{
  if (ticks || pwm) {
    wheel->still = 0;
  } else if (wheel->still < STANDSTILL_UPDATES) {
    ++wheel->still;
  }
}

/* Ramp towards the target. A reversal always passes through standstill. */
static void ramp(wheel_t *wheel, uint8_t wait)
{
  int16_t speed = wheel->speed;
  int16_t goal = wheel->target;
  if (speed == 0) {
    int8_t direction = wait ? 0 : sign(goal);
    if (direction != wheel->direction) wheel_start(wheel, direction);
    if (!direction) return;
  } else if ((speed ^ goal) < 0) {
    goal = 0;
  }
  if (speed < goal) {
    speed += acceleration;
    if (speed > goal) speed = goal;
  } else if (speed > goal) {
    speed -= acceleration;
    if (speed < goal) speed = goal;
  }
  wheel->speed = speed;
}

/* Trapezoidal profile along the longer wheel path. */
static uint16_t advance_path(void)
{
  int16_t speed = path_speed;
  uint32_t distance = path_left;
  if (distance > 0x3fffff) distance = 0x3fffff; /* far from braking */
  if ((uint32_t)speed * (uint16_t)speed >= distance * (2 * (uint16_t)acceleration)) {
    speed -= acceleration;
  } else if (speed < path_cruise) {
    speed += acceleration;
  }
  if (speed > path_cruise) speed = path_cruise;
  if (speed < MIN_SPEED) speed = MIN_SPEED;
  if ((uint16_t)speed > path_left) speed = path_left;
  path_left -= speed;
  path_speed = speed;
  return speed;
}

/* The wheel's share of the path. Carrying the remainder avoids drift. */
static int16_t path_share(wheel_t *wheel, uint16_t step)
{
  uint32_t product = (uint32_t)step * wheel->ratio + wheel->remainder;
  wheel->remainder = product & (RATIO_ONE - 1);
  return product >> 14;
}

/* True once the wheel itself, not only its reference, is at the target. */
static uint8_t arrived(const wheel_t *wheel)
{
  if (path_left > UINT16_MAX) return 0;
  uint16_t ahead = (path_left * wheel->ratio) >> 14;
  return wheel->error <= 0 && (uint16_t)-wheel->error >= ahead;
}

/*
 * Returns the signed PWM command for one wheel. While the reference waits for
 * the other wheel, "held" removes the feed-forward so that this one waits too.
 */
static int16_t control(wheel_t *wheel, uint16_t step, int8_t ticks, uint8_t held)
{
  int8_t direction = wheel->direction;
  if (!direction) return 0;
  if (direction < 0) ticks = -ticks;

  int16_t error = wheel->error;
  if (error > ERROR_LIMIT) error = ERROR_LIMIT;
  if (error < -ERROR_LIMIT) error = -ERROR_LIMIT;
  error += (int16_t)step - ticks * UNITS_PER_TICK;
  wheel->error = error;

  if (ticks || error < STALL_LAG) {
    wheel->idle = 0;
  } else {
    ++wheel->idle;
  }

  uint16_t speed = wheel->speed < 0 ? -wheel->speed : wheel->speed;
  if (held && error < MAX_LAG) speed = 0;
  int16_t pwm = wheel->friction + (uint16_t)(((uint32_t)speed * wheel->feed) >> 6);
  pwm += (int16_t)(((int32_t)error * gain_p) >> 16);
  pwm += (int16_t)(wheel->integral >> 16);
  if (pwm < MAX_PWM || error < 0) {
    int32_t integral = wheel->integral + (int32_t)error * gain_i;
    /* Hold the correction within a sensible band. */
    if (integral > 800L << 16) integral = 800L << 16;
    if (integral < -(400L << 16)) integral = -(400L << 16);
    wheel->integral = integral;
  }
  /* Tick signs follow the commanded direction, so never push backwards. */
  if (pwm < 0) pwm = 0;
  if (pwm > MAX_PWM) pwm = MAX_PWM;
  return direction < 0 ? -pwm : pwm;
}

/*
 * A wheel that stopped a few ticks short needs more power than the usual gains
 * provide in time. Add 400 PWM steps per second until it moves.
 */
static uint8_t is_short(wheel_t *wheel)
{
  if (wheel->error <= UNITS_PER_TICK) return 0;
  wheel->integral += 4L << 16;
  return 1;
}

/* Runs with interrupts enabled. Data shared with other interrupts is guarded. */
static void update(void)
{
  int8_t ticks_left;
  int8_t ticks_right;
  ATOMIC_BLOCK(ATOMIC_FORCEON) {
    ticks_left = odometry_pid_left;
    ticks_right = odometry_pid_right;
    odometry_pid_left = 0;
    odometry_pid_right = 0;
  }

  wheel_t *left = &wheels[0];
  wheel_t *right = &wheels[1];
  observe(left, ticks_left, motpwm_motor_l);
  observe(right, ticks_right, motpwm_motor_r);

  if (command_left && --command_left == 0) {
    halt(MOTION_TIMEOUT);
    return;
  }

  uint16_t step_left = 0;
  uint16_t step_right = 0;
  /* If one wheel cannot follow, both references wait and the course holds. */
  uint8_t held = left->error >= MAX_LAG || right->error >= MAX_LAG;

  if (state == MOTION_SPEED) {
    uint8_t wait = must_wait(left->target, right->target);
    ramp(left, wait);
    ramp(right, wait);
    if (!left->target && !right->target && !left->direction && !right->direction) {
      halt(MOTION_IDLE);
      return;
    }
    if (!held) {
      step_left = left->speed < 0 ? -left->speed : left->speed;
      step_right = right->speed < 0 ? -right->speed : right->speed;
    }
  } else if (state == MOTION_MOVE) {
    if (--path_timeout == 0) {
      halt(MOTION_TIMEOUT);
      return;
    }
    if (waiting) {
      if (must_wait(left->direction, right->direction)) {
        /* Still rolling the other way. Those ticks lengthen the path. */
        control(left, 0, ticks_left, 1);
        control(right, 0, ticks_right, 1);
        return;
      }
      waiting = 0;
    }
    if (arrived(left) && arrived(right)) {
      halt(MOTION_DONE);
      return;
    }
    if (path_left == 0) {
      left->speed = 0;
      right->speed = 0;
      uint8_t missing = is_short(left);
      missing |= is_short(right);
      if (ticks_left || ticks_right) {
        settle = 0;
      } else if (++settle >= SETTLE_UPDATES) {
        /*
         * One missing tick is within the encoder resolution. Otherwise wait
         * longer, since a weak motor needs time to build up power.
         */
        if (!missing || settle >= SHORT_UPDATES) {
          halt(missing ? MOTION_STALLED : MOTION_DONE);
          return;
        }
      }
    } else if (!held) {
      uint16_t step = advance_path();
      step_left = path_share(left, step);
      step_right = path_share(right, step);
      left->speed = step_left;
      right->speed = step_right;
    }
  } else {
    return;
  }

  int16_t pwm_left = control(left, step_left, ticks_left, held);
  int16_t pwm_right = control(right, step_right, ticks_right, held);
  if (state == MOTION_MOVE) {
    /* A wheel that is early must not push past its target. */
    if (arrived(left)) pwm_left = 0;
    if (arrived(right)) pwm_right = 0;
  }
  if (left->idle >= STALL_UPDATES || right->idle >= STALL_UPDATES) {
    halt(MOTION_STALLED);
    return;
  }
  ATOMIC_BLOCK(ATOMIC_FORCEON) {
    motpwm_setLeft(pwm_left);
    motpwm_setRight(pwm_right);
  }
}

/*
 * Timer0 runs freely at 234375 Hz for the Arduino clock. Its spare compare
 * channel wraps every 256 counts. Moving it by 40 once per ten matches gives
 * 40 + 9 * 256 = 2344 counts, or 10.001 ms. The Arduino clock is unaffected.
 *
 * The calculation takes up to a few hundred microseconds. Other interrupts stay
 * enabled meanwhile, so that serial data and encoder edges are not delayed. The
 * main program cannot run in between, and the next match is 1 ms away.
 */
ISR(TIMER0_COMP_vect)
{
  static uint8_t matches = 10;
  if (--matches) return;
  matches = 10;
  OCR0 += 40;
  clock_inc_irq(10, 0);
  sei();
  update();
  if (motion_hook) motion_hook();
  cli();
}

void motion_init(void)
{
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    motpwm_init();
    motpwm_stop();
    odometry_init();
    state = MOTION_IDLE;
    TIMSK |= _BV(OCIE0);
  }
}

void motion_off(void)
{
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    halt(MOTION_IDLE);
    command_left = 0;
  }
}

void motion_pwm(int16_t left, int16_t right)
{
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    state = MOTION_IDLE;
    command_left = left || right ? command_timeout : 0;
    motpwm_setLeft(left);
    motpwm_setRight(right);
  }
}

static int16_t to_units(int16_t speed)
{
  if (speed > MOTION_MAX_SPEED) speed = MOTION_MAX_SPEED;
  if (speed < -MOTION_MAX_SPEED) speed = -MOTION_MAX_SPEED;
  return speed * UNITS_PER_SPEED;
}

void motion_speed(int16_t left, int16_t right)
{
  left = to_units(left);
  right = to_units(right);
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    /* A program that repeats its command must not push a blocked wheel again. */
    if (state == MOTION_STALLED && left == wheels[0].target && right == wheels[1].target) {
      return;
    }
    command_left = left || right ? command_timeout : 0;
    if (state != MOTION_SPEED) {
      for (uint8_t i = 0; i < 2; ++i) {
        /* Continue smoothly from a move. Otherwise start from standstill. */
        if (state != MOTION_MOVE) {
          wheels[i].speed = 0;
          wheel_start(&wheels[i], 0);
        } else if (wheels[i].direction < 0) {
          wheels[i].speed = -wheels[i].speed;
        }
      }
      if (state != MOTION_MOVE) {
        odometry_pid_left = 0;
        odometry_pid_right = 0;
      }
      state = MOTION_SPEED;
    }
    wheels[0].target = left;
    wheels[1].target = right;
  }
}

/* The previous move may have ended a tick early or late. Make up for it. */
static int16_t carry(int16_t length, int16_t goal, int16_t count)
{
  int16_t rest = (int16_t)((uint16_t)goal - (uint16_t)count);
  if (abs(rest) > MAX_CARRY || abs(length) < MIN_CARRY_LENGTH) return length;
  if (sign(length) == sign(rest) && abs(length) > INT16_MAX - MAX_CARRY) return length;
  return length + rest;
}

void motion_move(int16_t left, int16_t right, uint16_t speed)
{
  if (left < -INT16_MAX) left = -INT16_MAX;
  if (right < -INT16_MAX) right = -INT16_MAX;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if (state == MOTION_DONE) {
      left = carry(left, goal_left, odometry_left);
      right = carry(right, goal_right, odometry_right);
    }
  }
  uint16_t length_left = left < 0 ? -(uint16_t)left : (uint16_t)left;
  uint16_t length_right = right < 0 ? -(uint16_t)right : (uint16_t)right;
  uint16_t longest = length_left > length_right ? length_left : length_right;
  if (speed > MOTION_MAX_SPEED) speed = MOTION_MAX_SPEED;
  if (speed < 5) speed = 5;

  uint16_t ratio_left = 0;
  uint16_t ratio_right = 0;
  uint32_t updates = 0;
  if (longest) {
    ratio_left = (uint32_t)length_left * RATIO_ONE / longest;
    ratio_right = (uint32_t)length_right * RATIO_ONE / longest;
    /*
     * Twice the travel time plus 5 s covers ramps, load and settling. Speeds
     * above 60 ticks/s may be out of reach, so they do not shorten the limit.
     */
    updates = (uint32_t)longest * 200 / (speed < 60 ? speed : 60) + 500;
    if (updates > UINT16_MAX) updates = UINT16_MAX;
  }

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    halt(longest ? MOTION_MOVE : MOTION_DONE);
    odometry_pid_left = 0;
    odometry_pid_right = 0;
    goal_left = (int16_t)((uint16_t)odometry_left + (uint16_t)left);
    goal_right = (int16_t)((uint16_t)odometry_right + (uint16_t)right);
    path_left = (uint32_t)longest * UNITS_PER_TICK;
    path_speed = 0;
    path_cruise = speed * UNITS_PER_SPEED;
    path_timeout = updates;
    settle = 0;
    waiting = 1;
    command_left = 0;
    wheels[0].ratio = ratio_left;
    wheels[1].ratio = ratio_right;
    wheels[0].remainder = RATIO_ONE / 2;
    wheels[1].remainder = RATIO_ONE / 2;
    wheels[0].speed = 0;
    wheels[1].speed = 0;
    wheels[0].target = 0;
    wheels[1].target = 0;
    wheel_start(&wheels[0], sign(left));
    wheel_start(&wheels[1], sign(right));
  }
}

void motion_set_timeout(uint16_t ms)
{
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    command_timeout = ms / 10 + (ms % 10 != 0);
    command_left = 0;
  }
}

uint8_t motion_state(void)
{
  return state;
}

uint16_t motion_remaining(void)
{
  uint16_t remaining = 0;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if (state == MOTION_MOVE) {
      remaining = abs((int16_t)((uint16_t)goal_left - (uint16_t)odometry_left));
      remaining += abs((int16_t)((uint16_t)goal_right - (uint16_t)odometry_right));
    }
  }
  return remaining;
}

void motion_set_acceleration(uint16_t ticks_per_s2)
{
  if (ticks_per_s2 > 3000) ticks_per_s2 = 3000;
  uint8_t step = (ticks_per_s2 * 2 + 12) / 25;
  acceleration = step ? step : 1;
}

void motion_set_gains(uint8_t kp, uint8_t ki, uint8_t ff)
{
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    gain_p = kp * 82U;                        /* 65536 / 800 */
    gain_i = ((uint16_t)ki * 210U + 128) >> 8; /* 65536 / 80000 */
    if (ff > 16) ff = 16;
    wheels[0].feed = ff * 8;
    wheels[1].feed = ff * 8;
  }
}

void motion_set_model(uint8_t wheel, uint16_t friction, uint8_t feed)
{
  if (wheel > 1) return;
  if (friction > 400) friction = 400;
  if (feed > 160) feed = 160;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    wheels[wheel].friction = friction;
    wheels[wheel].feed = feed;
  }
}

void motion_get_status(motion_status_t *status)
{
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    uint8_t running = state == MOTION_SPEED || state == MOTION_MOVE;
    status->lag_left = running ? wheels[0].error / UNITS_PER_TICK : 0;
    status->lag_right = running ? wheels[1].error / UNITS_PER_TICK : 0;
    status->pwm_left = motpwm_getLeft();
    status->pwm_right = motpwm_getRight();
  }
}
