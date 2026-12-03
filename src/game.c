#include "game.h"

#include <stdlib.h>
#include <string.h>

/* Discard the uneven end of the random range so every result has the same chance. */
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

/* [Self-authored] The original movement rules advance one cell in the selected direction. */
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

/* Logical index zero is the head, even when the body wraps around the ring buffer. */
/* [Self-authored] The original model reads the snake from head to tail through a circular buffer. */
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

/* [Use of AI] Codex helped revise the C11 collision code around the original boundary and body rules. */
static bool HitsBody(const Game *game, Cell cell, bool grow)
{
    return game->body_rule == RULE_CLASSIC && Covers(game, cell, game->length - (grow ? 0 : 1));
}

static Cell PairedGate(const Game *game, Cell entry)
{
    return game->gates[GameSameCell(entry, game->gates[0]) ? 1 : 0];
}

/* [Use of AI] Codex helped add paired gates and the early exit-heading cue, including blocked exits. */
static bool GateAt(const Game *game, Cell entry, Direction direction, int body_count, GateArrow *arrow)
{
    if (!InMap(game, entry) || game->map[entry.y][entry.x] != GATE) return false;
    Cell exit = PairedGate(game, entry);
    bool blocked = game->body_rule == RULE_CLASSIC &&
                   (Covers(game, entry, body_count) || Covers(game, exit, body_count));
    *arrow = (GateArrow){entry, exit, direction, blocked};
    return true;
}

bool GameGateAhead(const Game *game, Direction direction, GateArrow *arrow)
{
    if (!game->gates_open || game->ended) return false;
    if (!GameCanTurn(game->direction, direction)) direction = game->direction;
    Cell entry = NextCell(GameSegment(game, 0), direction);
    return GateAt(game, entry, direction, game->length - 1, arrow);
}

/* Check the next move first, then look one more step ahead using the queued turn. */
/* [Self-authored] The later two-step preview follows both queued turns and reports the exit direction. */
bool GameGatePreview(const Game *game, Direction first, Direction second, GateArrow *arrow)
{
    if (!game->gates_open || game->ended) return false;
    if (GameGateAhead(game, first, arrow)) return true;
    if (!GameCanTurn(game->direction, first)) first = game->direction;
    Cell via = NextCell(GameSegment(game, 0), first);
    if (!InMap(game, via) || HitsBody(game, via, false)) return false;
    Tile tile = game->map[via.y][via.x];
    if (tile != FLOOR && tile != SLOW_ZONE && tile != FAST_ZONE) return false;
    if (!GameCanTurn(first, second)) second = first;
    return GateAt(game, NextCell(via, second), second, game->length - 2, arrow);
}

static Cell SpawnCell(Spawn spawn, int offset)
{
    Cell unit = NextCell((Cell){0, 0}, spawn.direction);
    return (Cell){spawn.head.x + unit.x * offset, spawn.head.y + unit.y * offset};
}

static bool InSpawn(Spawn spawn, Cell cell, int length, int ahead)
{
    if (spawn.head.x < 0) return false;
    Cell unit = NextCell((Cell){0, 0}, spawn.direction);
    int x = cell.x - spawn.head.x;
    int y = cell.y - spawn.head.y;
    int along = x * unit.x + y * unit.y;
    return x * unit.y == y * unit.x && along > -length && along <= ahead;
}

static bool InLaunchBay(const Game *game, Cell cell)
{
    if (InSpawn(game->spawn, cell, START_LENGTH, 2)) return true;
    if (game->stage >= FROST_STAGE) {
        for (int i = 0; i < BOSS_COUNT; ++i) {
            if (GameHasBoss(game, i) && InSpawn(game->bosses[i].spawn, cell, BOSS_LENGTH, 1)) return true;
        }
    }
    return false;
}

/* A spawn includes a heading so the board generator can reserve a lane in front of it. */
/* [Self-authored] The Twin Vipers update introduced randomized starts with protected launch lanes. */
static Spawn PickPlayerSpawn(const Game *game)
{
    Spawn chosen = {{START_LENGTH - 1, game->height / 2}, EAST};
    if (game->stage == 0) return chosen;
    bool chase = game->stage == CAMPAIGN_STAGES;
    Direction inward = chase ? (Direction)RandomBelow(4) : EAST;
    int eligible = 0;
    for (int y = 0; y < game->height; ++y) {
        for (int x = 0; x < game->width; ++x) {
            for (Direction turn = NORTH; turn <= WEST; ++turn) {
                Spawn spawn = {{x, y}, turn};
                if (!InMap(game, SpawnCell(spawn, 1 - START_LENGTH)) ||
                    !InMap(game, SpawnCell(spawn, 2))) continue;
                bool horizontal = turn == EAST || turn == WEST;
                int across = horizontal ? y : x;
                int span = horizontal ? game->height : game->width;
                if (across == 0 || across == span - 1) continue;
                if (chase) {
                    const int depth[] = {game->height - 1 - y, x, y, game->width - 1 - x};
                    if (turn != inward || depth[turn] > 5 || across < 2 || across >= span - 2) continue;
                }
                if (RandomBelow(++eligible) == 0) chosen = spawn;
            }
        }
    }
    return chosen;
}

static void PlaceSnake(Game *game)
{
    game->first = 0;
    game->length = START_LENGTH;
    game->direction = game->spawn.direction;
    for (int i = 0; i < START_LENGTH; ++i) {
        game->body[i] = SpawnCell(game->spawn, -i);
    }
}

static void ResetChase(Game *game)
{
    PlaceSnake(game);
    bool finale = game->stage == CAMPAIGN_STAGES;
    game->chase_delay = finale ? 0 : 2;
    game->ultimate_spacing = 0;
    for (int i = 0; i < BOSS_COUNT; ++i) {
        Boss *boss = &game->bosses[i];
        Spawn spawn = boss->spawn;
        *boss = (Boss){.spawn = spawn, .direction = spawn.direction, .next = {-1, -1}, .cadence = i * 2};
        game->attacks[i] = (BossAttack){0};
        game->ultimates[i] = (Ultimate){0};
        if (!GameHasBoss(game, i)) continue;
        for (int j = 0; j < BOSS_LENGTH; ++j) boss->body[j] = SpawnCell(spawn, -j);
        game->attacks[i].cooldown = (finale ? 5 : 9) + i * 2;
        game->ultimates[i].cooldown = finale ? (i == BOSS_IRON ? 10 + ULTIMATE_GAP_STEPS : 10) : 23;
    }
    game->meteor_count = 0;
    game->smooth_step = false;
}

/* Keep the floor connected and avoid one-way dead ends for the snake. */
static bool FloorConnected(Game *game, int blocked)
{
    int read = 0, end = 1;
    Cell start = GameSegment(game, 0);
    memset(game->seen, 0, (size_t)Capacity(game) * sizeof *game->seen);
    game->search[0] = start;
    game->seen[start.y * game->width + start.x] = true;
    while (read < end) {
        Cell current = game->search[read++];
        int exits = 0;
        for (Direction direction = NORTH; direction <= WEST; ++direction) {
            Cell next = NextCell(current, direction);
            if (!InMap(game, next)) continue;
            Tile tile = game->map[next.y][next.x];
            if (tile == ROCK || (game->stage >= FROST_STAGE && tile == GATE)) continue;
            ++exits;
            int slot = next.y * game->width + next.x;
            if (game->seen[slot]) continue;
            game->seen[slot] = true;
            game->search[end++] = next;
        }
        if (exits < 2) return false;
    }
    return end == Capacity(game) - blocked;
}

