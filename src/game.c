#include "game.h"

#include <stdlib.h>
#include <string.h>

static int RandomBelow(int limit)
{
    const unsigned range = (unsigned)RAND_MAX + 1u;
    const unsigned ceiling = range - range % (unsigned)limit;
    unsigned draw;
    do {
        draw = (unsigned)rand();
    } while (draw >= ceiling);
    return (int)(draw % (unsigned)limit);
}

bool GameSameCell(Cell a, Cell b)
{
    return a.x == b.x && a.y == b.y;
}

int GameDistance(Cell a, Cell b)
{
    return abs(a.x - b.x) + abs(a.y - b.y);
}

bool GameCanTurn(Direction current, Direction next)
{
    return (unsigned)next <= WEST && ((int)current + 2) % 4 != (int)next;
}

static Cell NextCell(Cell cell, Direction direction)
{
    const Cell offset[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    return (Cell){cell.x + offset[direction].x, cell.y + offset[direction].y};
}

static bool InMap(const Game *game, Cell cell)
{
    return cell.x >= 0 && cell.x < game->width &&
           cell.y >= 0 && cell.y < game->height;
}

static int Capacity(const Game *game)
{
    return game->width * game->height;
}

Cell GameSegment(const Game *game, int index)
{
    return game->body[(game->first + index) % Capacity(game)];
}

static bool Covers(const Game *game, Cell cell, int count)
{
    for (int i = 0; i < count; ++i) {
        if (GameSameCell(GameSegment(game, i), cell)) return true;
    }
    return false;
}

static bool HitsBody(const Game *game, Cell cell, bool grow)
{
    return game->body_rule == RULE_CLASSIC && Covers(game, cell, game->length - (grow ? 0 : 1));
}

static Cell PairedGate(const Game *game, Cell entry)
{
    return game->gates[GameSameCell(entry, game->gates[0]) ? 1 : 0];
}

bool GameGateAhead(const Game *game, Direction direction, GateArrow *arrow)
{
    if (!game->gates_open || game->ended) return false;
    if (!GameCanTurn(game->direction, direction)) direction = game->direction;
    Cell entry = NextCell(GameSegment(game, 0), direction);
    if (!InMap(game, entry) || game->map[entry.y][entry.x] != GATE) return false;
    Cell exit = PairedGate(game, entry);
    *arrow = (GateArrow){exit, direction, HitsBody(game, entry, false) || HitsBody(game, exit, false)};
    return true;
}

static bool InLaunchBay(const Game *game, Cell cell)
{
    return cell.y == game->height / 2 && cell.x < START_LENGTH + 2;
}

static void PlaceSnake(Game *game)
{
    game->first = 0;
    game->length = START_LENGTH;
    game->direction = EAST;
    for (int i = 0; i < START_LENGTH; ++i) {
        game->body[i] = (Cell){START_LENGTH - 1 - i, game->height / 2};
    }
}

/* Keep the floor connected and avoid one-way dead ends for the snake. */
static bool FloorConnected(Game *game, int rocks)
{
    int read = 0, end = 1;
    Cell start = {0, game->height / 2};
    memset(game->seen, 0, (size_t)Capacity(game) * sizeof *game->seen);
    game->search[0] = start;
    game->seen[start.y * game->width] = true;
    while (read < end) {
        Cell current = game->search[read++];
        int exits = 0;
        for (Direction direction = NORTH; direction <= WEST; ++direction) {
            Cell next = NextCell(current, direction);
            if (!InMap(game, next) || game->map[next.y][next.x] == ROCK) continue;
            ++exits;
            int slot = next.y * game->width + next.x;
            if (game->seen[slot]) continue;
            game->seen[slot] = true;
            game->search[end++] = next;
        }
        if (exits < 2) return false;
    }
    return end == Capacity(game) - rocks;
}

static void AddRocks(Game *game, int count)
{
    Cell head = GameSegment(game, 0);
    int area = Capacity(game);
    for (int attempt = 0; attempt < area * 4 && count > 0; ++attempt) {
        Cell cell = {RandomBelow(game->width), RandomBelow(game->height)};
        Tile *tile = &game->map[cell.y][cell.x];
        if (*tile != FLOOR || InLaunchBay(game, cell) ||
            GameDistance(cell, head) < 3 ||
            Covers(game, cell, game->length)) continue;
        *tile = ROCK;
        if (!FloorConnected(game, game->rocks + 1)) {
            *tile = FLOOR;
            continue;
        }
        ++game->rocks;
        --count;
    }
}

static bool FreeStrip(const Game *game, Cell start, Cell delta, int length)
{
    for (int i = 0; i < length; ++i) {
        Cell tile = {start.x + i * delta.x, start.y + i * delta.y};
        if (!InMap(game, tile) || InLaunchBay(game, tile) ||
            game->map[tile.y][tile.x] != FLOOR) return false;
    }
    return true;
}

static void AddStrip(Game *game, Tile type, int requested)
{
    const Cell directions[] = {{1, 0}, {0, 1}};
    /* Sample every eligible strip, falling back to a shorter patch if space is tight. */
    for (int length = requested; length > 0; --length) {
        Cell start = {0, 0}, delta = {1, 0};
        int eligible = 0;
        for (int y = 0; y < game->height; ++y) {
            for (int x = 0; x < game->width; ++x) {
                for (int orientation = 0; orientation < (length == 1 ? 1 : 2); ++orientation) {
                    Cell cell = {x, y};
                    Cell axis = directions[orientation];
                    if (FreeStrip(game, cell, axis, length) && RandomBelow(++eligible) == 0) {
                        start = cell;
                        delta = axis;
                    }
                }
            }
        }
        if (eligible == 0) continue;
        for (int i = 0; i < length; ++i) {
            game->map[start.y + i * delta.y][start.x + i * delta.x] = type;
        }
        return;
    }
}

static void MarkBody(Game *game)
{
    memset(game->seen, 0, (size_t)Capacity(game) * sizeof *game->seen);
    for (int i = 0; i < game->length; ++i) {
        Cell part = GameSegment(game, i);
        game->seen[part.y * game->width + part.x] = true;
    }
}

static Cell PickGate(const Game *game, Cell partner)
{
    Cell chosen = {-1, -1};
    int eligible = 0;
    for (int y = 0; y < game->height; ++y) {
        for (int x = 0; x < game->width; ++x) {
            const Cell cell = {x, y};
            if (game->map[y][x] != FLOOR || game->seen[y * game->width + x] ||
                InLaunchBay(game, cell) ||
                (partner.x >= 0 && GameDistance(cell, partner) < 3)) continue;
            if (RandomBelow(++eligible) == 0) chosen = cell;
        }
    }
    return chosen;
}

static void OpenGates(Game *game)
{
    MarkBody(game);
    Cell first = PickGate(game, (Cell){-1, -1});
    if (first.x < 0) return;
    Cell second = PickGate(game, first);
    if (second.x < 0) return;
    game->gates[0] = first;
    game->gates[1] = second;
    game->map[first.y][first.x] = GATE;
    game->map[second.y][second.x] = GATE;
    game->gates_open = true;
}

static bool PlaceFood(Game *game)
{
    /* Mark the body once so the random search remains linear in board area. */
    MarkBody(game);
    Cell chosen = {-1, -1};
    int eligible = 0;
    for (int y = 0; y < game->height; ++y) {
        for (int x = 0; x < game->width; ++x) {
            /* Keep the three respawn cells clear even when the bay is empty. */
            if (y == game->height / 2 && x < START_LENGTH) continue;
            if (game->map[y][x] != FLOOR || game->seen[y * game->width + x]) continue;
            /* Reservoir sampling gives each eligible cell the same chance. */
            if (RandomBelow(++eligible) == 0) chosen = (Cell){x, y};
        }
    }
    game->food = chosen;
    if (eligible == 0) return false;
    game->map[chosen.y][chosen.x] = (game->delivered + 1) % 3 == 0 ? CHARGED : CARGO;
    return true;
}

bool GameStart(Game *game, int width, int height, Pilot pilot, BodyRule body_rule)
{
    if (width < MIN_EDGE || height < MIN_EDGE || width > MAX_EDGE || height > MAX_EDGE ||
        (unsigned)pilot >= PILOT_COUNT || (unsigned)body_rule > RULE_CLASSIC) {
        return false;
    }
    Game next = {
        .width = width, .height = height, .sector = 1, .pilot = pilot,
        .body_rule = body_rule,
        .pulse_charges = pilot == PILOT_KITE ? 2 : pilot == PILOT_COIL ? 1 : 0,
        .lives = pilot == PILOT_SHELL ? 1 : 0
    };
    size_t area = (size_t)Capacity(&next);
    next.map = malloc((size_t)height * sizeof *next.map);
    next.tiles = malloc(area * sizeof *next.tiles);
    next.body = malloc(area * sizeof *next.body);
    next.search = malloc(area * sizeof *next.search);
    next.seen = malloc(area * sizeof *next.seen);
    if (!next.map || !next.tiles || !next.body || !next.search || !next.seen) {
        GameDestroy(&next);
        return false;
    }
    for (int y = 0; y < height; ++y) next.map[y] = next.tiles + y * width;
    for (size_t i = 0; i < area; ++i) next.tiles[i] = FLOOR;
    next.goal = Capacity(&next) / 5;
    if (next.goal < 6) next.goal = 6;
    if (next.goal > 24) next.goal = 24;
    PlaceSnake(&next);
    AddRocks(&next, Capacity(&next) / 26 + 1);
    int strip_length = area < 80 ? 2 : area < 200 ? 3 : 4;
    int strip_count = area >= 240 ? 2 : 1;
    for (int i = 0; i < strip_count; ++i) {
        AddStrip(&next, SLOW_ZONE, strip_length);
        AddStrip(&next, FAST_ZONE, strip_length);
    }
    PlaceFood(&next);
    GameDestroy(game);
    *game = next;
    return true;
}

void GameDestroy(Game *game)
{
    free(game->seen);
    free(game->search);
    free(game->body);
    free(game->tiles);
    free(game->map);
    *game = (Game){0};
}

static void ApplyBooster(Game *game)
{
    game->last_booster = (Booster)(BOOST_SPEED + RandomBelow(3));
    switch (game->last_booster) {
        case BOOST_SPEED: game->speed_left = 5.0f; break;
        case BOOST_SHRINK:
            game->length = game->length > START_LENGTH + 3 ? game->length - 3 : START_LENGTH;
            break;
        case BOOST_LIFE: ++game->lives; break;
        case BOOST_NONE: break;
    }
}

static Step Crash(Game *game, Cell attempted, Impact impact)
{
    game->impact = attempted;
    game->last_impact = impact;
    game->smooth_step = false;
    if (game->lives == 0) {
        game->ended = true;
        return STEP_LOST;
    }
    --game->lives;
    game->speed_left = 0;
    game->pulse_left = 0;
    game->chain_count = 0;
    game->chain_left = 0;
    /* The protected lane guarantees a playable restart on any map. */
    PlaceSnake(game);
    return STEP_RESCUED;
}

int GameChainWindow(const Game *game)
{
    return game->pilot == PILOT_KITE ? KITE_CHAIN_WINDOW : CHAIN_WINDOW;
}

static void RegisterDelivery(Game *game)
{
    if (++game->delivered % 4 == 0 && game->pulse_charges < MAX_CHARGES) {
        ++game->pulse_charges;
    }
    if (++game->chain_count == CHAIN_TARGET) {
        game->chain_count = 0;
        game->chain_left = 0;
        if (game->pulse_charges < MAX_CHARGES) {
            ++game->pulse_charges;
            game->chain_reward = true;
        }
    } else {
        game->chain_left = GameChainWindow(game);
    }
}

Step GameStep(Game *game, Direction direction)
{
    if (game->ended) return game->delivered >= game->goal ? STEP_WON : STEP_LOST;
    if (!GameCanTurn(game->direction, direction)) direction = game->direction;
    Cell head = NextCell(GameSegment(game, 0), direction);
    game->last_booster = BOOST_NONE;
    game->last_impact = IMPACT_NONE;
    game->chain_reward = false;
    game->passive_triggered = false;
    if (!InMap(game, head)) return Crash(game, head, IMPACT_WALL);

    Tile *tile = &game->map[head.y][head.x];
    bool grow = *tile == CARGO || *tile == CHARGED;
    /* The tail vacates on a non-growth step, so it is legal to enter it. */
    if (*tile == ROCK) return Crash(game, head, IMPACT_ROCK);
    if (HitsBody(game, head, grow)) {
        return Crash(game, head, IMPACT_BODY);
    }

    Step move = STEP_MOVED;
    if (*tile == GATE) {
        Cell exit = PairedGate(game, head);
        if (HitsBody(game, exit, false)) {
            move = STEP_GATE_BLOCKED;
        } else {
            game->warp_entry = head;
            head = exit;
            move = STEP_WARPED;
            if (game->pilot == PILOT_COIL && game->warp_charge_sector != game->sector &&
                game->pulse_charges < MAX_CHARGES) {
                ++game->pulse_charges;
                game->warp_charge_sector = game->sector;
                game->passive_triggered = true;
            }
        }
    }

    game->old_tail = GameSegment(game, game->length - 1);
    game->first = (game->first + Capacity(game) - 1) % Capacity(game);
    game->body[game->first] = head;
    game->direction = direction;
    game->smooth_step = true;
    if (!grow) {
        if (game->chain_left > 0 && --game->chain_left == 0) game->chain_count = 0;
        return move;
    }

    ++game->length;
    RegisterDelivery(game);
    if (*tile == CHARGED) ApplyBooster(game);
    if (game->pilot == PILOT_SHELL && game->delivered % SHELL_ARMOR_CARGO == 0 && game->lives == 0) {
        ++game->lives;
        game->passive_triggered = true;
    }
    /* The kept tail slides from its own old cell even when the booster removes segments. */
    if (game->last_booster == BOOST_SHRINK) game->old_tail = GameSegment(game, game->length);
    *tile = FLOOR;
    if (game->delivered >= game->goal) {
        game->food = (Cell){-1, -1};
        game->ended = true;
        return STEP_WON;
    }
    int sector = 1 + game->delivered * 3 / game->goal;
    if (sector > game->sector) {
        game->sector = sector;
        AddRocks(game, Capacity(game) / 54 + 1);
        if (!game->gates_open) OpenGates(game);
    }
    if (!PlaceFood(game)) {
        /* A saturated floor also completes the run. */
        game->goal = game->delivered;
        game->ended = true;
        return STEP_WON;
    }
    return STEP_ATE;
}

Tile GamePaceTile(const Game *game)
{
    if (!game->map || game->length == 0) return FLOOR;
    Cell head = GameSegment(game, 0);
    Tile tile = game->map[head.y][head.x];
    return tile == SLOW_ZONE || tile == FAST_ZONE ? tile : FLOOR;
}

float GameInterval(const Game *game)
{
    const float starting_interval = 0.30f;
    float interval = starting_interval - 0.045f * (float)(game->sector - 1);
    if (game->pilot == PILOT_KITE) interval *= 0.88f;
    Tile pace = GamePaceTile(game);
    if (pace == SLOW_ZONE) interval *= 1.32f;
    if (pace == FAST_ZONE) interval *= 0.76f;
    if (game->speed_left > 0) interval *= 0.66f;
    if (game->pulse_left > 0) interval *= 1.7f;
    return interval;
}

void GameAdvanceTimers(Game *game, float seconds)
{
    game->speed_left = game->speed_left > seconds ? game->speed_left - seconds : 0;
    game->pulse_left = game->pulse_left > seconds ? game->pulse_left - seconds : 0;
}

bool GamePulse(Game *game)
{
    if (game->pulse_charges == 0 || game->pulse_left > 0 || game->ended) return false;
    --game->pulse_charges;
    game->pulse_left = 2.5f;
    return true;
}
