# Competitions

These four courses can be built with black tape on a bright floor. The fixed dimensions make results comparable between robots, teams and years.

## General rules

- Strips and lines: the same matt black tape, about 15 to 20 mm wide, on a flat, bright floor.
- Three attempts. The best one counts. An attempt starts after `startCountdown()` and must not be touched.
- Calibrate the floor sensors on the course before the attempts, not between them.
- Write down battery type and voltage, floor and room temperature. All of them change the speed.
- The robot measures its own time. For official results, check at least one attempt with a stopwatch.

## Courses

| Course | Number | Layout | Time | `detail` |
| --- | --- | --- | --- | --- |
| Sprint | 1 | Two parallel strips across the way, front edges exactly 1000 mm apart | From strip to strip | Distance counted by the wheels minus 1000 mm |
| Line | 2 | Oval line: two straight parts of 600 mm, joined by half circles with a radius of 150 mm. One strip across a straight part, at least 100 mm long | Best of three laps | Counted turning minus 360 degrees |
| Grid | 3 | Tape grid of 4 x 4 crossings, 250 mm apart. From corner to opposite corner, one line blocked by a box that the referee chooses | Start to target | Free |
| Maze | 4 | Cells of 250 mm, walls at least 50 mm high. The referee builds it after the programs are finished | Fastest run after exploring | Free |

The examples LineRace and Sprint store their results. For grid and maze, add `saveResult(CourseGrid, time)` to GridCourier or `saveResult(CourseMaze, time)` to Micromouse. For your own course, use a number from 100 to 254 and write down its dimensions.

Ideas for more: a prize for the least energy (lowest voltage drop), the smallest program, or the smallest spread of five runs.

## On the robot

Set the number of your robot at the top of the sketch. ShowResults shows best times on the LEDs. The robot keeps its newest 14 results. They stay when you upload another sketch if the EESAVE fuse is set, see [Installation](Installation.md).

## On a PC

You need Python 3, the script [nibo_results.py](../tools/nibo_results.py) and the board package in the Arduino IDE. Connect the robot with its USB cable and switch it on.

```
python nibo_results.py read --team "Team A"
python nibo_results.py rank --course line
python nibo_results.py history --robot 7
```

`read` copies new results into `nibo_history.csv`. If you read the same robot again, only new results are added. Keep this file, so that later students can compare their robots with yours. It opens in any spreadsheet program. The script only reads from the robot.

Without the script, AVRDUDE can save the memory with `-U eeprom:r:eeprom.bin:r`. Then use `read --dump eeprom.bin`.

To keep the original data, add `--keep robot7.bin`. The [PC tool](PCTool.md) guide lists the other commands. The script was tested with memory contents from a simulated robot, not yet with a real one.

## Comparing fairly

- Compare the mean and spread of several runs, not only the best time. The class `Statistics` calculates both.
- Change one thing at a time.
- Battery, floor and temperature affect the speed. A result only tells how fast a robot was under the conditions you wrote down.
