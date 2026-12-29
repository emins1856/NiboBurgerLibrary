/*
 * NiboBurgerLib maze solver: a map of cells with walls and the flood-fill
 * algorithm of micromouse robots. BSD licence, see LICENSE.
 *
 * It only stores and calculates. The sketch drives and reports the walls, so
 * cells can be squares between walls or crossings of a tape grid.
 *
 * For an open room, use cells of about the size of the robot and block() the
 * ones with obstacles. See the FloorCleaner example.
 *
 * Coordinates match the position estimate: the robot starts in cell (0, 0) and
 * looks along x. y grows to the left. A direction counts quarter turns to the
 * left: 0 is +x, 1 is +y, 2 is -x, 3 is -y. The heading is direction * 90.
 *
 * Memory: two bytes per cell, for example 128 bytes for 8 x 8.
 */
#ifndef NIBO_MAZE_H
#define NIBO_MAZE_H

#include <stdint.h>
#include <string.h>

namespace NiboBurger {

constexpr uint8_t NoWay = 255;

template <uint8_t Width = 8, uint8_t Height = 8> class Maze {
    static_assert(Width > 0 && Height > 0 && (uint16_t)Width * Height <= 200,
                  "Too many cells for the memory of the robot");
    static_assert(Width < 128 && Height < 128, "The coordinates are signed 8-bit numbers");

public:
    Maze() { clear(); }

    /* Forget everything except the outer boundary. */
    void clear() { memset(cells, 0, sizeof cells); }

    static bool inside(int8_t x, int8_t y)
    {
        return x >= 0 && y >= 0 && x < (int8_t)Width && y < (int8_t)Height;
    }

    /* Add or remove a wall. The neighbour on the other side learns it too. */
    void setWall(uint8_t x, uint8_t y, uint8_t direction, bool present = true)
    {
        change(x, y, direction, present);
        const int8_t nx = x + stepX(direction), ny = y + stepY(direction);
        change(nx, ny, direction + 2, present);
    }

    /* Unknown walls count as open. The outer boundary is always closed. */
    bool wall(uint8_t x, uint8_t y, uint8_t direction) const
    {
        return !inside(x, y) || !inside(x + stepX(direction), y + stepY(direction)) ||
               (cells[index(x, y)] & mask(direction));
    }

    /*
     * Close a cell on all sides, for example around an obstacle in an open room.
     * It counts as visited, because the robot can never go there.
     */
    void block(uint8_t x, uint8_t y)
    {
        for (uint8_t direction = 0; direction < 4; ++direction) {
            setWall(x, y, direction);
        }
        visit(x, y);
    }

    void visit(uint8_t x, uint8_t y)
    {
        if (inside(x, y)) cells[index(x, y)] |= Visited;
    }
    bool visited(uint8_t x, uint8_t y) const
    {
        return inside(x, y) && (cells[index(x, y)] & Visited);
    }

    /* Calculate the distance of every cell to a target. */
    void flood(uint8_t targetX, uint8_t targetY)
    {
        memset(steps, NoWay, sizeof steps);
        if (inside(targetX, targetY)) steps[index(targetX, targetY)] = 0;
        spread();
    }

    /* The same towards the nearest cell that was not visited yet. */
    void floodUnvisited()
    {
        for (uint8_t i = 0; i < Cells; ++i) {
            steps[i] = cells[i] & Visited ? NoWay : 0;
        }
        spread();
    }

    /* Cells to the target of the last flood. NoWay if it is out of reach. */
    uint8_t distance(uint8_t x, uint8_t y) const
    {
        return inside(x, y) ? steps[index(x, y)] : NoWay;
    }

    /*
     * Best direction from a cell, straight on if equal. NoWay at the target or
     * if there is no path.
     */
    uint8_t next(uint8_t x, uint8_t y, uint8_t facing) const
    {
        const uint8_t here = distance(x, y);
        if (here == 0 || here == NoWay) return NoWay;
        static const uint8_t order[4] = {0, 1, 3, 2};
        for (uint8_t i = 0; i < 4; ++i) {
            const uint8_t direction = (facing + order[i]) & 3;
            if (!wall(x, y, direction) &&
                distance(x + stepX(direction), y + stepY(direction)) < here) {
                return direction;
            }
        }
        return NoWay;
    }

    /* Number of cells straight ahead, for a fast run without stops. */
    uint8_t straight(uint8_t x, uint8_t y, uint8_t direction) const
    {
        uint8_t length = 0;
        while (next(x, y, direction) == (direction & 3)) {
            x += stepX(direction);
            y += stepY(direction);
            ++length;
        }
        return length;
    }

    static int8_t stepX(uint8_t direction)
    {
        return direction & 1 ? 0 : 1 - (int8_t)(direction & 2);
    }
    static int8_t stepY(uint8_t direction)
    {
        return direction & 1 ? 1 - (int8_t)(direction & 2) : 0;
    }

private:
    static const uint8_t Cells = Width * Height;
    static const uint8_t Visited = 0x10;
    uint8_t cells[Width * Height]; // bits 0 to 3: walls, bit 4: visited
    uint8_t steps[Width * Height];

    static uint8_t mask(uint8_t direction) { return 1 << (direction & 3); }
    static uint8_t index(uint8_t x, uint8_t y) { return y * Width + x; }

    void change(int8_t x, int8_t y, uint8_t direction, bool present)
    {
        if (!inside(x, y)) return;
        if (present) {
            cells[index(x, y)] |= mask(direction);
        } else {
            cells[index(x, y)] &= ~mask(direction);
        }
    }

    // Repeats passes over the map until nothing changes. That needs no queue
    // and therefore no additional memory.
    void spread()
    {
        bool changed;
        do {
            changed = pass(false);
            changed |= pass(true); // alternate, so that paths spread both ways
        } while (changed);
    }

    // Counts x and y along instead of dividing, and looks at a neighbour only
    // if this cell can still improve.
    bool pass(bool backward)
    {
        bool changed = false;
        uint8_t x = backward ? Width - 1 : 0, y = backward ? Height - 1 : 0;
        uint8_t i = backward ? Cells - 1 : 0;
        for (uint8_t n = Cells; n; --n) {
            const uint8_t walls = cells[i];
            uint8_t best = steps[i];
            if (best > 1) {
                const uint8_t before = best;
                if (!(walls & 1) && x + 1 < Width) lower(best, steps[i + 1]);
                if (!(walls & 2) && y + 1 < Height) lower(best, steps[i + Width]);
                if (!(walls & 4) && x) lower(best, steps[i - 1]);
                if (!(walls & 8) && y) lower(best, steps[i - Width]);
                if (best != before) {
                    steps[i] = best;
                    changed = true;
                }
            }
            if (backward) {
                --i;
                if (x) {
                    --x;
                } else {
                    x = Width - 1;
                    --y;
                }
            } else {
                ++i;
                if (++x == Width) {
                    x = 0;
                    ++y;
                }
            }
        }
        return changed;
    }

    static void lower(uint8_t &best, uint8_t neighbour)
    {
        if (neighbour < NoWay - 1 && neighbour + 1 < best) best = neighbour + 1;
    }
};

} // namespace NiboBurger

#endif