/* Try each rock provisionally and put the floor back if the rock isolates a route. */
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

/* Find a clear run before painting any tiles, so the strip stays contiguous. */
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
    int gap = game->stage == CAMPAIGN_STAGES ? 9 : 3;
    for (int y = 0; y < game->height; ++y) {
        for (int x = 0; x < game->width; ++x) {
            const Cell cell = {x, y};
            if (game->map[y][x] != FLOOR || game->seen[y * game->width + x] ||
                InLaunchBay(game, cell) ||
                (partner.x >= 0 && GameDistance(cell, partner) < gap)) continue;
            if (RandomBelow(++eligible) == 0) chosen = cell;
        }
    }
    return chosen;
}

/* Permit every heading and debris crossing to bound even Solar Flash's quickest route. */
/* [Use of AI] Codex helped keep the finale route at least 22 moves long, even with shortcuts. */
static bool ChaseRouteLongEnough(Game *game, Cell gate_a, Cell gate_b)
{
    Cell start = game->spawn.head;
    memset(game->seen, 0, (size_t)Capacity(game) * sizeof *game->seen);
    game->seen[start.y * game->width + start.x] = true;
    game->search[0] = start;
    int read = 0, end = 1;
    for (int distance = 0; distance < CHASE_MIN_ROUTE && read < end; ++distance) {
        int layer_end = end;
        while (read < layer_end) {
            Cell cell = game->search[read++];
            if (GameSameCell(cell, game->exit)) return false;
            for (Direction turn = NORTH; turn <= WEST; ++turn) {
                Cell next = NextCell(cell, turn);
                if (!InMap(game, next)) continue;
                if (GameSameCell(next, gate_a)) next = gate_b;
                else if (GameSameCell(next, gate_b)) next = gate_a;
                int slot = next.y * game->width + next.x;
                if (game->seen[slot]) continue;
                game->seen[slot] = true;
                game->search[end++] = next;
            }
        }
    }
    return true;
}

/* Treat the gates as a pair. A rejected layout restores both floor tiles. */
static void OpenGates(Game *game)
{
    MarkBody(game);
    bool pursuit = game->stage >= FROST_STAGE;
    for (int attempt = 0; attempt < (pursuit ? 48 : 1); ++attempt) {
        Cell first = PickGate(game, (Cell){-1, -1});
        if (first.x < 0) return;
        Cell second = PickGate(game, first);
        if (second.x < 0) return;
        game->map[first.y][first.x] = GATE;
        game->map[second.y][second.x] = GATE;
        /* The two vortex tiles must leave an ordinary walking route in the chase. */
        if (!pursuit || (FloorConnected(game, game->rocks + 2) &&
            (game->stage != CAMPAIGN_STAGES || ChaseRouteLongEnough(game, first, second)))) {
            game->gates[0] = first;
            game->gates[1] = second;
            game->gates_open = true;
            return;
        }
        game->map[first.y][first.x] = FLOOR;
        game->map[second.y][second.x] = FLOOR;
        MarkBody(game);
    }
}

static unsigned ChaseCargoRegion(const Game *game, Cell cell)
{
    int column = cell.x >= game->width / 2;
    int row = cell.y >= game->height / 2;
    return 1u << (column + 2 * row);
}

/* [Use of AI] Codex helped spread pickups across the arena and account for portal shortcuts. */
static int ChaseCargoDistance(const Game *game, Cell start, Cell cell)
{
    int quickest = GameDistance(start, cell);
    if (game->gates_open) {
        for (int i = 0; i < 2; ++i) {
            int via_gate = GameDistance(start, game->gates[i]) + GameDistance(game->gates[1 - i], cell);
            if (via_gate < quickest) quickest = via_gate;
        }
    }
    return quickest;
}

static int ChaseCargoPriority(const Game *game, Cell head, Cell cell, int ignored)
{
    const int distance = GameDistance(head, cell);
    if (game->delivered == 0 && (game->food_count == 0 || ignored == 0)) return distance >= 2 && distance <= 6;

    /* Keep each pickup apart from the player and the other visible pickups. */
    int quickest = ChaseCargoDistance(game, head, cell);
    unsigned occupied_regions = ChaseCargoRegion(game, head);
    for (int i = 0; i < game->food_count; ++i) {
        if (i == ignored) continue;
        Cell other = game->food[i];
        int separation = ChaseCargoDistance(game, other, cell);
        if (separation < quickest) quickest = separation;
        occupied_regions |= ChaseCargoRegion(game, other);
    }
    if (quickest < CHASE_CARGO_MIN) return quickest;

    unsigned region = ChaseCargoRegion(game, cell);
    int priority = CHASE_CARGO_MIN + (distance <= CHASE_CARGO_MAX);
    if ((occupied_regions & region) == 0) priority += 4;
    if ((game->chase_cargo_regions & region) == 0) priority += 2;
    return priority;
}

static void MarkBossCells(Game *game)
{
    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (!GameHasBoss(game, i)) continue;
        const Boss *boss = &game->bosses[i];
        for (int j = 0; j < BOSS_LENGTH; ++j) {
            Cell cell = boss->body[j];
            game->seen[cell.y * game->width + cell.x] = true;
        }
        if (boss->next.x >= 0) game->seen[boss->next.y * game->width + boss->next.x] = true;
    }
}

/* [Use of AI] Codex helped generate and revise the randomized item-placement algorithm. */
static Cell PickFoodCell(Game *game, int ignored)
{
    /* Mark the body once so the random search remains linear in board area. */
    MarkBody(game);
    const bool chase = game->stage == CAMPAIGN_STAGES;
    Cell head = GameSegment(game, 0);
    MarkBossCells(game);
    Cell chosen = {-1, -1};
    int eligible = 0, best = -1;
    for (int y = 0; y < game->height; ++y) {
        for (int x = 0; x < game->width; ++x) {
            Cell cell = {x, y};
            /* Keep the three respawn cells clear even when the bay is empty. */
            if (game->stage >= FROST_STAGE ? InLaunchBay(game, cell) :
                InSpawn(game->spawn, cell, START_LENGTH, 0)) continue;
            if (game->map[y][x] != FLOOR || game->seen[y * game->width + x]) continue;
            int priority = chase ? ChaseCargoPriority(game, head, cell, ignored) : 0;
            if (priority < best) continue;
            if (priority > best) {
                best = priority;
                eligible = 0;
            }
            if (RandomBelow(++eligible) == 0) chosen = cell;
        }
    }
    return chosen;
}

static Tile RollFood(const Game *game)
{
    for (int i = 0; i < game->food_count; ++i) {
        Cell cell = game->food[i];
        if (GameTileBooster(game->map[cell.y][cell.x]) != BOOST_NONE) return CARGO;
    }
    const Tile charged[] = {CHARGED_SPEED, CHARGED_SHRINK, CHARGED_LIFE};
    bool boost = game->stage == 0 ? (game->delivered + 1) % 3 == 0 :
                                    RandomBelow(100) < BOOSTER_SPAWN_PERCENT;
    return boost ? charged[RandomBelow(3)] : CARGO;
}

