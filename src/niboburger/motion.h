/*
 * NiboBurgerLib drive controller.
 * Copyright (c) 2026 NiboBurgerLib contributors. BSD licence, see LICENSE.
 *
 * Integer-only position tracking for both wheels at 100 Hz. All distances are
 * odometry ticks and all speeds are ticks per second. The C++ functions in
 * NiboBurgerLib.h convert millimetres and degrees to these units.
 */
#ifndef NIBOBURGER_MOTION_H
#define NIBOBURGER_MOTION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
  MOTION_IDLE = 0,  /* motors off or under direct PWM control */
  MOTION_SPEED,     /* closed-loop speed until the next command */
  MOTION_MOVE,      /* move to a target in progress */
  MOTION_DONE,      /* last move reached its target, motors off */
  MOTION_STALLED,   /* a wheel stopped turning, motors off */
  MOTION_TIMEOUT    /* a move or the next command took too long, motors off */
};

/* Fastest accepted command. Real wheels reach about 100 ticks/s. */
#define MOTION_MAX_SPEED 500

/* Start PWM, odometry and the 100 Hz controller with motors stopped. */
void motion_init(void);

/* Switch both motors off at once. The bridge brakes the wheels. */
void motion_off(void);

/* Direct PWM, -1022 to 1022, without speed control. */
void motion_pwm(int16_t left, int16_t right);

/*
 * Ramp both wheels to a speed and hold it. After a stall, repeating the same
 * command has no effect. Send another command or motion_off() first.
 */
void motion_speed(int16_t left, int16_t right);

/* Turn each wheel by a tick count. Both wheels finish together. */
void motion_move(int16_t left, int16_t right, uint16_t speed);

/*
 * Switch the motors off if motion_speed() or motion_pwm() is not repeated
 * within this time. 0 switches the check off, which is the default.
 */
void motion_set_timeout(uint16_t ms);

/* One of the MOTION_ states above. */
uint8_t motion_state(void);

/* Unfinished ticks of the current move, left plus right. */
uint16_t motion_remaining(void);

/* Speed ramp in ticks/s^2, in steps of 12.5. */
void motion_set_acceleration(uint16_t acceleration);

/*
 * kp: PWM per tick of position error.
 * ki: PWM per second for each tick of position error.
 * ff: PWM per tick/s of commanded speed.
 */
void motion_set_gains(uint8_t kp, uint8_t ki, uint8_t ff);

/*
 * What one motor needs: PWM to overcome friction, and PWM per tick/s times 8.
 * wheel is 0 for left and 1 for right. Defaults are 40 and 64.
 */
void motion_set_model(uint8_t wheel, uint16_t friction, uint8_t feed);

typedef struct {
  int16_t lag_left;  /* ticks behind the commanded position */
  int16_t lag_right;
  int16_t pwm_left;  /* -1022 to 1022 */
  int16_t pwm_right;
} motion_status_t;

void motion_get_status(motion_status_t *status);

/* Called 100 times per second from the drive interrupt, interrupts enabled. */
extern void (*volatile motion_hook)(void);

#ifdef __cplusplus
}
#endif
#endif
