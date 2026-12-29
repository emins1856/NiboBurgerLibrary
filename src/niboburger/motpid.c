/*  BSD-License:

Copyright (c) 2007 by Nils Springob, nicai-systems, Germany

All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

  * Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.
  * Redistributions in binary form must reproduce the above copyright notice,
    this list of conditions and the following disclaimer in the documentation
    and/or other materials provided with the distribution.
  * Neither the name nicai-systems nor the names of its contributors may be
    used to endorse or promote products derived from this software without
    specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*/

/*! @file    motpid.c
 *  @brief   Zuordnung der physikalischen Pins zu symbolischen Namen
 *  @author  Nils Springob (nils.springob@nicai-systems.com)
 *  @date    2015-06-06
 */

#include <stdint.h>
#include <util/atomic.h>
#include "niboburger/base.h"
#include "niboburger/motion.h"
#include "niboburger/motpid.h"
#include "niboburger/odometry.h"

/*
 * Original motor control interface on top of the 2026 drive controller.
 *
 * The original regulator filtered 50 * ticks per 10 ms, so its "ticks per
 * second" were worth two encoder ticks per second. The factor below keeps the
 * nominal speed of existing sketches.
 */
#define LEGACY_SPEED_FACTOR 2

extern volatile int16_t odometry_left;
extern volatile int16_t odometry_right;

static int16_t legacy_speed(int16_t speed) {
  if (speed > MOTION_MAX_SPEED) speed = MOTION_MAX_SPEED;
  if (speed < -MOTION_MAX_SPEED) speed = -MOTION_MAX_SPEED;
  return speed * LEGACY_SPEED_FACTOR;
}

void motpid_init() {
  motion_init();
}

void motpid_release() {
  if (motion_state() != MOTION_IDLE) motion_off();
}

void motpid_setPwm(int16_t left, int16_t right) {
  motion_pwm(left, right);
}

void motpid_stop(uint8_t immediate) {
  if (immediate) {
    motion_off();
  } else {
    motion_speed(0, 0);
  }
}

void motpid_setSpeed(int16_t left, int16_t right) {
  motion_speed(legacy_speed(left), legacy_speed(right));
}

void motpid_setTarget(int16_t left, int16_t right, uint16_t speed) {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    motpid_setTargetRel((int16_t)((uint16_t)left - (uint16_t)odometry_left),
                        (int16_t)((uint16_t)right - (uint16_t)odometry_right), speed);
  }
}

void motpid_setTargetRel(int16_t left, int16_t right, uint16_t speed) {
  if (speed > MOTION_MAX_SPEED) speed = MOTION_MAX_SPEED;
  motion_move(left, right, speed * LEGACY_SPEED_FACTOR);
}

uint16_t motpid_getTargetDist() {
  return motion_remaining();
}
