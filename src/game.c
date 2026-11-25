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
    if (game->stage == CAMPAIGN_STAGES) {
        return (cell.y == game->height - 2 && cell.x < START_LENGTH + 2) ||
               (cell.y == 1 && cell.x < BOSS_LENGTH);
    }
    return cell.y == game->height / 2 && cell.x < START_LENGTH + 2;
}

static void PlaceSnake(Game *game)
{
    game->first = 0;
    game->length = START_LENGTH;
    game->direction = EAST;
    int row = game->stage == CAMPAIGN_STAGES ? game->height - 2 : game->height / 2;
    for (int i = 0; i < START_LENGTH; ++i) {
        game->body[i] = (Cell){START_LENGTH - 1 - i, row};
    }
}

static void ResetChase(Game *game)
{
    PlaceSnake(game);
    game->boss = (Boss){.direction = EAST, .next = {-1, -1}};
    for (int i = 0; i < BOSS_LENGTH; ++i) {
        game->boss.body[i] = (Cell){BOSS_LENGTH - 1 - i, 1};
    }
    game->smooth_step = false;
}

/* Keep the floor connected and avoid one-way dead ends for the snake. */
static bool FloorConnected(Game *game, int rocks)
{
    int read = 0, end = 1;
    Cell start = GameSegment(game, 0);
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
        if (game->stage == CAMPAIGN_STAGES && (cell.x == game->width - 1 || cell.y == game->height - 1)) continue;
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

static void SpawnMap(Game *game)
{
    int area = Capacity(game);
    for (int y = 0; y < game->height; ++y) game->map[y] = game->tiles + y * game->width;
    for (int i = 0; i < area; ++i) game->tiles[i] = FLOOR;
    game->food = (Cell){-1, -1};
    game->exit = (Cell){-1, -1};
    if (game->stage == CAMPAIGN_STAGES) {
        ResetChase(game);
        game->exit = (Cell){game->width - 1, 0};
        game->map[game->exit.y][game->exit.x] = EXIT_DOOR;
        game->gates[0] = (Cell){6, 7};
        game->gates[1] = (Cell){11, 3};
        game->map[7][6] = GATE;
        game->map[3][11] = GATE;
        game->gates_open = true;
        AddRocks(game, 6);
        AddStrip(game, SLOW_ZONE, 3);
        AddStrip(game, FAST_ZONE, 3);
        return;
    }

    PlaceSnake(game);
    const int length = area < 80 ? 2 : area < 200 ? 3 : 4;
    if (game->stage > 0) {
        game->goal = game->stage + 1;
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
    PlaceFood(game);
}

static int StartingShields(const Game *game)
{
    int minimum = game->stage == CAMPAIGN_STAGES ? 2 : game->stage > 0;
    return minimum + (game->pilot == PILOT_SHELL);
}

static int StartingBrakes(Pilot pilot)
{
    return pilot == PILOT_KITE ? 2 : pilot == PILOT_COIL ? 1 : 0;
}

static bool StartGame(Game *game, int width, int height, Pilot pilot, BodyRule body_rule, int stage)
{
    if (width < MIN_EDGE || height < MIN_EDGE || width > MAX_EDGE || height > MAX_EDGE ||
        (unsigned)pilot >= PILOT_COUNT || (unsigned)body_rule > RULE_CLASSIC) {
        return false;
    }
    Game next = {
        .width = width, .height = height, .sector = 1, .pilot = pilot, .stage = stage,
        .body_rule = body_rule,
        .pulse_charges = StartingBrakes(pilot)
    };
    size_t area = (size_t)Capacity(&next);
    size_t rows = (size_t)height;
    /* A campaign reserves room for the fixed chase even on a smaller cargo map. */
    if (stage > 0) {
        if (area < CHASE_WIDTH * CHASE_HEIGHT) area = CHASE_WIDTH * CHASE_HEIGHT;
        if (rows < CHASE_HEIGHT) rows = CHASE_HEIGHT;
    }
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

bool GameStartCampaign(Game *game, int width, int height, Pilot pilot, BodyRule body_rule)
{
    return StartGame(game, width, height, pilot, body_rule, 1);
}

/* Both board sizes fit the allocations from the start of the campaign. */
static void EnterStage(Game *game, int stage, int cleared_cargo, bool keep_inventory)
{
    Game next = {
        .width = stage == CAMPAIGN_STAGES ? CHASE_WIDTH : game->width,
        .height = stage == CAMPAIGN_STAGES ? CHASE_HEIGHT : game->height,
        .map = game->map, .tiles = game->tiles, .body = game->body,
        .search = game->search, .seen = game->seen,
        .pilot = game->pilot, .body_rule = game->body_rule,
        .stage = stage, .sector = stage, .cleared_cargo = cleared_cargo,
        .pulse_charges = StartingBrakes(game->pilot)
    };
    next.lives = StartingShields(&next);
    if (keep_inventory) {
        int carried = game->lives < 3 ? game->lives : 3;
        if (carried > next.lives) next.lives = carried;
        if (game->pulse_charges > next.pulse_charges) next.pulse_charges = game->pulse_charges;
    }
    if (stage == CAMPAIGN_STAGES && next.pulse_charges == 0) next.pulse_charges = 1;
    SpawnMap(&next);
    *game = next;
}

void GameRetryStage(Game *game)
{
    if (game->stage > 0 && game->ended) EnterStage(game, game->stage, game->cleared_cargo, false);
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
    if (game->stage == CAMPAIGN_STAGES) ResetChase(game);
    else PlaceSnake(game);
    return STEP_RESCUED;
}

int GameChainWindow(const Game *game)
{
    return game->pilot == PILOT_KITE ? KITE_CHAIN_WINDOW : CHAIN_WINDOW;
}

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
        game->chain_left = GameChainWindow(game);
    }
}

static Step OpenStageExit(Game *game)
{
    Cell head = GameSegment(game, 0);
    Cell door = {START_LENGTH, game->height / 2};
    int best = -1;
    int end = 1;
    /* Search routes from the last pickup without relying on a warp or reversing. */
    memset(game->seen, 0, (size_t)Capacity(game) * sizeof *game->seen);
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
                game->map[cell.y][cell.x] == ROCK || HitsBody(game, cell, false)) continue;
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
    game->food = (Cell){-1, -1};
    game->map[door.y][door.x] = EXIT_DOOR;
    return STEP_EXIT_OPEN;
}