/* [Self-authored] Design: stages offer several pickups at once, with rare boosters. */
/* [Use of AI] Codex assisted with the placement, refill and board bookkeeping. */
static bool RefillFood(Game *game)
{
    int area = Capacity(game);
    int target = game->stage == 0 ? 1 : area < 80 ? 2 : area < 300 ? 3 : MAX_FOOD;
    while (game->food_count < target) {
        Cell chosen = PickFoodCell(game, -1);
        if (chosen.x < 0) break;
        game->map[chosen.y][chosen.x] = RollFood(game);
        game->food[game->food_count++] = chosen;
    }
    return game->food_count > 0;
}

static void ClearFood(Game *game)
{
    for (int i = 0; i < game->food_count; ++i) {
        Cell cell = game->food[i];
        game->map[cell.y][cell.x] = FLOOR;
    }
    game->food_count = 0;
}

static void RelocateFood(Game *game)
{
    for (int i = 0; i < game->food_count; ++i) {
        Cell old = game->food[i];
        Tile item = game->map[old.y][old.x];
        game->map[old.y][old.x] = FLOOR;
        Cell replacement = PickFoodCell(game, i);
        game->food[i] = replacement.x >= 0 ? replacement : old;
        Cell cell = game->food[i];
        game->map[cell.y][cell.x] = item;
    }
}

/* [Self-authored] The chase design moved the finale's finish to a hatch the player reaches on foot. */
static Cell PickChaseExit(const Game *game)
{
    Direction direction = game->spawn.direction;
    bool vertical = direction == NORTH || direction == SOUTH;
    int span = vertical ? game->width : game->height;
    Cell chosen = {-1, -1};
    int eligible = 0;
    for (int offset = 2; offset < span - 2; ++offset) {
        Cell cell = vertical ? (Cell){offset, direction == NORTH ? 0 : game->height - 1} :
                              (Cell){direction == EAST ? game->width - 1 : 0, offset};
        if (GameDistance(cell, game->spawn.head) >= CHASE_MIN_ROUTE && RandomBelow(++eligible) == 0) chosen = cell;
    }
    return chosen;
}

static bool BossSpawnClear(const Game *game, Spawn spawn)
{
    for (int i = 1 - BOSS_LENGTH; i <= 1; ++i) {
        Cell cell = SpawnCell(spawn, i);
        if (!InMap(game, cell) || game->map[cell.y][cell.x] != FLOOR || InLaunchBay(game, cell)) return false;
    }
    return true;
}

static Spawn PickBossSpawn(const Game *game, int index)
{
    Spawn chosen = {{-1, -1}, EAST};
    int best = -1;
    int eligible = 0;
    bool horizontal = game->spawn.direction == EAST || game->spawn.direction == WEST;
    for (int y = 1; y < game->height - 1; ++y) {
        for (int x = 1; x < game->width - 1; ++x) {
            Cell head = {x, y};
            bool high_flank = horizontal ? y >= game->height / 2 : x >= game->width / 2;
            int score = (high_flank == (index == 1)) + 2 * (GameDistance(head, game->spawn.head) >= 10);
            if (game->exit.x >= 0) score += GameDistance(head, game->exit) >= 7;
            if (index == BOSS_FROST && GameHasBoss(game, BOSS_IRON)) {
                score += GameDistance(head, game->bosses[BOSS_IRON].spawn.head) >= 8;
            }
            if (score < best) continue;
            for (Direction direction = NORTH; direction <= WEST; ++direction) {
                Spawn spawn = {head, direction};
                if (!BossSpawnClear(game, spawn)) continue;
                if (score > best) {
                    best = score;
                    eligible = 0;
                }
                if (RandomBelow(++eligible) == 0) chosen = spawn;
            }
        }
    }
    return chosen;
}

/* Lay out the exit and launch lanes before adding obstacles, speed strips and cargo. */
/* [Self-authored] Campaign work introduced successive cargo boards, then a dedicated chase arena with its own layout. */
static void SpawnMap(Game *game)
{
    int area = Capacity(game);
    for (int y = 0; y < game->height; ++y) game->map[y] = game->tiles + y * game->width;
    for (int i = 0; i < area; ++i) game->tiles[i] = FLOOR;
    game->food_count = 0;
    game->exit = (Cell){-1, -1};
    game->spawn = PickPlayerSpawn(game);
    bool finale = game->stage == CAMPAIGN_STAGES;
    if (finale) {
        game->exit = PickChaseExit(game);
        game->map[game->exit.y][game->exit.x] = LOCKED_EXIT;
    }
    if (game->stage >= FROST_STAGE) {
        for (int i = 0; i < BOSS_COUNT; ++i) game->bosses[i].spawn.head.x = -1;
        for (int i = 0; i < BOSS_COUNT; ++i) {
            if (GameHasBoss(game, i)) game->bosses[i].spawn = PickBossSpawn(game, i);
        }
        ResetChase(game);
    } else {
        PlaceSnake(game);
    }
    if (finale) {
        game->goal = CHASE_TARGET_LENGTH;
        AddRocks(game, 26);
        OpenGates(game);
        for (int i = 0; i < 2; ++i) {
            AddStrip(game, SLOW_ZONE, 3);
            AddStrip(game, FAST_ZONE, 3);
        }
        RefillFood(game);
        return;
    }

    const int length = area < 80 ? 2 : area < 200 ? 3 : 4;
    if (game->stage > 0) {
        game->goal = START_LENGTH + game->stage + 2;
        if (game->stage == 2) AddRocks(game, area / 85 + 1);
        if (game->stage == 3) AddRocks(game, area / 58 + 2);
        if (game->stage == 4) AddRocks(game, area / 40 + 3);
        if (game->stage >= 2) AddStrip(game, SLOW_ZONE, length);
        if (game->stage >= 3) {
            AddStrip(game, FAST_ZONE, length);
            OpenGates(game);
        }
    } else {
        game->goal = area / 5;
        if (game->goal < 6) game->goal = 6;
        if (game->goal > 24) game->goal = 24;
        AddRocks(game, area / 26 + 1);
        int count = area >= 240 ? 2 : 1;
        for (int i = 0; i < count; ++i) {
            AddStrip(game, SLOW_ZONE, length);
            AddStrip(game, FAST_ZONE, length);
        }
    }
    RefillFood(game);
}

static int StartingShields(const Game *game)
{
    int minimum = game->stage == CAMPAIGN_STAGES ? 2 : game->stage > 0;
    return minimum + (game->pilot == PILOT_AEGIS);
}

static int StartingCharges(Pilot pilot)
{
    return pilot == PILOT_GLINT ? 2 : 1;
}

