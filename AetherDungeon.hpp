// Where bronze dungeons and large clouds go: BronzeDungeonStructure, BronzeDungeonBuilder, BronzeDungeonSurfaceRuins and
// LargeAercloudStructure.java of The-Aether-Team/The-Aether 1.21.1 (LGPL-3.0). The rooms themselves are this port's own:
// the Aether's room files are not under that license. Needs nothing of the game.
#ifndef AETHER_DUNGEON_HPP
#define AETHER_DUNGEON_HPP

#include "AetherTerrain.hpp"
#include <map>
#include <set>
#include <stdlib.h>
#include <vector>

namespace AetherDungeon
{

const int REGION = 6;      // chunks between two dungeons or large clouds
const int BOSS_WIDTH = 16, BOSS_HEIGHT = 9, ROOM_WIDTH = 12, ROOM_HEIGHT = 7, TUNNEL_WIDTH = 6, TUNNEL_HEIGHT = 6;
const int REACH = 9; // chunks a dungeon or a cloud can stretch from the first chunk of its region

enum Cell { NOTHING, AIR, WALL, FLOOR, LIGHT, ROCK };
enum Kind { BOSS, CHEST_ROOM, LOBBY, HALLWAY, END_TUNNEL, RUINS };

struct Box
{
    int x0, y0, z0, x1, y1, z1;
    bool has(int x, int y, int z) const { return x >= x0 && x <= x1 && y >= y0 && y <= y1 && z >= z0 && z <= z1; }
    bool meets(const Box& o) const
    {
        return x0 <= o.x1 && o.x0 <= x1 && y0 <= o.y1 && o.y0 <= y1 && z0 <= o.z1 && o.z0 <= z1;
    }
};

struct Piece
{
    Kind kind;
    Box box;
    int direction, look;
};

struct Spot
{
    int x, y, z;
};

inline int FloorDiv(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }

inline uint32_t Hash(int64_t seed, int x, int y, int z)
{
    uint64_t h = (uint64_t)seed ^ (uint64_t)(int64_t)x * 0x9E3779B97F4A7C15ULL ^ (uint64_t)(int64_t)y * 0xC2B2AE3D27D4EB4FULL
                 ^ (uint64_t)(int64_t)z * 0x165667B19E3779F9ULL;
    h = (h ^ h >> 30) * 0xBF58476D1CE4E5B9ULL;
    h = (h ^ h >> 27) * 0x94D049BB133111EBULL;
    return (uint32_t)((h ^ h >> 31) >> 16);
}

class Dice
{
public:
    explicit Dice(int64_t seed, int x, int z, int salt) : m_state(((uint64_t)Hash(seed, x, salt, z) << 32) | Hash(seed, z, salt + 1, x)) {}
    int next(int bound)
    {
        m_state += 0x9E3779B97F4A7C15ULL;
        uint64_t h = (m_state ^ m_state >> 30) * 0xBF58476D1CE4E5B9ULL;
        h = (h ^ h >> 27) * 0x94D049BB133111EBULL;
        return (int)((h >> 33) % (uint64_t)bound);
    }

private:
    uint64_t m_state;
};

const int STEP_X[] = {0, -1, 0, 1}, STEP_Z[] = {1, 0, -1, 0}; // each turns right into the next

// A piece in front of one side of a box; its first layer lies in the wall they share.
inline Box Beyond(const Box& from, int direction, int width, int height, int length)
{
    Box box;
    box.y0 = from.y0;
    box.y1 = from.y0 + height - 1;
    const int middleX = (from.x0 + from.x1 + 1) / 2 - ((from.x0 + from.x1 + 1) % 2 != 0 && from.x0 + from.x1 < 0);
    const int middleZ = (from.z0 + from.z1 + 1) / 2 - ((from.z0 + from.z1 + 1) % 2 != 0 && from.z0 + from.z1 < 0);
    box.x0 = middleX - width / 2;
    box.x1 = box.x0 + width - 1;
    box.z0 = middleZ - width / 2;
    box.z1 = box.z0 + width - 1;
    if (STEP_X[direction] > 0)
        box.x0 = from.x1, box.x1 = from.x1 + length - 1;
    if (STEP_X[direction] < 0)
        box.x1 = from.x0, box.x0 = from.x0 - length + 1;
    if (STEP_Z[direction] > 0)
        box.z0 = from.z1, box.z1 = from.z1 + length - 1;
    if (STEP_Z[direction] < 0)
        box.z1 = from.z0, box.z0 = from.z0 - length + 1;
    return box;
}

class Layout
{
public:
    Layout() : m_seed(0) {}
    std::vector<Piece> pieces; // rooms first, then what cuts through their walls