static void MoveHead(Game *game, Cell head, Direction direction)
{
    game->old_tail = GameSegment(game, game->length - 1);
    game->first = (game->first + Capacity(game) - 1) % Capacity(game);
    game->body[game->first] = head;
    game->direction = direction;
    game->smooth_step = true;
}

static bool BossCanEnter(const Game *game, Cell cell)
{
    if (!InMap(game, cell)) return false;
    Tile tile = game->map[cell.y][cell.x];
    if (tile == ROCK || tile == GATE || tile == EXIT_DOOR) return false;
    for (int i = 0; i < BOSS_LENGTH - 1; ++i) {
        if (GameSameCell(game->boss.body[i], cell)) return false;
    }
    return true;
}

static void PlanChaseMove(Game *game)
{
    Boss *boss = &game->boss;
    boss->next = (Cell){-1, -1};
    boss->intercepting = false;
    if (boss->cadence == 0 || boss->delay > 0 || GamePaceTile(game) == FAST_ZONE) return;
    Cell player = GameSegment(game, 0);
    Cell aim = player;
    if (GameDistance(player, boss->body[0]) >= 3 && RandomBelow(4) != 0) {
        int lookahead = 1 + RandomBelow(2);
        for (int i = 0; i < lookahead; ++i) {
            Cell next = NextCell(aim, game->direction);
            if (!InMap(game, next) || game->map[next.y][next.x] == ROCK) break;
            aim = next;
        }
    }

    int scores[4] = {-1000, -1000, -1000, -1000};
    int best = -1000;
    for (Direction turn = NORTH; turn <= WEST; ++turn) {
        if (!GameCanTurn(boss->direction, turn)) continue;
        Cell cell = NextCell(boss->body[0], turn);
        if (!BossCanEnter(game, cell)) continue;
        int score = -3 * GameDistance(cell, aim) - GameDistance(cell, player) + (turn == boss->direction);
        for (Direction escape = NORTH; escape <= WEST; ++escape) {
            if (GameCanTurn(turn, escape) && BossCanEnter(game, NextCell(cell, escape))) ++score;
        }
        scores[turn] = score;
        if (score > best) best = score;
    }
    if (best == -1000) return;
    int eligible = 0;
    /* Choose among similarly good turns and commit before the player's next step. */
    for (Direction turn = NORTH; turn <= WEST; ++turn) {
        if (scores[turn] >= best - 3 && RandomBelow(++eligible) == 0) {
            boss->next_direction = turn;
            boss->next = NextCell(boss->body[0], turn);
        }
    }
    boss->intercepting = !GameSameCell(aim, player);
}