/* Build the replacement in temporary storage so a failed allocation leaves the current game intact. */
/* [Self-authored] The original scaffold defines board and body ownership and how a new game is started. */
static bool StartGame(Game *game, int width, int height, Pilot pilot, BodyRule body_rule, int stage)
{
    if (width < MIN_EDGE || height < MIN_EDGE || width > MAX_EDGE || height > MAX_EDGE ||
        (unsigned)pilot >= PILOT_COUNT || (unsigned)body_rule > RULE_CLASSIC) {
        return false;
    }
    Game next = {
        .width = width, .height = height, .sector = 1, .pilot = pilot, .stage = stage,
        .body_rule = body_rule,
        .pulse_charges = StartingCharges(pilot)
    };
    size_t area = (size_t)Capacity(&next);
    size_t rows = (size_t)height;
    /* Widening only a short edge for a solo arena fits within the finale capacity. */
    if (stage > 0) {
        if (area < CHASE_WIDTH * CHASE_HEIGHT) area = CHASE_WIDTH * CHASE_HEIGHT;
        if (rows < CHASE_HEIGHT) rows = CHASE_HEIGHT;
    }
    /* [Use of AI] Codex helped write the heap allocation and cleanup paths around the original storage design. */
    next.map = malloc(rows * sizeof *next.map);
    next.tiles = malloc(area * sizeof *next.tiles);
    next.body = malloc(area * sizeof *next.body);
    next.search = malloc(area * sizeof *next.search);
    next.seen = malloc(area * sizeof *next.seen);
    if (!next.map || !next.tiles || !next.body || !next.search || !next.seen) {
        GameDestroy(&next);
        return false;
    }
    next.lives = StartingShields(&next);
    SpawnMap(&next);
    GameDestroy(game);
    *game = next;
    return true;
}

bool GameStart(Game *game, int width, int height, Pilot pilot, BodyRule body_rule)
{
    return StartGame(game, width, height, pilot, body_rule, 0);
}

/* [Self-authored] Start the five-stage campaign through the ordinary game setup interface. */
bool GameStartCampaign(Game *game, int width, int height, Pilot pilot, BodyRule body_rule)
{
    return StartGame(game, width, height, pilot, body_rule, 1);
}

/* Every stage fits the buffers reserved when the campaign starts. */
/* [Self-authored] Campaign progression keeps the completed cargo total when the player walks through an exit. */
static void EnterStage(Game *game, int stage, int cleared_cargo, bool keep_inventory)
{
    int width = game->width, height = game->height;
    if (stage == CAMPAIGN_STAGES) {
        width = CHASE_WIDTH;
        height = CHASE_HEIGHT;
    } else if (stage >= FROST_STAGE) {
        if (width < SOLO_MIN_WIDTH) width = SOLO_MIN_WIDTH;
        if (height < SOLO_MIN_HEIGHT) height = SOLO_MIN_HEIGHT;
    }
    Game next = {
        .width = width, .height = height,
        .map = game->map, .tiles = game->tiles, .body = game->body,
        .search = game->search, .seen = game->seen,
        .pilot = game->pilot, .body_rule = game->body_rule,
        .stage = stage, .sector = stage, .cleared_cargo = cleared_cargo,
        .pulse_charges = StartingCharges(game->pilot)
    };
    next.lives = StartingShields(&next);
    if (keep_inventory) {
        int carried = game->lives < 3 ? game->lives : 3;
        if (carried > next.lives) next.lives = carried;
        if (game->pulse_charges > next.pulse_charges) next.pulse_charges = game->pulse_charges;
    }
    SpawnMap(&next);
    *game = next;
}

/* Keep earlier stages cleared while giving the current stage a fresh layout. */
/* [Self-authored] Stage retries keep the campaign's completed stages and reset the current attempt. */
void GameRetryStage(Game *game)
{
    if (game->stage > 0 && game->ended) EnterStage(game, game->stage, game->cleared_cargo, false);
}

bool GameExitOpen(const Game *game)
{
    return game->map && game->exit.x >= 0 && game->map[game->exit.y][game->exit.x] == EXIT_DOOR;
}

/* [Use of AI] The later solo-pursuit update gave Glacier Wraith and Magma Tyrant their own stages. */
bool GameHasBoss(const Game *game, int index)
{
    if (index == BOSS_FROST) return game->stage == FROST_STAGE || game->stage == CAMPAIGN_STAGES;
    if (index == BOSS_IRON) return game->stage == MAGMA_STAGE || game->stage == CAMPAIGN_STAGES;
    return false;
}