    bool found() const { return !pieces.empty(); }

    Box bounds() const
    {
        Box all = {0, 0, 0, -1, -1, -1};
        for (size_t i = 0; i < pieces.size(); ++i)
        {
            const Box& b = pieces[i].box;
            if (i == 0)
                all = b;
            all.x0 = b.x0 < all.x0 ? b.x0 : all.x0, all.x1 = b.x1 > all.x1 ? b.x1 : all.x1;
            all.y0 = b.y0 < all.y0 ? b.y0 : all.y0, all.y1 = b.y1 > all.y1 ? b.y1 : all.y1;
            all.z0 = b.z0 < all.z0 ? b.z0 : all.z0, all.z1 = b.z1 > all.z1 ? b.z1 : all.z1;
        }
        return all;
    }

    void build(const AetherTerrain::Noise& noise, int64_t seed, int regionX, int regionZ)
    {
        m_noise = &noise;
        m_seed = seed;
        m_columns.clear();
        Dice dice(seed, regionX, regionZ, 32146754);
        int chunkX = 0, chunkZ = 0, y = -1;
        for (int n = 0; n < 9 && y < 0; ++n) // its own chunk first, then the ones around it
        {
            const int i = n == 0 ? 4 : n <= 4 ? n - 1 : n;
            chunkX = regionX * REGION + i / 3 - 1;
            chunkZ = regionZ * REGION + i % 3 - 1;
            y = startHeight(chunkX, chunkZ);
        }
        if (y >= 0)
            rooms(dice, chunkX, y, chunkZ);
        m_columns.clear();
    }

    Cell at(int x, int y, int z, bool ground) const
    {
        Cell cell = NOTHING;
        for (size_t i = 0; i < pieces.size(); ++i)
        {
            const Piece& p = pieces[i];
            if (!p.box.has(x, y, z))
                continue;
            const Cell mine = inside(p, x, y, z, ground);
            // a tunnel opens the walls it meets, but puts none of its own into a room
            if (mine != NOTHING && (cell == NOTHING || (mine == AIR && cell != AIR && p.kind >= HALLWAY)))
                cell = mine;
        }
        return cell;
    }

    std::vector<Spot> chests() const // the first is the one in the floor under the boss room's altar
    {
        std::vector<Spot> found;
        if (!pieces.empty())
        {
            const Spot spot = {pieces[0].box.x0 + 7, pieces[0].box.y0, pieces[0].box.z0 + 7};
            found.push_back(spot);
        }
        for (size_t i = 0; i < pieces.size(); ++i)
            if (pieces[i].kind == CHEST_ROOM)
            {
                const Spot spot = {pieces[i].box.x0 + 5, pieces[i].box.y0 + (pieces[i].look == 1 ? 2 : 1), pieces[i].box.z0 + 5};
                found.push_back(spot);
            }
        return found;
    }

private:
    const std::vector<double>& corner(int cellX, int cellZ)
    {
        std::vector<double>& column = m_columns[std::make_pair(cellX, cellZ)];
        if (column.empty())
            for (int j = 0; j <= AetherTerrain::HEIGHT / AetherTerrain::CELL_Y; ++j)
                column.push_back(m_noise->density(cellX * AetherTerrain::CELL_XZ, j * AetherTerrain::CELL_Y,
                                                  cellZ * AetherTerrain::CELL_XZ));
        return column;
    }