static Step ChaseStep(Game *game, Cell head, Direction direction, Step move)
{
    Boss *boss = &game->boss;
    if (GameSameCell(head, boss->next)) return Crash(game, head, IMPACT_BOSS);
    for (int i = 0; i < BOSS_LENGTH; ++i) {
        if (GameSameCell(head, boss->body[i])) return Crash(game, head, IMPACT_BOSS);
    }
    MoveHead(game, head, direction);
    if (GameSameCell(head, game->exit)) {
        game->ended = true;
        game->smooth_step = false;
        return STEP_WON;
    }

    boss->moved = boss->next.x >= 0;
    if (boss->moved) {
        boss->old_tail = boss->body[BOSS_LENGTH - 1];
        for (int i = BOSS_LENGTH - 1; i > 0; --i) boss->body[i] = boss->body[i - 1];
        boss->body[0] = boss->next;
        boss->direction = boss->next_direction;
    }
    boss->cadence = (boss->cadence + 1) % 4;
    if (boss->delay > 0) --boss->delay;
    PlanChaseMove(game);
    return move;
}

Step GameStep(Game *game, Direction direction)
{
    if (game->ended) {
        bool won = game->stage == CAMPAIGN_STAGES ? GameSameCell(GameSegment(game, 0), game->exit) :
                   game->stage == 0 && game->delivered >= game->goal;
        return won ? STEP_WON : STEP_LOST;
    }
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
            if (game->pilot == PILOT_COIL && game->warp_charge_sector != game->sector &&
                game->pulse_charges < MAX_CHARGES) {
                ++game->pulse_charges;
                game->warp_charge_sector = game->sector;
                game->passive_triggered = true;
            }
        }
    }

    if (game->stage == CAMPAIGN_STAGES) return ChaseStep(game, head, direction, move);
    MoveHead(game, head, direction);
    if (!grow) {
        if (game->chain_left > 0 && --game->chain_left == 0) game->chain_count = 0;
        return move;
    }

    ++game->length;
    RegisterDelivery(game);
    if (*tile == CHARGED) ApplyBooster(game);
    if (game->pilot == PILOT_SHELL && (game->cleared_cargo + game->delivered) % SHELL_ARMOR_CARGO == 0 &&
        game->lives == 0) {
        ++game->lives;
        game->passive_triggered = true;
    }
    /* The kept tail slides from its own old cell even when the booster removes segments. */
    if (game->last_booster == BOOST_SHRINK) game->old_tail = GameSegment(game, game->length);
    *tile = FLOOR;
    if (game->stage > 0) {
        if (game->delivered >= game->goal || !PlaceFood(game)) return OpenStageExit(game);
        return STEP_ATE;
    }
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
    const float starting_interval = game->stage > 0 ? 0.36f : 0.30f;
    float interval = starting_interval - 0.045f * (float)(game->sector - 1);
    if (game->stage > 0) interval = starting_interval - 0.025f * (float)(game->stage - 1);
    if (game->stage == CAMPAIGN_STAGES) interval = 0.32f;
    if (game->pilot == PILOT_KITE) interval *= 0.88f;
    Tile pace = GamePaceTile(game);
    if (pace == SLOW_ZONE) interval *= 1.32f;
    if (pace == FAST_ZONE) interval *= 0.76f;
    if (game->speed_left > 0) interval *= game->stage > 0 ? 0.80f : 0.66f;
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
    if (game->stage == CAMPAIGN_STAGES) {
        game->boss.delay = 2;
        PlanChaseMove(game);
    }
    return true;
}
