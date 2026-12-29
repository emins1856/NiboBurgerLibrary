# PC tool

The USB socket of the robot is only a programmer and has no serial port. The robot therefore stores its measurements in EEPROM, and the script [nibo_results.py](../tools/nibo_results.py) copies them to a PC.

You need Python 3 and the NIBO Burger board package, because the script uses its upload tool. Connect the robot with its USB cable and switch it on. The script only reads from the robot.

| Command | Result |
| --- | --- |
| `python nibo_results.py recording --out line.csv` | The last recording as a table, for example from DataRecorder |
| `python nibo_results.py chart --out line.svg --names position,distance` | The same recording as a chart |
| `python nibo_results.py chart --path --out path.svg` | The driven path from PathRecorder |
| `python nibo_results.py report --out robot_test.md` | The report of RobotTest |
| `python nibo_results.py read --team "Team A"` | Copies new race results into `nibo_history.csv` |
| `python nibo_results.py rank` | The best result of each robot |

Add `--keep robot.bin` to save the original EEPROM image, or `--dump robot.bin` to read such an image instead of a robot. The simulator saves the same kind of file.

[Competitions](Competition.md) describes the race results. To record your own values, see [Recording](API.md#recording) in the API reference.