/* [Use of AI] Codex helped add a post-victory rematch with a fresh finale layout. */
bool GameRematch(Game *game)
{
    if (game->stage != CAMPAIGN_STAGES || !game->ended || !GameExitOpen(game) ||
        !GameSameCell(GameSegment(game, 0), game->exit)) return false;
    EnterStage(game, CAMPAIGN_STAGES, game->cleared_cargo, false);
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

Booster GameTileBooster(Tile tile)
{
    switch (tile) {
        case CHARGED_SPEED: return BOOST_SPEED;
        case CHARGED_SHRINK: return BOOST_SHRINK;
        case CHARGED_LIFE: return BOOST_LIFE;
        default: return BOOST_NONE;
    }
}

/* [Self-authored] Speed, shrink, and extra life are the three effects in the original booster work. */
/* [Use of AI] Codex also helped implement the C code for these effects. */
static void ApplyBooster(Game *game, Booster booster)
{
    game->last_booster = booster;
    switch (booster) {
        case BOOST_SPEED: game->speed_left = 5.0f; break;
        case BOOST_SHRINK:
            game->length = game->length > START_LENGTH + 3 ? game->length - 3 : START_LENGTH;
            break;
        case BOOST_LIFE: ++game->lives; break;
        case BOOST_NONE: break;
    }
}

static void RechargePilot(Game *game)
{
    if (game->pilot_charge_sector == game->sector || game->pulse_charges >= MAX_CHARGES) return;
    ++game->pulse_charges;
    game->pilot_charge_sector = game->sector;
    game->passive_triggered = true;
}

/* Boss contact ends the attempt immediately. Other impacts can spend a shield. */
static Step Crash(Game *game, Cell attempted, Impact impact)
{
    game->impact = attempted;
    game->last_impact = impact;
    game->smooth_step = false;
    if (impact == IMPACT_BOSS || game->lives == 0) {
        game->ended = true;
        return STEP_LOST;
    }
    --game->lives;
    game->recoil_left = 0;
    game->speed_left = 0;
    game->pulse_left = 0;
    game->chain_count = 0;
    game->chain_left = 0;
    game->terrain_steps = 0;
    game->terrain_last = FLOOR;
    /* The protected lane guarantees a playable restart on any map. */
    if (game->stage >= FROST_STAGE) {
        ResetChase(game);
        RelocateFood(game);
    } else PlaceSnake(game);
    return STEP_RESCUED;
}

static bool CanCrossWall(const Game *game)
{
    return game->pulse_left > 0 && (game->pilot == PILOT_GLINT || game->pilot == PILOT_AEGIS);
}

/* The outer boundary is never a wall tile. Resolve a breach only after other hazards are checked. */
static void CrossWall(Game *game, Cell cell, bool ice)
{
    game->wall_cell = cell;
    if (game->pilot == PILOT_GLINT) {
        game->wall_action = WALL_PHASED;
        RechargePilot(game);
        return;
    }
    if (ice) {
        BossAttack *wall = &game->attacks[BOSS_FROST];
        for (int i = 0; i < wall->count; ++i) {
            if (GameSameCell(cell, wall->cells[i])) {
                wall->cells[i] = wall->cells[--wall->count];
                break;
            }
        }
        if (wall->count == 0) wall->life = 0;
    } else {
        game->map[cell.y][cell.x] = FLOOR;
        --game->rocks;
    }
    game->wall_action = WALL_BROKEN;
    game->pulse_left = 0;
    game->recoil_left = 1.6f;
}

/* The four-delivery refill and the quick-pickup chain earn charges independently. */
/* [Use of AI] Codex helped add the timed cargo chain and its charge reward. */
static void RegisterDelivery(Game *game)
{
    ++game->delivered;
    if ((game->cleared_cargo + game->delivered) % 4 == 0 && game->pulse_charges < MAX_CHARGES) {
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
        game->chain_left = CHAIN_WINDOW;
    }
}

/* [Self-authored] Collecting a cargo tile updates progress and grows the snake before any booster effect. */
static void CollectCargo(Game *game, Cell head, Booster booster)
{
    ++game->length;
    RegisterDelivery(game);
    ApplyBooster(game, booster);
    /* The tail slides from its own old cell when the booster removes segments. */
    if (booster == BOOST_SHRINK) game->old_tail = GameSegment(game, game->length);
    game->map[head.y][head.x] = FLOOR;
    for (int i = 0; i < game->food_count; ++i) {
        if (!GameSameCell(game->food[i], head)) continue;
        /* Keep existing cargo in placement order. */
        --game->food_count;
        memmove(game->food + i, game->food + i + 1, (size_t)(game->food_count - i) * sizeof *game->food);
        break;
    }
}

static void TickChain(Game *game)
{
    if (game->chain_left > 0 && --game->chain_left == 0) game->chain_count = 0;
}

static bool HitsBoss(const Game *game, Cell head);

static void MarkExitHazards(Game *game)
{
    MarkBossCells(game);
    for (int i = 0; i < BOSS_COUNT; ++i) {
        const BossAttack *attack = &game->attacks[i];
        if (!GameHasBoss(game, i) || (attack->windup == 0 && attack->life == 0)) continue;
        for (int j = 0; j < attack->count; ++j) {
            Cell cell = attack->cells[j];
            game->seen[cell.y * game->width + cell.x] = true;
        }
    }
    const Ultimate *magma = &game->ultimates[BOSS_IRON];
    if (magma->windup > 0 || magma->life > 0) {
        for (int y = 0; y < game->height; ++y) {
            for (int x = 0; x < game->width; ++x) {
                if (GameMeteorTile(game, (Cell){x, y})) game->seen[y * game->width + x] = true;
            }
        }
    }
}

/* [Self-authored] The campaign opens a walk-in exit at the length goal, or sooner if no pickup can be placed. */
static Step OpenStageExit(Game *game)
{
    ClearFood(game);
    Cell head = GameSegment(game, 0);
    Cell door = SpawnCell(game->spawn, 1);
    int best = -1;
    int end = 1;
    /* Search routes from the last pickup without relying on a warp or reversing. */
    memset(game->seen, 0, (size_t)Capacity(game) * sizeof *game->seen);
    MarkExitHazards(game);
    if (game->body_rule == RULE_CLASSIC) {
        for (int i = 1; i < game->length - 1; ++i) {
            Cell part = GameSegment(game, i);
            game->seen[part.y * game->width + part.x] = true;
        }
    }
    game->seen[head.y * game->width + head.x] = true;
    game->search[0] = head;
    for (int read = 0; read < end; ++read) {
        for (Direction direction = NORTH; direction <= WEST; ++direction) {
            if (read == 0 && !GameCanTurn(game->direction, direction)) continue;
            Cell cell = NextCell(game->search[read], direction);
            if (!InMap(game, cell)) continue;
            int slot = cell.y * game->width + cell.x;
            Tile tile = game->map[cell.y][cell.x];
            if (game->seen[slot] || tile == ROCK || tile == GATE) continue;
            game->seen[slot] = true;
            game->search[end++] = cell;

            if (Covers(game, cell, game->length)) continue;
            int distance = GameDistance(head, cell);
            int score = (tile == FLOOR ? 16 : 0) + (InLaunchBay(game, cell) ? 0 : 8) +
                        (distance <= 5 ? distance : 5 - (distance - 5));
            if (score > best) {
                best = score;
                door = cell;
            }
        }
    }
    if (best < 0) {
        /* If a vortex is the only way forward, use its square for the exit. */
        for (Direction direction = NORTH; direction <= WEST; ++direction) {
            Cell cell = NextCell(head, direction);
            if (!GameCanTurn(game->direction, direction) || !InMap(game, cell) ||
                game->map[cell.y][cell.x] == ROCK || HitsBody(game, cell, false) || HitsBoss(game, cell)) continue;
            if (game->map[cell.y][cell.x] == GATE) {
                Cell partner = PairedGate(game, cell);
                game->map[partner.y][partner.x] = FLOOR;
                game->gates_open = false;
            }
            door = cell;
            break;
        }
    }
    game->exit = door;
    game->map[door.y][door.x] = EXIT_DOOR;
    return STEP_EXIT_OPEN;
}

/* Onyx Ram earns at most one charge per strip type in a stage. */
/* [Use of AI] The elemental update lets Onyx Ram recover charges from consecutive pace tiles. */
static void TrackTerrainCharge(Game *game)
{
    if (game->pilot != PILOT_AEGIS) return;
    Tile pace = GamePaceTile(game);
    if (pace != game->terrain_last || pace == FLOOR) game->terrain_steps = 0;
    game->terrain_last = pace;
    if (pace == FLOOR) return;
    if (game->terrain_steps < TERRAIN_CHARGE_STEPS) ++game->terrain_steps;
    unsigned reward = pace == SLOW_ZONE ? 1u : 2u;
    if (game->terrain_steps == TERRAIN_CHARGE_STEPS && !(game->terrain_rewards & reward) &&
        game->pulse_charges < MAX_CHARGES) {
        ++game->pulse_charges;
        game->terrain_rewards |= reward;
        game->passive_triggered = true;
    }
}

/* Save the old tail for drawing, then rotate the head slot instead of shifting the body. */
/* [Self-authored] The original body design advances the head and keeps the prior tail position for the view. */
static void MoveHead(Game *game, Cell head, Direction direction)
{
    game->old_tail = GameSegment(game, game->length - 1);
    game->first = (game->first + Capacity(game) - 1) % Capacity(game);
    game->body[game->first] = head;
    game->direction = direction;
    game->smooth_step = true;
    TrackTerrainCharge(game);
}

static bool AttackCovers(const BossAttack *attack, Cell cell)
{
    for (int i = 0; i < attack->count; ++i) {
        if (GameSameCell(attack->cells[i], cell)) return true;
    }
    return false;
}

static bool AttackTile(const Game *game, Cell cell, int index)
{
    if (!InMap(game, cell) || InLaunchBay(game, cell)) return false;
    Tile tile = game->map[cell.y][cell.x];
    if (tile == ROCK || tile == GATE || tile == EXIT_DOOR || tile == LOCKED_EXIT) return false;
    const BossAttack *other = &game->attacks[1 - index];
    if ((other->windup > 0 || other->life > 0) && AttackCovers(other, cell)) return false;
    if (index == BOSS_FROST) {
        for (int i = 0; i < BOSS_COUNT; ++i) {
            if (!GameHasBoss(game, i)) continue;
            for (int j = 0; j < BOSS_LENGTH; ++j) {
                if (GameSameCell(game->bosses[i].body[j], cell)) return false;
            }
        }
    }
    return true;
}

static void PrepareFire(const Game *game, BossAttack *attack, Cell player)
{
    const Boss *boss = &game->bosses[BOSS_IRON];
    Cell head = boss->body[0];
    int dx = player.x - head.x, dy = player.y - head.y;
    Direction horizontal = dx >= 0 ? EAST : WEST;
    Direction vertical = dy >= 0 ? SOUTH : NORTH;
    Direction aim = abs(dx) >= abs(dy) ? horizontal : vertical;
    if (!GameCanTurn(boss->direction, aim)) aim = aim == horizontal ? vertical : horizontal;
    if (!GameCanTurn(boss->direction, aim)) return;
    attack->direction = aim;
    Cell cell = head;
    for (int i = 0; i < ATTACK_CELLS; ++i) {
        cell = NextCell(cell, aim);
        if (!AttackTile(game, cell, BOSS_IRON)) break;
        attack->cells[attack->count++] = cell;
    }
}

static void PrepareIce(const Game *game, BossAttack *attack, Cell player)
{
    Spawn lead = {player, game->direction};
    Direction across = (Direction)((game->direction + 1) % 4);
    attack->direction = across;
    for (int ahead = 3; ahead >= 2; --ahead) {
        Spawn wall = {SpawnCell(lead, ahead), across};
        attack->count = 0;
        for (int side = -1; side <= 1; ++side) {
            Cell cell = SpawnCell(wall, side);
            if (AttackTile(game, cell, BOSS_FROST)) attack->cells[attack->count++] = cell;
        }
        if (attack->count >= 2) return;
    }
    attack->count = 0;
}

/* [Use of AI] Codex helped add the timed fire and ice warnings used by the later boss encounters. */
static void PlanBossAttacks(Game *game)
{
    if (game->chase_delay > 0 || GamePaceTile(game) == FAST_ZONE) return;
    Cell player = GameSegment(game, 0);
    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (!GameHasBoss(game, i)) continue;
        BossAttack *attack = &game->attacks[i];
        if (attack->cooldown > 0 || attack->windup > 0 || attack->life > 0) continue;
        if (GameDistance(player, game->bosses[i].body[0]) > (i == BOSS_IRON ? 10 : 13)) continue;
        attack->count = 0;
        if (i == BOSS_IRON) PrepareFire(game, attack, player);
        else PrepareIce(game, attack, player);
        if (attack->count > 0) {
            attack->windup = ATTACK_WINDUP;
            attack->cooldown = (i == BOSS_IRON ? 12 : 15) + (game->stage == CAMPAIGN_STAGES ? 0 : 4);
        }
    }
}

