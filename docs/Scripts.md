# Scripts

A script is a short text that moves the robot. You can write one without knowing C++. The ScriptRobot example receives new scripts over the serial port, also in the [simulator](Simulator.md).

```
4(F200 L90)
```

This drives a square: four times 200 mm forward and a quarter turn to the left.

| Command | Meaning | Without a number |
| --- | --- | --- |
| `F200` | Forward, mm | 100 |
| `B200` | Backward, mm | 100 |
| `L90` | Turn left, degrees | 90 |
| `R90` | Turn right, degrees | 90 |
| `U500` | Forward until something is ahead, at most this many mm | 100 |
| `V80` | Speed for `F`, `B` and `U`, mm/s | Not allowed |
| `W500` | Wait, ms | 1000 |
| `P` | Wait until a button was pressed and released | |
| `N5` | Show a number from 0 to 15 on the LEDs | 0 |
| `X` | End | |
| `4( )` | Repeat four times | |
| `0( )` | Repeat forever | |
| `?( )` | Only if something is ahead | |
| `!( )` | Only if nothing is ahead | |

Small letters, spaces and commas are allowed. Numbers go up to 3000. Up to four brackets can be inside each other, and a script has at most 250 characters.

## Examples

| Script | What it does |
| --- | --- |
| `3(F150 L120)` | Triangle |
| `6(F100 L60)` | Hexagon |
| `P U800 W500 L180 F300` | Waits for a button, drives to an obstacle, turns round and comes back |
| `0(U1000 ?(B50 R110))` | Drives around and turns away from obstacles, forever |

The robot stops at a mistake in the script or when a wheel is blocked. `position()` returns the character where it stopped, and ScriptRobot prints it.