    // the same ground as Noise::chunk gives, one column of it
    bool ground(int x, int y, int z)
    {
        if (y < 0 || y >= AetherTerrain::HEIGHT)
            return false;
        const int size = AetherTerrain::CELL_XZ, cx = FloorDiv(x, size), cz = FloorDiv(z, size), j = y / AetherTerrain::CELL_Y;
        const double tx = (x - cx * size) / (double)size, tz = (z - cz * size) / (double)size;
        const double ty = (y % AetherTerrain::CELL_Y) / (double)AetherTerrain::CELL_Y;
        double side[2];
        for (int n = 0; n < 2; ++n)
        {
            const std::vector<double>&a = corner(cx, cz + n), &b = corner(cx + 1, cz + n);
            side[n] = AetherTerrain::Lerp(tx, AetherTerrain::Lerp(ty, a[j], a[j + 1]), AetherTerrain::Lerp(ty, b[j], b[j + 1]));
        }
        return AetherTerrain::Lerp(tz, side[0], side[1]) > 0.0;
    }

    bool solidCorners(int x0, int z0, int x1, int z1, int y)
    {
        return ground(x0, y, z0) && ground(x0, y, z1) && ground(x1, y, z0) && ground(x1, y, z1);
    }

    bool covered(const Box& b)
    {
        for (int y = b.y0 - 1; y <= b.y1 + 1; ++y)
            if (!solidCorners(b.x0 - 1, b.z0 - 1, b.x1 + 1, b.z1 + 1, y))
                return false;
        return true;
    }

    // in the middle of the thickest ground, if that is thick enough
    int startHeight(int chunkX, int chunkZ)
    {
        const int x = chunkX * 16, z = chunkZ * 16;
        int height = -1, thickness = BOSS_HEIGHT + 2, current = 0;
        for (int y = 32; y <= AetherTerrain::HEIGHT; ++y)
        {
            if (solidCorners(x - 1, z - 1, x + 16, z + 16, y))
            {
                ++current;
                continue;
            }
            if (current > thickness)
            {
                thickness = current;
                height = y;
            }
            current = 0;
        }
        return height < 0 ? -1 : height - (thickness + BOSS_HEIGHT) / 2;
    }

    void rooms(Dice& dice, int chunkX, int y, int chunkZ)
    {
        const Box start = {chunkX * 16, y, chunkZ * 16, chunkX * 16 + BOSS_WIDTH - 1, y + BOSS_HEIGHT - 1, chunkZ * 16 + BOSS_WIDTH - 1};
        const int first = dice.next(4), turn = dice.next(2) == 0 ? 1 : 3;
        for (int i = 0; i < 4; ++i)
        {
            const int direction = (first + i * turn) & 3;
            const Box hall = Beyond(start, direction, TUNNEL_WIDTH, TUNNEL_HEIGHT, TUNNEL_WIDTH);
            const Box room = Beyond(hall, direction, ROOM_WIDTH, ROOM_HEIGHT, ROOM_WIDTH);
            if (!covered(room))
                continue;
            std::vector<Node> nodes;
            nodes.push_back(Node(BOSS, start, direction));
            nodes.push_back(Node(CHEST_ROOM, room, direction));
            nodes[0].next[direction] = 1;
            m_halls.assign(1, hall);
            for (int n = 0; n < 6; ++n)
                grow(dice, nodes, 1, chunkX, chunkZ, n == 5, 0);
            finish(dice, nodes, start);
            return;
        }
    }

    struct Node
    {
        Node(Kind k, const Box& b, int d) : kind(k), box(b), direction(d) { next[0] = next[1] = next[2] = next[3] = -1; }
        Kind kind;
        Box box;
        int direction, next[4];
    };

    bool grow(Dice& dice, std::vector<Node>& nodes, int from, int chunkX, int chunkZ, bool lobby, int depth)
    {
        if (depth > 12) // rooms can form a ring
            return false;
        int ways[3] = {(nodes[from].direction + 3) & 3, nodes[from].direction, (nodes[from].direction + 1) & 3};
        for (int left = 3; left > 0; --left)
        {
            const int pick = dice.next(left), direction = ways[pick];
            ways[pick] = ways[left - 1];
            if (nodes[from].next[direction] >= 0)
            {
                if (grow(dice, nodes, nodes[from].next[direction], chunkX, chunkZ, lobby, depth + 1))
                    return true;
                continue;
            }
            const Box hall = Beyond(nodes[from].box, direction, TUNNEL_WIDTH, TUNNEL_HEIGHT, TUNNEL_WIDTH);
            const Box room = Beyond(hall, direction, ROOM_WIDTH, ROOM_HEIGHT, ROOM_WIDTH);
            if (abs(FloorDiv(room.x0, 16) - chunkX) > 3 || abs(FloorDiv(room.z0, 16) - chunkZ) > 3 || !covered(room))
                continue;
            int hit = -1;
            for (size_t i = 0; i < nodes.size() && hit < 0; ++i)
                if (nodes[i].box.meets(room))
                    hit = (int)i;
            if (hit < 0)
            {
                nodes[from].next[direction] = (int)nodes.size();
                nodes.push_back(Node(lobby ? LOBBY : CHEST_ROOM, room, direction));
                m_halls.push_back(hall);
                return true;
            }
            // two rooms side by side: join them, unless they are already
            if (nodes[hit].kind == BOSS || nodes[hit].box.x0 != room.x0 || nodes[hit].box.z0 != room.z0
                || nodes[hit].next[(direction + 2) & 3] == from)
                continue;
            nodes[from].next[direction] = hit;
            m_halls.push_back(hall);
        }
        return false;
    }