/* Attack lifetimes count grid steps. A brake delays the windup without extending an active attack. */
static void AdvanceBossAttacks(Game *game)
{
    if (game->chase_delay == 0 && game->ultimate_spacing > 0) --game->ultimate_spacing;
    bool finale = game->stage == CAMPAIGN_STAGES;
    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (!GameHasBoss(game, i)) continue;
        BossAttack *attack = &game->attacks[i];
        if (attack->cooldown > 0) --attack->cooldown;
        if (attack->life > 0) --attack->life;
        if (game->chase_delay == 0 && attack->windup > 0 && --attack->windup == 0) {
            attack->life = i == BOSS_IRON ? 3 : ICE_WALL_STEPS;
        }
        Ultimate *ultimate = &game->ultimates[i];
        if (ultimate->cooldown > 0) --ultimate->cooldown;
        if (ultimate->life > 0) --ultimate->life;
        if (game->chase_delay == 0 && ultimate->windup > 0 && --ultimate->windup == 0) {
            if (i == BOSS_IRON) ultimate->life = finale ? MAGMA_STEPS : 5;
            else ultimate->life = finale ? ICE_AGE_STEPS : 6;
        }
    }
}

static bool MeteorGround(const Game *game, Cell cell)
{
    if (!InMap(game, cell) || InLaunchBay(game, cell)) return false;
    Tile tile = game->map[cell.y][cell.x];
    return tile == FLOOR || tile == SLOW_ZONE || tile == FAST_ZONE ||
           tile == CARGO || GameTileBooster(tile) != BOOST_NONE;
}

bool GameMeteorTile(const Game *game, Cell cell)
{
    if (!GameHasBoss(game, BOSS_IRON) || !MeteorGround(game, cell)) return false;
    for (int i = 0; i < game->meteor_count; ++i) {
        if (GameDistance(cell, game->meteors[i]) <= 1) return true;
    }
    return false;
}

/* Spread landing spots apart and keep them away from the exit. */
static void ScatterMeteors(Game *game, Cell player)
{
    game->meteor_count = 0;
    const int limit = game->stage == CAMPAIGN_STAGES ? METEOR_COUNT : 2;
    for (int i = 0; i < limit; ++i) {
        Cell chosen = {-1, -1};
        int eligible = 0;
        for (int y = 1; y < game->height - 1; ++y) {
            for (int x = 1; x < game->width - 1; ++x) {
                Cell cell = {x, y};
                int distance = GameDistance(cell, player);
                if (!MeteorGround(game, cell) || distance < 3 || (i == 0 && distance > 9) ||
                    GameDistance(cell, game->exit) < 3) continue;
                bool separated = true;
                for (int j = 0; j < i; ++j) {
                    if (GameDistance(cell, game->meteors[j]) < 6) separated = false;
                }
                if (!separated) continue;
                int floor = 1;
                for (Direction d = NORTH; d <= WEST; ++d) floor += MeteorGround(game, NextCell(cell, d));
                if (floor >= 3 && RandomBelow(++eligible) == 0) chosen = cell;
            }
        }
        if (chosen.x < 0) break;
        game->meteors[game->meteor_count++] = chosen;
    }
}

/* [Use of AI] Codex assisted with Ice Age, Meteor Volcano, and spacing their callouts. */
static void PlanUltimates(Game *game)
{
    /* Space the callouts even when two independent cooldowns become ready together. */
    if (game->chase_delay > 0 || game->ultimate_spacing > 0) return;
    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (!GameHasBoss(game, i)) continue;
        Ultimate *ultimate = &game->ultimates[i];
        if (ultimate->cooldown > 0 || ultimate->windup > 0 || ultimate->life > 0) continue;
        if (i == BOSS_IRON) {
            ScatterMeteors(game, GameSegment(game, 0));
            if (game->meteor_count == 0) continue;
        }
        ultimate->source = game->bosses[i].body[0];
        ultimate->windup = i == BOSS_IRON ? 4 : 3;
        ultimate->cooldown = (i == BOSS_IRON ? 32 : 29) + (game->stage == CAMPAIGN_STAGES ? 0 : 8);
        game->ultimate_spacing = ULTIMATE_GAP_STEPS;
        return;
    }
}

