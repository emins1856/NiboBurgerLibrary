/*
 * NiboBurgerLib link: two robots that face each other exchange numbers with the
 * infrared LEDs and sensors of their inner front bricks (FL, FR). EXPERIMENTAL:
 * the range on real robots is unknown. BSD licence, see LICENSE.
 *
 *   sendMessage(42);
 *
 *   uint8_t number;
 *   if (receiveMessage(number, 500)) ...   // listen for up to 500 ms
 *
 * Both functions wait and use the sensors alone. Buttons, obstacles and floor
 * sensors keep their last readings meanwhile. Movements go on, so stop the robot
 * first. A message takes 37 ms. The other robot must already be listening, so
 * send again if there is no answer.
 */
#ifndef NIBO_LINK_H
#define NIBO_LINK_H

#include "NiboBurgerLib.h"

namespace NiboBurger {

void sendMessage(uint8_t number);

/* Wait for a complete, correct message. False if there is none in this time. */
bool receiveMessage(uint8_t &number, uint16_t ms = 200);

} // namespace NiboBurger

#endif