    void finish(Dice& dice, const std::vector<Node>& nodes, const Box& origin)
    {
        const Node& last = nodes.back();
        std::vector<Box> longest;
        int ways[3] = {(last.direction + 3) & 3, last.direction, (last.direction + 1) & 3}, way = last.direction;
        for (int left = 3; left > 0; --left)
        {
            const int pick = dice.next(left), direction = ways[pick];
            ways[pick] = ways[left - 1];
            std::vector<Box> tunnel;
            const bool out = dig(nodes, last.box, direction, origin, &tunnel);
            if (out || tunnel.size() > longest.size())
            {
                longest = tunnel;
                way = direction;
            }
            if (out)
                break;
        }
        for (size_t i = 0; i < nodes.size(); ++i)
            add(nodes[i].kind, nodes[i].box, nodes[i].direction, dice.next(3));
        for (size_t i = 0; i < m_halls.size(); ++i)
            add(HALLWAY, m_halls[i], 0, 0);
        for (size_t i = 0; i < longest.size(); ++i)
            add(END_TUNNEL, longest[i], way, 0);
        m_halls.clear();

        const Box& b = last.box;
        int top = AetherTerrain::HEIGHT - 1;
        while (top > b.y1 && !ground((b.x0 + b.x1) / 2, top, (b.z0 + b.z1) / 2))
            --top;
        const Box ruins = {b.x0 + 3, b.y1 + 1, b.z0 + 3, b.x1 - 3, top + 4, b.z1 - 3};
        if (top > b.y1)
            add(RUINS, ruins, 0, 0);
    }

    bool dig(const std::vector<Node>& nodes, const Box& lobby, int direction, const Box& origin, std::vector<Box>* tunnel)
    {
        const int LENGTH = 4;
        Box from = lobby;
        for (;;)
        {
            const Box part = Beyond(from, direction, TUNNEL_WIDTH, TUNNEL_HEIGHT, LENGTH);
            for (size_t i = 0; i + 1 < nodes.size(); ++i)
                if (nodes[i].box.meets(part))
                    return false;
            tunnel->push_back(part);
            const int x = STEP_X[direction] > 0 ? part.x1 : STEP_X[direction] < 0 ? part.x0 : (part.x0 + part.x1) / 2;
            const int z = STEP_Z[direction] > 0 ? part.z1 : STEP_Z[direction] < 0 ? part.z0 : (part.z0 + part.z1) / 2;
            if (!ground(x, part.y0 + 1, z) && !ground(x, part.y1, z))
                return true;
            if (abs(x - origin.x0) >= 100 || abs(z - origin.z0) >= 100)
                return false;
            from = part;
        }
    }

    void add(Kind kind, const Box& box, int direction, int look)
    {
        const Piece piece = {kind, box, direction, look};
        pieces.push_back(piece);
    }

    static bool either(int value, int a, int b) { return value == a || value == b; }