static bool BossCanEnter(const Game *game, int index, const Cell body[BOSS_LENGTH], Cell cell)
{
    if (!InMap(game, cell)) return false;
    Tile tile = game->map[cell.y][cell.x];
    if (tile == ROCK || tile == GATE || tile == EXIT_DOOR || tile == LOCKED_EXIT) return false;
    const BossAttack *ice = &game->attacks[BOSS_FROST];
    if ((ice->windup > 0 || ice->life > 0) && AttackCovers(ice, cell)) return false;
    /* The tail vacates during this move. Other occupied cells remain solid. */
    for (int j = 0; j < BOSS_LENGTH - 1; ++j) {
        if (GameSameCell(body[j], cell)) return false;
    }
    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (i == index || !GameHasBoss(game, i)) continue;
        const Boss *boss = &game->bosses[i];
        for (int j = 0; j < BOSS_LENGTH; ++j) {
            if (GameSameCell(boss->body[j], cell)) return false;
        }
        if (GameSameCell(boss->next, cell)) return false;
    }
    return true;
}

static void PreviewBossStep(Cell moved[BOSS_LENGTH], const Cell body[BOSS_LENGTH], Cell head)
{
    moved[0] = head;
    memcpy(moved + 1, body, (BOSS_LENGTH - 1) * sizeof *body);
}

/* Look ahead with a simulated body so a move into a dead end scores poorly. */
/* [Use of AI] Codex helped simulate future body positions so a pursuer can avoid trapping itself. */
static int BossEscapeDepth(const Game *game, int index, const Cell body[BOSS_LENGTH], Direction facing,
                           int remaining)
{
    if (remaining == 0) return 0;
    int longest = 0;
    for (Direction turn = NORTH; turn <= WEST; ++turn) {
        if (!GameCanTurn(facing, turn)) continue;
        Cell next = NextCell(body[0], turn);
        if (!BossCanEnter(game, index, body, next)) continue;
        Cell moved[BOSS_LENGTH];
        PreviewBossStep(moved, body, next);
        int depth = 1 + BossEscapeDepth(game, index, moved, turn, remaining - 1);
        if (depth == remaining) return depth;
        if (depth > longest) longest = depth;
    }
    return longest;
}

static Direction PickChaseTurn(const Game *game, int index, const Cell body[BOSS_LENGTH], Direction facing,
                               Cell aim, Cell player, int *room)
{
    int depths[4] = {-1, -1, -1, -1};
    int scores[4] = {0};
    int best_score = 0;
    *room = -1;
    for (Direction turn = NORTH; turn <= WEST; ++turn) {
        if (!GameCanTurn(facing, turn)) continue;
        Cell cell = NextCell(body[0], turn);
        if (!BossCanEnter(game, index, body, cell)) continue;
        Cell moved[BOSS_LENGTH];
        PreviewBossStep(moved, body, cell);
        int depth = BossEscapeDepth(game, index, moved, turn, 2);
        int score = -3 * GameDistance(cell, aim) - GameDistance(cell, player) + (turn == facing);
        depths[turn] = depth;
        scores[turn] = score;
        if (depth > *room || (depth == *room && score > best_score)) {
            *room = depth;
            best_score = score;
        }
    }
    if (*room < 0) return facing;
    int eligible = 0;
    Direction chosen = facing;
    /* Give escape room priority, then keep the variation among equally safe turns. */
    for (Direction turn = NORTH; turn <= WEST; ++turn) {
        if (depths[turn] == *room && scores[turn] >= best_score - 3 && RandomBelow(++eligible) == 0) {
            chosen = turn;
        }
    }
    return chosen;
}

/* If the head has little room, test whether turning the body around gives the boss a better exit. */
static void PlanChaseMove(Game *game, int index)
{
    Boss *boss = &game->bosses[index];
    if (boss->cadence == 0 || game->chase_delay > 0 || game->attacks[index].windup > 0 ||
        GamePaceTile(game) == FAST_ZONE) return;
    Cell player = GameSegment(game, 0);
    /* [Self-authored] The Iron Viper chase design lets a pursuer follow the player or aim ahead to intercept. */
    Cell aim = player;
    if (GameDistance(player, boss->body[0]) >= 3 && RandomBelow(index == 0 ? 2 : 5) != 0) {
        int lookahead = index + 1 + RandomBelow(index + 2);
        for (int i = 0; i < lookahead; ++i) {
            Cell next = NextCell(aim, game->direction);
            if (!InMap(game, next) || game->map[next.y][next.x] == ROCK) break;
            aim = next;
        }
    }

    int room;
    Direction turn = PickChaseTurn(game, index, boss->body, boss->direction, aim, player, &room);
    Cell head = boss->body[0];
    /* [Use of AI] The later escape fix tests leaving tail-first if the head has no good route. */
    if (room <= 0) {
        Cell reversed[BOSS_LENGTH];
        for (int i = 0; i < BOSS_LENGTH; ++i) reversed[i] = boss->body[BOSS_LENGTH - 1 - i];
        Cell tail = reversed[0], adjacent = reversed[1];
        Direction facing = tail.x != adjacent.x ? (tail.x < adjacent.x ? WEST : EAST) :
                                                 (tail.y < adjacent.y ? NORTH : SOUTH);
        int reverse_room;
        Direction retreat = PickChaseTurn(game, index, reversed, facing, aim, player, &reverse_room);
        if (reverse_room > room) {
            boss->turning_back = true;
            head = tail;
            turn = retreat;
            room = reverse_room;
        }
    }
    if (room < 0) return;
    boss->next_direction = turn;
    boss->next = NextCell(head, turn);
    boss->intercepting = !boss->turning_back && !GameSameCell(aim, player);
}

static void PlanChaseMoves(Game *game)
{
    for (int i = 0; i < BOSS_COUNT; ++i) {
        game->bosses[i].next = (Cell){-1, -1};
        game->bosses[i].intercepting = false;
        game->bosses[i].turning_back = false;
    }
    /* A pursuer cannot claim cells occupied or already announced by the other. */
    int first = game->bosses[0].cadence % BOSS_COUNT;
    for (int i = 0; i < BOSS_COUNT; ++i) {
        int index = (first + i) % BOSS_COUNT;
        if (GameHasBoss(game, index)) PlanChaseMove(game, index);
    }
}

/* [Use of AI] The Viper body update made both occupied segments and announced destinations lethal. */
static bool HitsBoss(const Game *game, Cell head)
{
    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (!GameHasBoss(game, i)) continue;
        const Boss *boss = &game->bosses[i];
        if (GameSameCell(head, boss->next)) return true;
        for (int j = 0; j < BOSS_LENGTH; ++j) {
            if (GameSameCell(head, boss->body[j])) return true;
        }
    }
    return false;
}

/* Resolve active hazards, move the player and bosses, then plan warnings for the next step. */
static Step ChaseStep(Game *game, Cell head, Direction direction, Step move, Tile *tile, Booster booster)
{
    bool finale = game->stage == CAMPAIGN_STAGES;
    AdvanceBossAttacks(game);
    if (game->ultimates[BOSS_IRON].life > 0 && GameMeteorTile(game, head)) {
        return Crash(game, head, IMPACT_FIRE);
    }
    const BossAttack *magma = &game->attacks[BOSS_IRON];
    if (magma->life > 0 && AttackCovers(magma, head)) return Crash(game, head, IMPACT_FIRE);
    const BossAttack *frost = &game->attacks[BOSS_FROST];
    bool ice = frost->life > 0 && AttackCovers(frost, head);
    if (ice && !CanCrossWall(game)) return Crash(game, head, IMPACT_ICE);
    if (*tile == ROCK || ice) CrossWall(game, head, ice);
    MoveHead(game, head, direction);
    if (finale && GameExitOpen(game) && GameSameCell(head, game->exit)) {
        game->ended = true;
        game->smooth_step = false;
        return STEP_WON;
    }

    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (!GameHasBoss(game, i)) continue;
        Boss *boss = &game->bosses[i];
        boss->moved = boss->next.x >= 0;
        if (boss->moved) {
            if (boss->turning_back) {
                /* Swap head and tail on the board before taking the warned retreat step. */
                for (int j = 0; j < BOSS_LENGTH / 2; ++j) {
                    Cell part = boss->body[j];
                    boss->body[j] = boss->body[BOSS_LENGTH - 1 - j];
                    boss->body[BOSS_LENGTH - 1 - j] = part;
                }
            }
            boss->old_tail = boss->body[BOSS_LENGTH - 1];
            for (int j = BOSS_LENGTH - 1; j > 0; --j) boss->body[j] = boss->body[j - 1];
            boss->body[0] = boss->next;
            boss->direction = boss->next_direction;
        }
        int cadence = finale ? (i == BOSS_IRON ? 5 : 4) : (i == BOSS_IRON ? 3 : 2);
        boss->cadence = (boss->cadence + 1) % cadence;
    }
    if (game->chase_delay > 0) --game->chase_delay;
    if (*tile == CARGO || booster != BOOST_NONE) {
        if (finale) game->chase_cargo_regions |= ChaseCargoRegion(game, head);
        CollectCargo(game, head, booster);
        if (game->length >= game->goal) {
            if (finale) {
                ClearFood(game);
                game->map[game->exit.y][game->exit.x] = EXIT_DOOR;
                move = STEP_EXIT_OPEN;
            } else {
                move = OpenStageExit(game);
            }
        } else {
            move = RefillFood(game) || finale ? STEP_ATE : OpenStageExit(game);
        }
    } else {
        TickChain(game);
    }
    PlanBossAttacks(game);
    PlanUltimates(game);
    PlanChaseMoves(game);
    return move;
}

/* Handle the common movement rules before branching into the pursuit and ordinary cargo modes. */
/* [Self-authored] This is the core step interface for turning, movement, pickup, and stage progression. */
Step GameStep(Game *game, Direction direction)
{
    if (game->ended) {
        bool won = game->stage == CAMPAIGN_STAGES ? GameExitOpen(game) && GameSameCell(GameSegment(game, 0), game->exit) :
                   game->stage == 0 && game->delivered >= game->goal;
        return won ? STEP_WON : STEP_LOST;
    }
    if (!GameCanTurn(game->direction, direction)) direction = game->direction;
    Cell head = NextCell(GameSegment(game, 0), direction);
    game->last_booster = BOOST_NONE;
    game->last_impact = IMPACT_NONE;
    game->wall_action = WALL_NONE;
    game->chain_reward = false;
    game->passive_triggered = false;
    if (!InMap(game, head)) return Crash(game, head, IMPACT_WALL);
    if (game->stage >= FROST_STAGE && HitsBoss(game, head)) return Crash(game, head, IMPACT_BOSS);

    Tile *tile = &game->map[head.y][head.x];
    Booster booster = GameTileBooster(*tile);
    bool grow = *tile == CARGO || booster != BOOST_NONE;
    /* The tail vacates on a non-growth step, so it is legal to enter it. */
    bool rock = *tile == ROCK;
    if (rock && !CanCrossWall(game)) return Crash(game, head, IMPACT_ROCK);
    if (HitsBody(game, head, grow)) {
        return Crash(game, head, IMPACT_BODY);
    }
    if (*tile == EXIT_DOOR && game->stage != CAMPAIGN_STAGES) {
        EnterStage(game, game->stage + 1, game->cleared_cargo + game->delivered, true);
        return STEP_STAGE;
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
            if (game->pilot == PILOT_COIL) RechargePilot(game);
        }
    }

    if (game->stage >= FROST_STAGE) return ChaseStep(game, head, direction, move, tile, booster);
    if (rock) CrossWall(game, head, false);
    MoveHead(game, head, direction);
    if (!grow) {
        TickChain(game);
        return move;
    }

    CollectCargo(game, head, booster);
    if (game->stage > 0) {
        if (game->length >= game->goal || !RefillFood(game)) return OpenStageExit(game);
        return STEP_ATE;
    }
    if (game->delivered >= game->goal) {
        game->ended = true;
        return STEP_WON;
    }
    int sector = 1 + game->delivered * 3 / game->goal;
    if (sector > game->sector) {
        game->sector = sector;
        AddRocks(game, Capacity(game) / 54 + 1);
        if (!game->gates_open) OpenGates(game);
    }
    if (!RefillFood(game)) {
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

/* Combine the stage pace with the current terrain and timed effects. */
/* [Use of AI] Codex helped layer pace strips and timed effects over the base step interval. */
float GameInterval(const Game *game)
{
    const float starting_interval = game->stage > 0 ? 0.36f : 0.30f;
    float interval = starting_interval - 0.045f * (float)(game->sector - 1);
    if (game->stage > 0) interval = starting_interval - 0.025f * (float)(game->stage - 1);
    if (game->stage == CAMPAIGN_STAGES) interval = 0.32f;
    if (GameHasBoss(game, BOSS_FROST) && game->ultimates[BOSS_FROST].life > 0) interval *= 1.50f;
    Tile pace = GamePaceTile(game);
    if (pace == SLOW_ZONE) interval *= 1.32f;
    if (pace == FAST_ZONE) interval *= 0.76f;
    if (game->speed_left > 0) interval *= game->stage > 0 ? 0.80f : 0.66f;
    if (game->pulse_left > 0) {
        if (game->pilot == PILOT_COIL) interval *= 1.7f;
        if (game->pilot == PILOT_GLINT && interval > 0.16f) {
            interval *= 0.74f;
            if (interval < 0.16f) interval = 0.16f;
        }
    }
    if (game->recoil_left > 0) interval *= 1.55f;
    return interval;
}

void GameAdvanceTimers(Game *game, float seconds)
{
    game->speed_left = game->speed_left > seconds ? game->speed_left - seconds : 0;
    game->pulse_left = game->pulse_left > seconds ? game->pulse_left - seconds : 0;
    game->recoil_left = game->recoil_left > seconds ? game->recoil_left - seconds : 0;
}

float GameAbilityDuration(Pilot pilot)
{
    switch (pilot) {
        case PILOT_COIL: return 2.5f;
        case PILOT_GLINT: return 1.8f;
        case PILOT_AEGIS: return 4.0f;
        case PILOT_COUNT: return 0;
    }
    return 0;
}

/* All pilots spend the same charge resource, but only Jade Lock delays the pursuers. */
/* [Self-authored] The pilot update gave the three Space abilities distinct behavior and recharge rules. */
bool GamePulse(Game *game)
{
    if (game->pulse_charges == 0 || game->pulse_left > 0 || game->ended) return false;
    --game->pulse_charges;
    game->pulse_left = GameAbilityDuration(game->pilot);
    if (game->stage >= FROST_STAGE && game->pilot == PILOT_COIL) {
        game->chase_delay = 2;
        PlanChaseMoves(game);
    }
    return true;
}