    Cell inside(const Piece& p, int x, int y, int z, bool ground) const
    {
        const Box& b = p.box;
        const int dx = x - b.x0, dy = y - b.y0, dz = z - b.z0, wide = b.x1 - b.x0, deep = b.z1 - b.z0;
        if (p.kind == RUINS)
        {
            if (!either(dx, 0, wide) && !either(dz, 0, deep))
                return NOTHING;
            if (ground)
                return ROCK;
            // ragged tops: at most two blocks out of the ground
            const int up = (int)(Hash(m_seed, x, -1, z) % 4) - 1;
            return y <= b.y1 - 4 + up ? ROCK : NOTHING;
        }
        if (p.kind == END_TUNNEL)
        {
            if (!ground) // ends where the island does
                return NOTHING;
            const bool side = STEP_X[p.direction] != 0 ? either(dz, 0, deep) : either(dx, 0, wide);
            return side || dy == 0 || y == b.y1 ? ROCK : AIR;
        }
        if (p.kind == HALLWAY) // open at both ends
        {
            if (dy == 0)
                return FLOOR;
            const bool edgeX = either(dx, 0, wide), edgeZ = either(dz, 0, deep);
            if (y == b.y1 || (edgeX && edgeZ))
                return WALL;
            // which way it runs shows in what lies before its ends
            const bool alongX = runsAlongX(b);
            return (alongX ? edgeZ : edgeX) ? WALL : AIR;
        }
        if (dy == 0)
            return p.kind == BOSS && dx == 7 && dz == 7 ? AIR : FLOOR; // the chest
        if (y == b.y1 || either(dx, 0, wide) || either(dz, 0, deep))
            return WALL;
        const int cx = dx < wide - dx ? dx : wide - dx, cz = dz < deep - dz ? dz : deep - dz; // from the nearest wall
        if (p.kind == BOSS)
        {
            if (cx == 3 && cz == 3) // four pillars, lit in the middle
                return dy == 3 ? LIGHT : WALL;
            if (dy == b.y1 - b.y0 - 1 && (cx == 1 || cz == 1)) // a ledge under the ceiling
                return WALL;
            return dy == 1 && cx >= 6 && cz >= 6 ? WALL : AIR; // a low altar
        }
        if (p.kind == LOBBY)
            return cx == 2 && cz == 2 ? (dy == 3 ? LIGHT : WALL) : AIR;
        if (p.look == 0) // pillars in the corners
            return cx <= 2 && cz <= 2 && cx + cz >= 3 && dy < 5 ? WALL : AIR;
        if (p.look == 1) // the chest on a step, lights around it
            return dy == 1 && cx >= 4 && cz >= 4 ? (cx == 4 && cz == 4 ? LIGHT : WALL) : AIR;
        return cx == 3 && cz == 3 ? (dy == 2 ? LIGHT : WALL) : AIR;
    }

    bool runsAlongX(const Box& hall) const
    {
        for (size_t i = 0; i < pieces.size() && pieces[i].kind < HALLWAY; ++i)
            if (pieces[i].box.meets(hall))
                return pieces[i].box.x1 == hall.x0 || pieces[i].box.x0 == hall.x1;
        return true;
    }

    const AetherTerrain::Noise* m_noise;
    int64_t m_seed;
    std::map<std::pair<int, int>, std::vector<double> > m_columns;
    std::vector<Box> m_halls;
};

// A flat cloud of up to 64 patches below the islands: a list of its blocks.
inline void LargeCloud(int64_t seed, int regionX, int regionZ, std::vector<Spot>* out)
{
    Dice dice(seed, regionX, regionZ, 15536586);
    int x = (regionX * REGION + dice.next(3)) * 16, z = (regionZ * REGION + dice.next(3)) * 16;
    const int way = dice.next(2) == 0 ? 1 : -1;
    int y = dice.next(32);
    const int driftX = dice.next(3) - 1, driftZ = dice.next(3) - 1;
    std::set<std::pair<int, std::pair<int, int> > > seen;
    for (int n = 0; n < 64; ++n)
    {
        x += dice.next(3) - 1 + driftX;
        y += dice.next(10) == 0 ? dice.next(3) - 1 : 0;
        z += way * (dice.next(3) - 1 + driftZ);
        for (int bx = 0; bx < dice.next(4) + 9; ++bx)
            for (int by = 0; by < 2; ++by)
                for (int bz = 0; bz < dice.next(4) + 9; ++bz)
                    if (bx + by + bz < 12 + dice.next(2) && y + by >= 0
                        && seen.insert(std::make_pair(x + bx, std::make_pair(y + by, z + bz))).second)
                    {
                        const Spot spot = {x + bx, y + by, z + bz};
                        out->push_back(spot);
                    }
    }
}

} // namespace AetherDungeon

#endif
