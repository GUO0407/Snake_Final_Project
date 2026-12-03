#include "game.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { CAMPAIGN_CARGO = 18 };

/* Attribution in these comments describes the gameplay features the fixtures exercise. */
static void CheckLayout(Game *game)
{
    int cargo = 0, rocks = 0, slow = 0, fast = 0;
    assert(!game->gates_open && game->chain_count == 0);
    assert(game->map[game->food[0].y][game->food[0].x] == CARGO);
    for (int y = 0; y < game->height; ++y) {
        assert(game->map[y] == game->tiles + y * game->width);
        for (int x = 0; x < game->width; ++x) {
            if (game->map[y][x] == ROCK) {
                ++rocks;
                continue;
            }
            if (game->map[y][x] == CARGO) ++cargo;
            if (game->map[y][x] == SLOW_ZONE) ++slow;
            if (game->map[y][x] == FAST_ZONE) ++fast;
            int exits = (x > 0 && game->map[y][x - 1] != ROCK) +
                        (x + 1 < game->width && game->map[y][x + 1] != ROCK) +
                        (y > 0 && game->map[y - 1][x] != ROCK) +
                        (y + 1 < game->height && game->map[y + 1][x] != ROCK);
            assert(exits >= 2);
        }
    }
    assert(cargo == 1 && rocks == game->rocks && rocks > 0);
    assert(slow >= 2 && fast >= 2);
    for (int i = 0; i < START_LENGTH; ++i) {
        Cell cell = GameSegment(game, i);
        assert(game->map[cell.y][cell.x] == FLOOR);
    }
    for (int x = 0; x < 5; ++x) {
        Tile tile = game->map[game->height / 2][x];
        assert(tile == FLOOR || tile == CARGO);
    }
}

/* Use fixed seeds on both square and narrow boards so a failing layout can be reproduced. */
/* [Self-authored] These runs exercise the original rectangular board and storage design. */
static void TestLayouts(void)
{
    Game game = {0};
    const int shapes[][2] = {{5, 5}, {5, 36}, {36, 5}, {11, 19}, {36, 36}};
    assert(!GameStart(&game, 4, 5, PILOT_COIL, RULE_CLASSIC));
    assert(!GameStart(&game, 36, 37, PILOT_COIL, RULE_CLASSIC));
    for (unsigned seed = 0; seed < 64; ++seed) {
        srand(seed);
        for (size_t i = 0; i < sizeof shapes / sizeof shapes[0]; ++i) {
            assert(GameStart(&game, shapes[i][0], shapes[i][1], PILOT_COIL, RULE_CLASSIC));
            assert(game.width == shapes[i][0] && game.height == shapes[i][1]);
            CheckLayout(&game);
        }
    }
    Tile **map = game.map;
    assert(!GameStart(&game, 1, 1, PILOT_COIL, RULE_CLASSIC) && game.map == map);
    GameDestroy(&game);
    GameDestroy(&game);
    assert(game.map == NULL && game.body == NULL);
    puts("PASS: 320 seeded rectangular layouts, limits, restart and cleanup");
}

/* Move the recorded pickup and its tile together when arranging a test board. */
static void ClearTestFood(Game *game)
{
    for (int i = 0; i < game->food_count; ++i) {
        Cell cell = game->food[i];
        Tile *tile = &game->map[cell.y][cell.x];
        if (*tile == CARGO || GameTileBooster(*tile) != BOOST_NONE) *tile = FLOOR;
    }
    game->food_count = 0;
}

static void PutCargo(Game *game, int x, int y, Tile food)
{
    ClearTestFood(game);
    game->food[0] = (Cell){x, y};
    game->food_count = 1;
    game->map[y][x] = food;
}

/* [Self-authored] This fixture checks the original movement, growth, and collision rules. */
static void TestMovement(void)
{
    Game game = {0};
    assert(GameStart(&game, 5, 5, PILOT_COIL, RULE_CLASSIC));
    PutCargo(&game, 3, 2, CARGO);
    assert(GameStep(&game, WEST) == STEP_ATE);
    assert(game.length == 4 && game.delivered == 1);
    assert(GameSameCell(GameSegment(&game, 0), (Cell){3, 2}));
    assert(GameSameCell(GameSegment(&game, 3), (Cell){0, 2}));

    game.map[2][4] = FLOOR;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(GameStep(&game, EAST) == STEP_LOST && game.ended);
    assert(game.last_impact == IMPACT_WALL);

    assert(GameStart(&game, 6, 5, PILOT_COIL, RULE_CLASSIC));
    game.map[1][2] = ROCK;
    assert(GameStep(&game, NORTH) == STEP_LOST);
    assert(game.last_impact == IMPACT_ROCK);

    assert(GameStart(&game, 6, 5, PILOT_COIL, RULE_CLASSIC));
    game.body[0] = (Cell){2, 2};
    game.body[1] = (Cell){2, 3};
    game.body[2] = (Cell){3, 3};
    game.body[3] = (Cell){3, 2};
    game.length = 4;
    game.direction = NORTH;
    game.map[2][3] = FLOOR;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    game.body[3] = (Cell){4, 3};
    game.length = 5;
    game.map[3][3] = FLOOR;
    assert(GameStep(&game, SOUTH) == STEP_LOST);
    assert(game.last_impact == IMPACT_BODY);
    GameDestroy(&game);
    puts("PASS: growth, reverse rejection, wall, rock, vacating tail and self collision");
}

/* Read the spawned booster first, then change the seed to check that pickup does not reroll it. */
/* [Self-authored] The cases cover the speed, shrink, and extra-life effects in the initial booster work. */
/* [Use of AI] The seeded preview check covers the later change that fixes the booster choice at placement time. */
static void TestBoosters(void)
{
    Game game = {0};
    bool found[4] = {false};
    for (unsigned seed = 0; seed < 100; ++seed) {
        srand(seed);
        assert(GameStart(&game, 10, 8, PILOT_COIL, RULE_CLASSIC));
        game.goal = 24;
        game.delivered = 1;
        PutCargo(&game, 3, 4, CARGO);
        assert(GameStep(&game, EAST) == STEP_ATE && game.last_booster == BOOST_NONE);
        Tile charged = game.map[game.food[0].y][game.food[0].x];
        Booster preview = GameTileBooster(charged);
        assert(preview != BOOST_NONE);
        found[preview] = true;
        PutCargo(&game, 4, 4, charged);
        Cell kept_tail = GameSegment(&game, START_LENGTH - 1);
        float base = GameInterval(&game);
        srand(seed + 100);
        assert(GameStep(&game, EAST) == STEP_ATE && game.last_booster == preview);
        switch (preview) {
            case BOOST_SPEED:
                assert(game.length == 5 && game.speed_left == 5.0f);
                assert(GameInterval(&game) < base);
                GameAdvanceTimers(&game, 5.0f);
                assert(GameInterval(&game) == base);
                break;
            case BOOST_SHRINK:
                assert(game.length == START_LENGTH);
                assert(game.smooth_step && GameSameCell(game.old_tail, kept_tail));
                break;
            case BOOST_LIFE: {
                assert(game.lives == 1);
                Cell food = game.food[0];
                game.map[3][4] = ROCK;
                assert(GameStep(&game, NORTH) == STEP_RESCUED);
                assert(game.lives == 0 && game.delivered == 3 && !game.ended);
                assert(GameSameCell(game.food[0], food));
                assert(game.length == START_LENGTH && game.direction == EAST);
                assert(game.chain_count == 0 && game.chain_left == 0);
                break;
            }
            case BOOST_NONE: assert(!"Charged cargo must grant a booster."); break;
        }
    }
    assert(found[BOOST_SPEED] && found[BOOST_SHRINK] && found[BOOST_LIFE]);
    GameDestroy(&game);
    puts("PASS: three randomized booster previews match pickups and preserve shield recovery");
}

static void TestProgress(void)
{
    Game game = {0};
    assert(GameStart(&game, 5, 5, PILOT_COIL, RULE_CLASSIC));
    assert(game.goal == 6);
    float base = GameInterval(&game);
    assert(GamePulse(&game) && !GamePulse(&game) && game.pulse_charges == 0);
    assert(GameInterval(&game) > base);
    GameAdvanceTimers(&game, 2.5f);
    assert(GameInterval(&game) == base && !GamePulse(&game));

    game.delivered = 1;
    PutCargo(&game, 3, 2, CARGO);
    assert(GameStep(&game, EAST) == STEP_ATE && game.sector == 2);
    assert(GameTileBooster(game.map[game.food[0].y][game.food[0].x]) != BOOST_NONE);
    game.delivered = 3;
    PutCargo(&game, 4, 2, CARGO);
    assert(GameStep(&game, EAST) == STEP_ATE && game.sector == 3);
    assert(game.pulse_charges == 1 && GameInterval(&game) < base);
    game.delivered = 5;
    PutCargo(&game, 4, 1, CHARGED_LIFE);
    assert(GameStep(&game, NORTH) == STEP_WON && game.ended);
    assert(game.delivered == game.goal && game.food_count == 0 && game.last_booster == BOOST_LIFE);
    assert(!GamePulse(&game) && GameStep(&game, NORTH) == STEP_WON);
    GameDestroy(&game);
    puts("PASS: sector progression, pulse inventory, charged cadence and win state");
}

static void TestGatePlacement(void)
{
    Game game = {0};
    const int sizes[][2] = {{5, 5}, {5, 36}, {36, 5}, {16, 12}};
    for (unsigned seed = 0; seed < 48; ++seed) {
        srand(seed);
        for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; ++i) {
            assert(GameStart(&game, sizes[i][0], sizes[i][1], PILOT_COIL, RULE_CLASSIC));
            game.delivered = (game.goal + 2) / 3 - 1;
            PutCargo(&game, 3, game.height / 2, CARGO);
            assert(GameStep(&game, EAST) == STEP_ATE && game.sector == 2 && game.gates_open);
            for (int j = 0; j < 2; ++j) {
                Cell gate = game.gates[j];
                assert(game.map[gate.y][gate.x] == GATE);
                assert(gate.y != game.height / 2 || gate.x >= 5);
                assert(!GameSameCell(gate, game.food[0]));
                for (int k = 0; k < game.length; ++k) {
                    assert(!GameSameCell(gate, GameSegment(&game, k)));
                }
            }
            assert(GameDistance(game.gates[0], game.gates[1]) >= 3);
        }
    }
    GameDestroy(&game);
    puts("PASS: 192 seeded gate pairs avoid cargo, the body and the launch bay");
}

/* Give both body rules the same gate layout so their traversal results are comparable. */
static void ArrangeGateStep(Game *game, BodyRule rule)
{
    assert(GameStart(game, 9, 8, PILOT_COIL, rule));
    ClearTestFood(game);
    game->gates_open = true;
    game->gates[0] = (Cell){3, 4};
    game->gates[1] = (Cell){6, 4};
    game->map[4][3] = GATE;
    game->map[4][6] = GATE;
    game->map[4][7] = FLOOR;
}

/* [Self-authored] The fixture compares the expanded two-step warp preview with the actual crossing. */
static void TestGateTraversal(void)
{
    Game game = {0};
    GateArrow arrow;
    ArrangeGateStep(&game, RULE_CLASSIC);
    assert(!GameGateAhead(&game, NORTH, &arrow));
    assert(GameGateAhead(&game, EAST, &arrow));
    assert(!arrow.blocked && arrow.direction == EAST && GameSameCell(arrow.exit, game.gates[1]));
    assert(GameSameCell(arrow.entry, game.gates[0]));
    assert(GameGateAhead(&game, WEST, &arrow) && arrow.direction == EAST);
    assert(GameStep(&game, EAST) == STEP_WARPED);
    assert(game.smooth_step);
    assert(GameSameCell(GameSegment(&game, 0), game.gates[1]));
    assert(GameSameCell(GameSegment(&game, 1), (Cell){2, 4}));
    assert(GameSameCell(game.warp_entry, game.gates[0]));
    assert(game.direction == EAST && game.length == START_LENGTH && game.delivered == 0);
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(GameSameCell(GameSegment(&game, 0), (Cell){7, 4}));

    ArrangeGateStep(&game, RULE_CLASSIC);
    game.map[4][3] = FLOOR;
    game.gates[0] = (Cell){3, 3};
    game.map[3][3] = GATE;
    assert(!GameGateAhead(&game, EAST, &arrow));
    assert(GameGatePreview(&game, EAST, NORTH, &arrow));
    assert(GameSameCell(arrow.entry, game.gates[0]) && arrow.direction == NORTH && !arrow.blocked);
    assert(!GameGatePreview(&game, EAST, EAST, &arrow));
    assert(GameStep(&game, EAST) == STEP_MOVED && GameStep(&game, NORTH) == STEP_WARPED);
    assert(game.direction == NORTH && GameSameCell(GameSegment(&game, 0), game.gates[1]));

    ArrangeGateStep(&game, RULE_CLASSIC);
    game.body[0] = (Cell){7, 4};
    game.body[1] = (Cell){8, 4};
    game.body[2] = (Cell){8, 5};
    game.direction = WEST;
    assert(GameGateAhead(&game, WEST, &arrow));
    assert(!arrow.blocked && arrow.direction == WEST && GameSameCell(arrow.exit, game.gates[0]));
    assert(GameStep(&game, WEST) == STEP_WARPED && game.direction == WEST);
    assert(GameSameCell(GameSegment(&game, 0), game.gates[0]));

    ArrangeGateStep(&game, RULE_CLASSIC);
    game.body[1] = game.gates[1];
    assert(GameGateAhead(&game, EAST, &arrow) && arrow.blocked);
    assert(GameStep(&game, EAST) == STEP_GATE_BLOCKED && !game.ended);
    assert(GameSameCell(GameSegment(&game, 0), game.gates[0]));

    ArrangeGateStep(&game, RULE_CLASSIC);
    game.body[2] = game.gates[1];
    assert(GameGateAhead(&game, EAST, &arrow) && !arrow.blocked);
    assert(GameStep(&game, EAST) == STEP_WARPED);
    GameDestroy(&game);
    puts("PASS: gate previews and actual warp agree on both headings, blocked exits and vacating tail");
}

/* [Use of AI] This fixture covers the later timed cargo-chain reward. */
static void TestCargoChain(void)
{
    Game game = {0};
    assert(GameStart(&game, 15, 8, PILOT_COIL, RULE_CLASSIC));
    assert(GamePulse(&game) && game.pulse_charges == 0);
    for (int i = 0; i < CHAIN_TARGET; ++i) {
        PutCargo(&game, 3 + i, 4, CARGO);
        assert(GameStep(&game, EAST) == STEP_ATE);
        if (i < CHAIN_TARGET - 1) {
            assert(game.chain_count == i + 1 && game.chain_left == CHAIN_WINDOW);
        }
    }
    assert(game.chain_count == 0 && game.chain_left == 0);
    assert(game.chain_reward && game.pulse_charges == 1);

    assert(GameStart(&game, 15, 8, PILOT_COIL, RULE_CLASSIC));
    PutCargo(&game, 8, 4, CARGO);
    game.chain_count = CHAIN_TARGET - 1;
    game.chain_left = 2;
    GameAdvanceTimers(&game, 9);
    assert(game.chain_left == 2);
    assert(GameStep(&game, EAST) == STEP_MOVED && game.chain_left == 1);
    assert(GameStep(&game, EAST) == STEP_MOVED && game.chain_left == 0 && game.chain_count == 0);
    game.chain_count = CHAIN_TARGET - 1;
    game.chain_left = 1;
    PutCargo(&game, 5, 4, CARGO);
    assert(GameStep(&game, EAST) == STEP_ATE && game.chain_reward && game.pulse_charges == 2);

    game.pulse_charges = MAX_CHARGES;
    game.chain_count = CHAIN_TARGET - 1;
    game.chain_left = 1;
    PutCargo(&game, 6, 4, CARGO);
    assert(GameStep(&game, EAST) == STEP_ATE && !game.chain_reward);
    assert(game.pulse_charges == MAX_CHARGES && game.chain_count == 0);
    GameDestroy(&game);
    puts("PASS: cargo chain rewards, final-move pickup, expiry and charge cap");
}

/* [Self-authored] These cases cover the separate Space abilities added in the pilot redesign. */
static void TestPilots(void)
{
    Game game = {0};
    assert(GameStart(&game, 9, 8, PILOT_COIL, RULE_CLASSIC));
    float normal_interval = GameInterval(&game);
    assert(game.pilot == PILOT_COIL && game.pulse_charges == 1 && game.lives == 0);

    assert(GameStart(&game, 9, 8, PILOT_GLINT, RULE_CLASSIC));
    assert(game.pilot == PILOT_GLINT && game.pulse_charges == 2 && game.lives == 0);
    assert(GameInterval(&game) == normal_interval);
    assert(GamePulse(&game) && game.pulse_charges == 1);
    assert(GameInterval(&game) < normal_interval && !GamePulse(&game));

    assert(GameStart(&game, 9, 8, PILOT_AEGIS, RULE_CLASSIC));
    assert(game.pilot == PILOT_AEGIS && game.pulse_charges == 1 && game.lives == 1);
    assert(GamePulse(&game) && GameInterval(&game) == normal_interval);
    game.map[3][2] = ROCK;
    game.map[2][2] = ROCK;
    game.rocks = 2;
    assert(GameStep(&game, NORTH) == STEP_MOVED && game.wall_action == WALL_BROKEN);
    assert(GameSameCell(game.wall_cell, (Cell){2, 3}) && game.map[3][2] == FLOOR && game.rocks == 1);
    assert(GameSameCell(GameSegment(&game, 0), (Cell){2, 3}) && game.lives == 1 && game.pulse_left == 0);
    assert(game.recoil_left == 1.6f && GameInterval(&game) > normal_interval);
    GameAdvanceTimers(&game, 1.6f);
    assert(game.recoil_left == 0 && GameInterval(&game) == normal_interval);
    assert(GameStep(&game, NORTH) == STEP_RESCUED && game.wall_action == WALL_NONE);
    assert(game.map[2][2] == ROCK && game.pilot == PILOT_AEGIS && game.lives == 0 && game.pulse_charges == 0);

    assert(GameStart(&game, 9, 8, PILOT_AEGIS, RULE_CLASSIC));
    game.body[0] = (Cell){8, 4};
    assert(GamePulse(&game));
    assert(GameStep(&game, EAST) == STEP_RESCUED && game.last_impact == IMPACT_WALL);
    assert(game.lives == 0 && game.wall_action == WALL_NONE);
    assert(!GameStart(&game, 9, 8, PILOT_COUNT, RULE_CLASSIC) && game.pilot == PILOT_AEGIS);

    assert(GameStart(&game, 9, 8, PILOT_COIL, RULE_CLASSIC));
    assert(!game.ended && game.pulse_charges == 1 && game.lives == 0);
    GameDestroy(&game);
    puts("PASS: pilot loadouts, light speed, Stonebreaker recoil, solid exterior walls and ordinary shields");
}

static void TestPaceZones(void)
{
    Game game = {0};
    assert(GameStart(&game, 9, 8, PILOT_COIL, RULE_CLASSIC));
    const float base = GameInterval(&game);
    ClearTestFood(&game);
    game.map[4][3] = SLOW_ZONE;
    game.map[4][4] = FAST_ZONE;
    game.map[4][5] = FLOOR;

    assert(GameStep(&game, EAST) == STEP_MOVED && GamePaceTile(&game) == SLOW_ZONE);
    assert(fabsf(GameInterval(&game) - base * 1.32f) < 0.0001f);
    assert(game.length == START_LENGTH && game.delivered == 0);
    assert(GameStep(&game, EAST) == STEP_MOVED && GamePaceTile(&game) == FAST_ZONE);
    assert(fabsf(GameInterval(&game) - base * 0.76f) < 0.0001f);
    assert(GamePulse(&game));
    game.speed_left = 1.0f;
    assert(fabsf(GameInterval(&game) - base * 0.76f * 1.7f * 0.66f) < 0.0001f);
    GameAdvanceTimers(&game, 2.5f);
    assert(GameStep(&game, EAST) == STEP_MOVED && GamePaceTile(&game) == FLOOR);
    assert(GameInterval(&game) == base);
    GameDestroy(&game);
    puts("PASS: slow and fast tile intervals, effect stacking and return to normal pace");
}

static void TestBodyOverlap(void)
{
    Game game = {0};
    assert(GameStart(&game, 6, 5, PILOT_COIL, RULE_OVERLAP));
    game.body[0] = (Cell){2, 2};
    game.body[1] = (Cell){2, 3};
    game.body[2] = (Cell){3, 3};
    game.body[3] = (Cell){3, 2};
    game.body[4] = (Cell){4, 2};
    game.length = 5;
    game.direction = NORTH;
    game.map[2][3] = FLOOR;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(!game.ended && game.last_impact == IMPACT_NONE && game.length == 5);
    assert(GameSameCell(GameSegment(&game, 0), GameSegment(&game, 4)));
    game.map[2][4] = ROCK;
    assert(GameStep(&game, EAST) == STEP_LOST && game.last_impact == IMPACT_ROCK);

    ArrangeGateStep(&game, RULE_OVERLAP);
    game.body[1] = game.gates[1];
    GateArrow arrow;
    assert(GameGateAhead(&game, EAST, &arrow));
    assert(!arrow.blocked && arrow.direction == EAST && GameSameCell(arrow.exit, game.gates[1]));
    assert(GameStep(&game, EAST) == STEP_WARPED && !game.ended);
    assert(GameSameCell(GameSegment(&game, 0), GameSegment(&game, 2)));

    assert(GameStart(&game, 5, 5, PILOT_COIL, RULE_OVERLAP));
    game.map[2][3] = FLOOR;
    game.map[2][4] = FLOOR;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(GameStep(&game, EAST) == STEP_LOST && game.last_impact == IMPACT_WALL);
    GameDestroy(&game);
    puts("PASS: overlap mode allows body contact and body-covered exits while preserving solid hits");
}

static void TestPilotPassives(void)
{
    Game game = {0};
    ArrangeGateStep(&game, RULE_OVERLAP);
    game.sector = 2;
    game.map[3][6] = FLOOR;
    game.map[3][5] = FLOOR;
    game.map[4][5] = FLOOR;
    assert(GameStep(&game, EAST) == STEP_WARPED);
    assert(game.passive_triggered && game.pilot_charge_sector == 2 && game.pulse_charges == 2);
    assert(GameStep(&game, NORTH) == STEP_MOVED);
    assert(GameStep(&game, WEST) == STEP_MOVED);
    assert(GameStep(&game, SOUTH) == STEP_MOVED);
    assert(GameStep(&game, EAST) == STEP_WARPED);
    assert(!game.passive_triggered && game.pulse_charges == 2);
    game.sector = 3;
    game.map[4][4] = FLOOR;
    game.map[3][4] = FLOOR;
    game.map[3][3] = FLOOR;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(GameStep(&game, NORTH) == STEP_MOVED);
    assert(GameStep(&game, WEST) == STEP_MOVED);
    assert(GameStep(&game, SOUTH) == STEP_WARPED);
    assert(game.passive_triggered && game.pilot_charge_sector == 3 && game.pulse_charges == MAX_CHARGES);

    assert(GameStart(&game, 9, 8, PILOT_GLINT, RULE_CLASSIC));
    game.map[4][3] = ROCK;
    game.map[4][4] = ROCK;
    game.map[4][5] = ROCK;
    assert(GamePulse(&game));
    assert(GameStep(&game, EAST) == STEP_MOVED && game.passive_triggered && game.pulse_charges == 2);
    assert(game.map[4][3] == ROCK && game.wall_action == WALL_PHASED);
    assert(GameStep(&game, EAST) == STEP_MOVED && !game.passive_triggered && game.pulse_charges == 2);
    GameAdvanceTimers(&game, GameAbilityDuration(PILOT_GLINT));
    assert(GameStep(&game, EAST) == STEP_LOST && game.last_impact == IMPACT_ROCK);

    assert(GameStart(&game, 10, 8, PILOT_AEGIS, RULE_CLASSIC));
    game.pulse_charges = 0;
    for (int x = 3; x <= 6; ++x) game.map[4][x] = SLOW_ZONE;
    for (int x = 7; x <= 9; ++x) game.map[4][x] = FAST_ZONE;
    assert(GameStep(&game, EAST) == STEP_MOVED && game.terrain_steps == 1 && game.pulse_charges == 0);
    assert(GameStep(&game, EAST) == STEP_MOVED && game.terrain_steps == 2 && game.pulse_charges == 0);
    assert(GameStep(&game, EAST) == STEP_MOVED && game.passive_triggered && game.pulse_charges == 1);
    assert(GameStep(&game, EAST) == STEP_MOVED && !game.passive_triggered && game.pulse_charges == 1);
    assert(GameStep(&game, EAST) == STEP_MOVED && game.terrain_steps == 1);
    assert(GameStep(&game, EAST) == STEP_MOVED && game.terrain_steps == 2);
    assert(GameStep(&game, EAST) == STEP_MOVED && game.passive_triggered && game.pulse_charges == 2);
    assert(game.terrain_rewards == 3);
    GameDestroy(&game);
    puts("PASS: warp recharge, light phase expiration and Onyx Ram speed-strip energy in both colors");
}

static void CrossExit(Game *game)
{
    const Cell delta[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    int width = game->width;
    int root = GameSegment(game, 0).y * width + GameSegment(game, 0).x;
    int goal = game->exit.y * width + game->exit.x;
    int queue[MAX_EDGE * MAX_EDGE], parent[MAX_EDGE * MAX_EDGE];
    Direction turns[MAX_EDGE * MAX_EDGE], route[MAX_EDGE * MAX_EDGE];
    bool occupied[MAX_EDGE * MAX_EDGE] = {0};
    for (int i = 0; i < width * game->height; ++i) parent[i] = -1;
    for (int i = 1; i < game->length - 1; ++i) {
        Cell part = GameSegment(game, i);
        occupied[part.y * width + part.x] = game->body_rule == RULE_CLASSIC;
    }
    for (int i = 0; i < BOSS_COUNT; ++i) {
        if (!GameHasBoss(game, i)) continue;
        for (int j = 0; j < BOSS_LENGTH; ++j) {
            Cell part = game->bosses[i].body[j];
            occupied[part.y * width + part.x] = true;
        }
    }
    parent[root] = root;
    queue[0] = root;
    int end = 1;
    for (int read = 0; read < end && parent[goal] < 0; ++read) {
        int current = queue[read];
        for (Direction turn = NORTH; turn <= WEST; ++turn) {
            int x = current % width + delta[turn].x;
            int y = current / width + delta[turn].y;
            if (current == root && !GameCanTurn(game->direction, turn)) continue;
            if (x < 0 || x >= width || y < 0 || y >= game->height) continue;
            int slot = y * width + x;
            if (parent[slot] >= 0 || occupied[slot]) continue;
            if (game->map[y][x] == ROCK || game->map[y][x] == GATE) continue;
            parent[slot] = current;
            turns[slot] = turn;
            queue[end++] = slot;
        }
    }
    assert(parent[goal] >= 0 && goal != root);
    int count = 0;
    for (int cell = goal; cell != root; cell = parent[cell]) route[count++] = turns[cell];
    while (count > 1) assert(GameStep(game, route[--count]) == STEP_MOVED);
    assert(GameStep(game, route[0]) == STEP_STAGE);
}

static Cell Along(Spawn spawn, int steps)
{
    const Cell offsets[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    Cell delta = offsets[spawn.direction];
    return (Cell){spawn.head.x + steps * delta.x, spawn.head.y + steps * delta.y};
}

static void PutPlayer(Game *game, Spawn spawn)
{
    game->first = 0;
    game->direction = spawn.direction;
    for (int i = 0; i < START_LENGTH; ++i) game->body[i] = Along(spawn, -i);
}

static void CheckPlayerSpawn(const Game *game)
{
    for (int i = 1 - START_LENGTH; i <= 2; ++i) {
        Cell cell = Along(game->spawn, i);
        assert(cell.x >= 0 && cell.x < game->width && cell.y >= 0 && cell.y < game->height);
        Tile tile = game->map[cell.y][cell.x];
        assert(tile == FLOOR || (i > 0 && (tile == CARGO || GameTileBooster(tile) != BOOST_NONE)));
        if (i <= 0) assert(GameSameCell(GameSegment(game, -i), cell));
    }
}

/* Count teleport moves and ignore debris for a conservative lower bound on the finish route. */
static int ChaseRouteDistance(const Game *game, Cell start, Cell target)
{
    int steps[CHASE_WIDTH * CHASE_HEIGHT];
    Cell queue[CHASE_WIDTH * CHASE_HEIGHT];
    for (int i = 0; i < CHASE_WIDTH * CHASE_HEIGHT; ++i) steps[i] = -1;
    queue[0] = start;
    steps[start.y * CHASE_WIDTH + start.x] = 0;
    int end = 1;
    for (int i = 0; i < end; ++i) {
        Cell cell = queue[i];
        int distance = steps[cell.y * CHASE_WIDTH + cell.x];
        if (GameSameCell(cell, target)) return distance;
        for (Direction direction = NORTH; direction <= WEST; ++direction) {
            Cell next = Along((Spawn){cell, direction}, 1);
            if (next.x < 0 || next.x >= CHASE_WIDTH || next.y < 0 || next.y >= CHASE_HEIGHT) continue;
            if (game->gates_open) {
                if (GameSameCell(next, game->gates[0])) next = game->gates[1];
                else if (GameSameCell(next, game->gates[1])) next = game->gates[0];
            }
            int slot = next.y * CHASE_WIDTH + next.x;
            if (steps[slot] >= 0) continue;
            steps[slot] = distance + 1;
            queue[end++] = next;
        }
    }
    return -1;
}

/* Advance through the real stage transitions and check that they reuse the original buffers. */
static void PlayToChase(Game *game, unsigned headings[CAMPAIGN_STAGES])
{
    Tile **map = game->map;
    int width = game->width, height = game->height;
    int cargo = 0;
    float pace = 1.0f;
    for (int stage = 1; stage < CAMPAIGN_STAGES; ++stage) {
        assert(game->stage == stage && game->cleared_cargo == cargo);
        int expected_width = stage >= FROST_STAGE && width < SOLO_MIN_WIDTH ? SOLO_MIN_WIDTH : width;
        int expected_height = stage >= FROST_STAGE && height < SOLO_MIN_HEIGHT ? SOLO_MIN_HEIGHT : height;
        assert(game->width == expected_width && game->height == expected_height);
        assert(game->exit.x == -1 && game->goal == stage + 5);
        assert(GameHasBoss(game, BOSS_FROST) == (stage == FROST_STAGE));
        assert(GameHasBoss(game, BOSS_IRON) == (stage == MAGMA_STAGE));
        if (stage >= FROST_STAGE) {
            int index = stage == FROST_STAGE ? BOSS_FROST : BOSS_IRON;
            const Boss *boss = &game->bosses[index];
            assert(GameDistance(game->spawn.head, boss->spawn.head) >= 10 && game->gates_open);
            for (int j = 0; j < BOSS_LENGTH; ++j) {
                Cell part = boss->body[j];
                assert(part.x >= 0 && part.x < game->width && part.y >= 0 && part.y < game->height);
                assert(game->map[part.y][part.x] == FLOOR);
            }
            game->chase_delay = 20;
        }
        if (headings) headings[stage - 1] |= 1u << game->direction;
        CheckPlayerSpawn(game);
        assert(GameInterval(game) < pace);
        pace = GameInterval(game);
        if (stage == 1) assert(game->rocks == 0 && !game->gates_open);
        Cell pickup = Along(game->spawn, 1);
        PutCargo(game, pickup.x, pickup.y, CARGO);
        assert(GameStep(game, game->spawn.direction) == STEP_ATE && game->exit.x == -1);
        pickup = Along(game->spawn, 2);
        PutCargo(game, pickup.x, pickup.y, CARGO);
        /* Supply the earlier growth so the layout test can focus on the final route. */
        Cell tail = GameSegment(game, game->length - 1);
        for (int part = game->length; part < game->goal - 1; ++part) {
            game->body[(game->first + part) % (game->width * game->height)] = tail;
        }
        game->length = game->goal - 1;
        game->delivered = game->goal - START_LENGTH - 1;
        game->lives = 0;
        assert(GameStep(game, game->spawn.direction) == STEP_EXIT_OPEN);
        assert(game->stage == stage && !game->ended && game->food_count == 0);
        assert(game->map[game->exit.y][game->exit.x] == EXIT_DOOR);
        cargo += game->goal - START_LENGTH;
        CrossExit(game);
        assert(game->map == map && game->stage == stage + 1 && game->lives > 0);
    }
    assert(game->stage == CAMPAIGN_STAGES && game->cleared_cargo == CAMPAIGN_CARGO);
    assert(game->width == CHASE_WIDTH && game->height == CHASE_HEIGHT);
    if (headings) headings[CAMPAIGN_STAGES - 1] |= 1u << game->direction;
    int cargo_distance = GameDistance(game->food[0], game->spawn.head);
    assert(cargo_distance >= 2 && cargo_distance <= 6);
    assert(game->food_count == MAX_FOOD && game->goal == CHASE_TARGET_LENGTH);
    assert(game->gates_open && ChaseRouteDistance(game, game->spawn.head, game->exit) >= CHASE_MIN_ROUTE);
    assert(GameDistance(game->gates[0], game->gates[1]) >= 9);
    assert(game->map[game->exit.y][game->exit.x] == LOCKED_EXIT && !GameExitOpen(game));
    CheckPlayerSpawn(game);
    for (int i = 0; i < BOSS_COUNT; ++i) {
        const Boss *boss = &game->bosses[i];
        assert(GameDistance(game->spawn.head, boss->spawn.head) >= 10);
        assert(GameDistance(game->exit, boss->spawn.head) >= 7);
        for (int j = 1 - BOSS_LENGTH; j <= 1; ++j) {
            Cell cell = Along(boss->spawn, j);
            assert(game->map[cell.y][cell.x] == FLOOR);
            if (j <= 0) assert(GameSameCell(boss->body[-j], cell));
        }
    }
    assert(GameDistance(game->bosses[0].spawn.head, game->bosses[1].spawn.head) >= 8);
    int fast = 0, slow = 0;
    for (int y = 0; y < CHASE_HEIGHT; ++y) {
        assert(game->map[y] == game->tiles + y * CHASE_WIDTH);
        for (int x = 0; x < CHASE_WIDTH; ++x) {
            Tile tile = game->map[y][x];
            fast += tile == FAST_ZONE;
            slow += tile == SLOW_ZONE;
        }
    }
    assert(game->rocks == 26 && fast == 6 && slow == 6 && game->pulse_charges > 0);
}

/* Vary board shape, seed and body rule while checking which parts of each layout can change. */
/* [Self-authored] These campaigns exercise the five stages, randomized starts, and protected launch lanes. */
static void TestCampaign(void)
{
    Game game = {0};
    unsigned headings[CAMPAIGN_STAGES] = {0};
    Cell first_exit = {-1, -1}, first_gate = {-1, -1};
    Spawn first_bosses[BOSS_COUNT] = {0};
    bool exit_changed = false, gate_changed = false, bosses_changed[BOSS_COUNT] = {0};
    const int shapes[][2] = {{5, 5}, {5, 36}, {36, 5}, {16, 12}, {36, 36}};
    for (unsigned seed = 0; seed < 16; ++seed) {
        srand(seed);
        for (size_t i = 0; i < sizeof shapes / sizeof shapes[0]; ++i) {
            BodyRule rule = seed % 2 == 0 ? RULE_CLASSIC : RULE_OVERLAP;
            assert(GameStartCampaign(&game, shapes[i][0], shapes[i][1], PILOT_COIL, rule));
            PlayToChase(&game, headings);
            if (first_exit.x < 0) {
                first_exit = game.exit;
                first_gate = game.gates[0];
                for (int boss = 0; boss < BOSS_COUNT; ++boss) first_bosses[boss] = game.bosses[boss].spawn;
            } else {
                exit_changed |= !GameSameCell(first_exit, game.exit);
                gate_changed |= !GameSameCell(first_gate, game.gates[0]);
                for (int boss = 0; boss < BOSS_COUNT; ++boss) {
                    bosses_changed[boss] |= !GameSameCell(first_bosses[boss].head, game.bosses[boss].spawn.head);
                }
            }
        }
    }
    for (int i = 0; i < CAMPAIGN_STAGES; ++i) assert(headings[i] == 15);
    assert(exit_changed && gate_changed && bosses_changed[0] && bosses_changed[1]);
    assert(GameStartCampaign(&game, 5, 5, PILOT_COIL, RULE_CLASSIC));
    game.spawn = (Spawn){{2, 2}, EAST};
    PutPlayer(&game, game.spawn);
    PutCargo(&game, 3, 2, CARGO);
    assert(GameStep(&game, EAST) == STEP_ATE);
    game.goal = 5;
    PutCargo(&game, 4, 2, CARGO);
    game.gates_open = true;
    game.gates[0] = (Cell){4, 1};
    game.gates[1] = (Cell){0, 0};
    game.map[1][4] = GATE;
    game.map[0][0] = GATE;
    game.map[3][4] = ROCK;
    assert(GameStep(&game, EAST) == STEP_EXIT_OPEN);
    assert(GameSameCell(game.exit, (Cell){4, 1}) && game.map[0][0] == FLOOR && !game.gates_open);
    assert(GameStep(&game, NORTH) == STEP_STAGE && game.stage == 2);
    GameDestroy(&game);
    puts("PASS: 80 campaigns, randomized starts, safe corridors, 30x20 terrain and 22-step minimum routes");
}

static Boss ChaseFixture(Spawn spawn)
{
    Boss boss = {.spawn = spawn, .direction = spawn.direction, .next = {-1, -1}};
    for (int i = 0; i < BOSS_LENGTH; ++i) {
        Cell part = Along(spawn, -i);
        assert(part.x >= 0 && part.x < CHASE_WIDTH && part.y >= 0 && part.y < CHASE_HEIGHT);
        boss.body[i] = part;
    }
    return boss;
}

/* Keep unrelated boss attacks out of movement and collision fixtures. */
static void HoldAttacks(Game *game)
{
    for (int i = 0; i < BOSS_COUNT; ++i) {
        game->attacks[i] = (BossAttack){.cooldown = 100};
        game->ultimates[i] = (Ultimate){.cooldown = 100};
    }
    game->meteor_count = 0;
}

static void TestChase(void)
{
    Game game = {0};
    assert(GameStartCampaign(&game, 5, 5, PILOT_COIL, RULE_CLASSIC));
    PlayToChase(&game, NULL);
    assert(!GameRematch(&game));
    HoldAttacks(&game);
    assert(GameStep(&game, game.spawn.direction) == STEP_MOVED);
    Cell warnings[BOSS_COUNT];
    for (int i = 0; i < BOSS_COUNT; ++i) {
        assert(GameSameCell(game.bosses[i].body[0], game.bosses[i].spawn.head));
        warnings[i] = game.bosses[i].next;
        assert(GameDistance(game.bosses[i].body[0], warnings[i]) == 1);
    }
    assert(!GameSameCell(warnings[0], warnings[1]));
    Boss before[BOSS_COUNT] = {game.bosses[BOSS_IRON], game.bosses[BOSS_FROST]};
    assert(GameStep(&game, game.spawn.direction) == STEP_MOVED);
    for (int i = 0; i < BOSS_COUNT; ++i) {
        assert(GameSameCell(game.bosses[i].body[0], warnings[i]));
        for (int j = 1; j < BOSS_LENGTH; ++j) {
            assert(GameSameCell(game.bosses[i].body[j], before[i].body[j - 1]));
        }
    }

    assert(GamePulse(&game) && game.chase_delay == 2);
    PutPlayer(&game, game.spawn);
    assert(GameStep(&game, game.spawn.direction) == STEP_MOVED && game.chase_delay == 1);
    assert(GameStep(&game, game.spawn.direction) == STEP_MOVED && game.chase_delay == 0);
    for (int i = 0; i < BOSS_COUNT; ++i) assert(GameSameCell(game.bosses[i].body[0], warnings[i]));

    for (int i = 0; i < CHASE_WIDTH * CHASE_HEIGHT; ++i) game.tiles[i] = FLOOR;
    game.bosses[0] = ChaseFixture((Spawn){{5, 2}, EAST});
    game.bosses[1] = ChaseFixture((Spawn){{20, 12}, WEST});
    game.gates[0] = (Cell){6, 7};
    game.gates[1] = (Cell){11, 3};
    game.map[7][6] = GATE;
    game.map[3][11] = GATE;
    PutPlayer(&game, (Spawn){{5, 7}, EAST});
    assert(GameStep(&game, EAST) == STEP_WARPED);
    assert(GameSameCell(GameSegment(&game, 0), game.gates[1]));
    game.map[3][12] = FAST_ZONE;
    game.map[3][13] = SLOW_ZONE;
    game.pulse_left = 0;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    for (int i = 0; i < BOSS_COUNT; ++i) assert(game.bosses[i].next.x == -1);
    assert(GamePaceTile(&game) == FAST_ZONE && GameInterval(&game) < 0.32f);
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(GamePaceTile(&game) == SLOW_ZONE && GameInterval(&game) > 0.32f);

    Step lost;
    do {
        PutPlayer(&game, (Spawn){{CHASE_WIDTH - 1, CHASE_HEIGHT - 2}, EAST});
        lost = GameStep(&game, EAST);
    } while (lost == STEP_RESCUED);
    assert(lost == STEP_LOST && game.ended && GameStep(&game, EAST) == STEP_LOST);
    assert(!GameRematch(&game));
    GameRetryStage(&game);
    assert(!game.ended && game.stage == CAMPAIGN_STAGES && game.cleared_cargo == CAMPAIGN_CARGO);
    assert(game.lives == 2 && game.pulse_charges == 1);
    assert(game.delivered == 0 && !GameExitOpen(&game));

    unsigned turns = 0;
    bool direct = false, intercept = false;
    HoldAttacks(&game);
    for (int i = 0; i < CHASE_WIDTH * CHASE_HEIGHT; ++i) game.tiles[i] = FLOOR;
    for (unsigned seed = 0; seed < 48; ++seed) {
        srand(seed);
        PutPlayer(&game, (Spawn){{6, 6}, EAST});
        game.bosses[0] = ChaseFixture((Spawn){{4, 5}, SOUTH});
        game.bosses[1] = ChaseFixture((Spawn){{20, 12}, WEST});
        assert(GameStep(&game, EAST) == STEP_MOVED && game.bosses[0].next.x >= 0);
        turns |= 1u << game.bosses[0].next_direction;
        direct |= !game.bosses[0].intercepting;
        intercept |= game.bosses[0].intercepting;
    }
    assert((turns & (turns - 1)) != 0 && direct && intercept);

    PutPlayer(&game, (Spawn){{6, 9}, EAST});
    game.bosses[0] = ChaseFixture((Spawn){{8, 7}, EAST});
    game.bosses[1] = ChaseFixture((Spawn){{9, 6}, SOUTH});
    game.map[6][8] = ROCK;
    game.map[8][8] = ROCK;
    game.map[6][10] = ROCK;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    Cell contested = {9, 7};
    assert(GameSameCell(game.bosses[0].next, contested) != GameSameCell(game.bosses[1].next, contested));

    game.exit = (Cell){CHASE_WIDTH - 1, 0};
    PutPlayer(&game, (Spawn){{CHASE_WIDTH - 2, 0}, EAST});
    game.map[0][CHASE_WIDTH - 1] = EXIT_DOOR;
    assert(GameStep(&game, EAST) == STEP_WON && game.ended);
    assert(GameSameCell(GameSegment(&game, 0), game.exit) && GameStep(&game, EAST) == STEP_WON);
    Tile **map = game.map;
    Cell old_exit = game.exit;
    assert(GameRematch(&game));
    assert(game.stage == CAMPAIGN_STAGES && game.cleared_cargo == CAMPAIGN_CARGO && game.map == map);
    assert(!game.ended && !GameSameCell(game.exit, old_exit));
    assert(ChaseRouteDistance(&game, game.spawn.head, game.exit) >= CHASE_MIN_ROUTE);
    assert(game.delivered == 0 && game.length == START_LENGTH && !GameExitOpen(&game));
    assert(game.chase_cargo_regions == 0);
    GameDestroy(&game);
    puts("PASS: two pursuers, collisions, brake, warp, escape, retry and a fresh Stage 5 rematch");
}

static void TestBossBodyCollisions(void)
{
    Game game = {0};
    assert(GameStartCampaign(&game, 8, 7, PILOT_GLINT, RULE_CLASSIC));
    PlayToChase(&game, NULL);
    const BodyRule rules[] = {RULE_CLASSIC, RULE_OVERLAP};
    for (size_t rule = 0; rule < sizeof rules / sizeof rules[0]; ++rule) {
        for (int index = 0; index < BOSS_COUNT; ++index) {
            for (int segment = 0; segment <= BOSS_LENGTH; ++segment) {
                GameRetryStage(&game);
                game.body_rule = rules[rule];
                for (int i = 0; i < CHASE_WIDTH * CHASE_HEIGHT; ++i) game.tiles[i] = FLOOR;
                game.bosses[BOSS_IRON] = ChaseFixture((Spawn){{14, 7}, EAST});
                game.bosses[BOSS_FROST] = ChaseFixture((Spawn){{17, 12}, WEST});
                Boss *boss = &game.bosses[index];
                boss->next = Along(boss->spawn, 1);
                Cell target = segment < BOSS_LENGTH ? boss->body[segment] : boss->next;
                int shields = game.lives;
                PutPlayer(&game, (Spawn){{target.x, target.y + 1}, NORTH});
                assert(GamePulse(&game) && shields > 0);
                assert(GameStep(&game, NORTH) == STEP_LOST && game.ended);
                assert(game.last_impact == IMPACT_BOSS && GameSameCell(game.impact, target));
                assert(game.lives == shields && GameStep(&game, NORTH) == STEP_LOST);
            }
        }
    }
    GameDestroy(&game);
    puts("PASS: both six-segment Vipers and their committed moves are lethal in both body modes");
}

/* Replay trapped layouts to check the announced retreat and the resulting body positions. */
/* [Use of AI] The fixtures replay the traps that motivated the later boss escape fix. */
static void TestBossEscape(void)
{
    Game game = {0};
    const struct {
        int stage, index;
        Direction facing;
        Cell body[BOSS_LENGTH], blocked[2];
        Tile blockers[2];
    } cases[] = {
        {FROST_STAGE, BOSS_FROST, WEST, {{9, 9}, {10, 9}, {10, 10}, {9, 10}, {8, 10}, {8, 9}},
         {{9, 8}, {0, 0}}, {GATE, FLOOR}},
        {MAGMA_STAGE, BOSS_IRON, NORTH, {{4, 8}, {4, 9}, {3, 9}, {3, 8}, {3, 7}, {3, 6}},
         {{4, 7}, {5, 8}}, {ROCK, ROCK}},
        {CAMPAIGN_STAGES, BOSS_IRON, EAST, {{5, 9}, {4, 9}, {4, 10}, {5, 10}, {5, 11}, {5, 12}},
         {{5, 8}, {6, 9}}, {ROCK, ROCK}}
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        assert(GameStartCampaign(&game, 16, 12, PILOT_COIL, RULE_CLASSIC));
        game.stage = cases[i].stage;
        game.ended = true;
        GameRetryStage(&game);
        HoldAttacks(&game);
        for (int j = 0; j < game.width * game.height; ++j) game.tiles[j] = FLOOR;
        if (game.stage == CAMPAIGN_STAGES) {
            game.bosses[BOSS_FROST] = ChaseFixture((Spawn){{24, 14}, WEST});
        }
        int index = cases[i].index;
        Boss *boss = &game.bosses[index];
        boss->direction = cases[i].facing;
        boss->cadence = 0;
        for (int j = 0; j < BOSS_LENGTH; ++j) boss->body[j] = cases[i].body[j];
        for (int j = 0; j < 2; ++j) {
            Cell cell = cases[i].blocked[j];
            game.map[cell.y][cell.x] = cases[i].blockers[j];
        }
        game.chase_delay = 0;
        PutPlayer(&game, (Spawn){{8, 2}, EAST});
        assert(GameStep(&game, EAST) == STEP_MOVED && boss->next.x >= 0);
        Cell warned = boss->next;
        bool retreat = game.stage != FROST_STAGE;
        assert(boss->turning_back == retreat);
        if (retreat) {
            assert(GameDistance(warned, cases[i].body[BOSS_LENGTH - 1]) == 1);
        } else {
            assert(GameSameCell(warned, cases[i].body[BOSS_LENGTH - 1]));
        }
        assert(GameStep(&game, EAST) == STEP_MOVED && GameSameCell(boss->body[0], warned));
        for (int j = 1; j < BOSS_LENGTH; ++j) {
            int previous = retreat ? BOSS_LENGTH - j : j - 1;
            assert(GameSameCell(boss->body[j], cases[i].body[previous]));
        }
    }

    assert(GameStartCampaign(&game, 16, 12, PILOT_COIL, RULE_CLASSIC));
    game.stage = MAGMA_STAGE;
    game.ended = true;
    GameRetryStage(&game);
    HoldAttacks(&game);
    for (int i = 0; i < game.width * game.height; ++i) game.tiles[i] = FLOOR;
    game.bosses[BOSS_IRON] = ChaseFixture((Spawn){{8, 8}, EAST});
    game.chase_delay = 0;
    game.map[7][9] = game.map[9][9] = game.map[8][10] = game.map[9][8] = ROCK;
    PutPlayer(&game, (Spawn){{13, 7}, SOUTH});
    assert(GameStep(&game, SOUTH) == STEP_MOVED);
    assert(GameSameCell(game.bosses[BOSS_IRON].next, (Cell){8, 7}));
    GameDestroy(&game);
    puts("PASS: Vipers avoid a dead end and escape all three reproduced body traps while keeping six cells");
}

static void TestChaseLengthGoal(void)
{
    Game game = {0};
    assert(GameStartCampaign(&game, 5, 5, PILOT_COIL, RULE_CLASSIC));
    PlayToChase(&game, NULL);
    HoldAttacks(&game);
    for (int i = 0; i < CHASE_WIDTH * CHASE_HEIGHT; ++i) game.tiles[i] = FLOOR;
    game.exit = (Cell){5, 10};
    game.map[10][5] = LOCKED_EXIT;
    PutCargo(&game, 6, 10, CARGO);
    game.chase_delay = 100;
    game.bosses[BOSS_IRON] = ChaseFixture((Spawn){{19, 5}, EAST});
    game.bosses[BOSS_FROST] = ChaseFixture((Spawn){{21, 15}, WEST});
    PutPlayer(&game, (Spawn){{4, 10}, EAST});
    assert(GameStep(&game, EAST) == STEP_MOVED && !game.ended && !GameExitOpen(&game));

    const int lengths[] = {4, 5, 3, 4, 5, 6, 7};
    const int pickup_count = sizeof lengths / sizeof lengths[0];
    for (int pickup = 0; pickup < pickup_count; ++pickup) {
        Tile tile = pickup == 2 ? CHARGED_SHRINK : CARGO;
        PutCargo(&game, 6 + pickup, 10, tile);
        Step step = GameStep(&game, EAST);
        assert(game.delivered == pickup + 1 && game.length == lengths[pickup]);
        assert(step == (pickup == pickup_count - 1 ? STEP_EXIT_OPEN : STEP_ATE));
        assert(GameExitOpen(&game) == (pickup == pickup_count - 1));
    }
    assert(game.food_count == 0 && game.cleared_cargo == CAMPAIGN_CARGO);
    PutPlayer(&game, (Spawn){{CHASE_WIDTH - 1, 10}, EAST});
    assert(GameStep(&game, EAST) == STEP_RESCUED && GameExitOpen(&game));
    assert(game.length == START_LENGTH && game.delivered == pickup_count);
    PutPlayer(&game, (Spawn){{4, 10}, EAST});
    assert(GameStep(&game, EAST) == STEP_WON && GameRematch(&game));
    assert(!GameExitOpen(&game) && game.length == START_LENGTH && game.delivered == 0);
    GameDestroy(&game);
    puts("PASS: chase hatch stays locked until seven segments, including trimming, rescue and rematch");
}

static void TestEarlyLengthGoal(void)
{
    Game game = {0};
    assert(GameStartCampaign(&game, 16, 8, PILOT_COIL, RULE_CLASSIC));
    PutPlayer(&game, (Spawn){{4, 4}, EAST});
    const int lengths[] = {4, 5, 3, 4, 5, 6};
    for (int i = 0; i < 6; ++i) {
        PutCargo(&game, 5 + i, 4, i == 2 ? CHARGED_SHRINK : CARGO);
        assert(GameStep(&game, EAST) == (i == 5 ? STEP_EXIT_OPEN : STEP_ATE));
        assert(game.length == lengths[i] && GameExitOpen(&game) == (i == 5));
    }
    assert(game.delivered == 6);
    CrossExit(&game);
    assert(game.stage == 2 && game.goal == 7 && game.cleared_cargo == 6);
    GameDestroy(&game);
    puts("PASS: early stages check actual length after a trimming pickup and keep delivery totals");
}

/* Retry with fixed seeds to check spacing and quadrant preference across fresh layouts. */
/* [Use of AI] The cases check the later pickup spacing and quadrant rules. */
static void TestChaseCargoSpacing(void)
{
    Game game = {0};
    assert(GameStartCampaign(&game, 16, 12, PILOT_COIL, RULE_CLASSIC));
    PlayToChase(&game, NULL);
    for (unsigned seed = 0; seed < 48; ++seed) {
        srand(seed);
        game.ended = true;
        GameRetryStage(&game);
        HoldAttacks(&game);
        game.chase_delay = 8;
        assert(game.food_count == MAX_FOOD);
        for (int i = 0; i < game.food_count; ++i) {
            for (int j = 0; j < i; ++j) {
                assert(ChaseRouteDistance(&game, game.food[j], game.food[i]) >= 10);
            }
        }
        unsigned visited = 0;
        for (int i = 0; i < 2; ++i) {
            int slot = 0;
            while (game.map[game.food[slot].y][game.food[slot].x] != CARGO) ++slot;
            Cell pickup = game.food[slot];
            Direction facing = pickup.x >= game.length ? EAST : WEST;
            Spawn approach = {Along((Spawn){pickup, facing}, -1), facing};
            PutPlayer(&game, approach);
            for (int part = START_LENGTH; part < game.length; ++part) {
                game.body[part] = Along(approach, -part);
            }
            assert(GameStep(&game, facing) == STEP_ATE);
            unsigned region = (pickup.x >= CHASE_WIDTH / 2) + 2u * (pickup.y >= CHASE_HEIGHT / 2);
            visited |= 1u << region;
            assert(game.chase_cargo_regions == visited && game.food_count == MAX_FOOD);
            Cell replacement = game.food[game.food_count - 1];
            assert(ChaseRouteDistance(&game, pickup, replacement) >= 10);
            for (int j = 0; j < game.food_count - 1; ++j) {
                assert(ChaseRouteDistance(&game, game.food[j], replacement) >= 10);
            }
        }
        Tile pending[MAX_FOOD];
        for (int j = 0; j < game.food_count; ++j) pending[j] = game.map[game.food[j].y][game.food[j].x];
        PutPlayer(&game, (Spawn){{CHASE_WIDTH - 1, 10}, EAST});
        assert(GameStep(&game, EAST) == STEP_RESCUED);
        assert(game.food_count == MAX_FOOD);
        for (int j = 0; j < game.food_count; ++j) {
            assert(game.map[game.food[j].y][game.food[j].x] == pending[j]);
            assert(ChaseRouteDistance(&game, game.spawn.head, game.food[j]) >= 10);
        }
        assert(game.chase_cargo_regions == visited);
    }
    GameDestroy(&game);
    puts("PASS: 48 layouts keep four chase pickups spaced and preserve every type on shield rescue");
}

static void TestCampaignFood(void)
{
    Game game = {0};
    int special_count = 0;
    double expected_specials = 0.0;
    const double ordinary_chance = 1.0 - BOOSTER_SPAWN_PERCENT / 100.0;
    bool found[4] = {false};
    for (unsigned seed = 0; seed < 128; ++seed) {
        srand(seed);
        int width = seed % 2 == 0 ? 5 : 16;
        assert(GameStartCampaign(&game, width, width, PILOT_COIL, RULE_CLASSIC));
        for (int stage = 1; stage <= CAMPAIGN_STAGES; ++stage) {
            if (stage > 1) {
                game.stage = stage;
                game.ended = true;
                GameRetryStage(&game);
            }
            int area = game.width * game.height;
            int expected = area < 80 ? 2 : area < 300 ? 3 : MAX_FOOD;
            assert(game.food_count == expected);
            int specials = 0, pickups = 0;
            for (int i = 0; i < area; ++i) {
                Booster booster = GameTileBooster(game.tiles[i]);
                pickups += game.tiles[i] == CARGO || booster != BOOST_NONE;
                if (booster != BOOST_NONE) {
                    found[booster] = true;
                    ++specials;
                }
            }
            assert(pickups == expected && specials <= 1);
            /* Each opening board can contain at most one special pickup. */
            expected_specials += 1.0 - pow(ordinary_chance, pickups);
            special_count += specials;
        }
    }
    assert(fabs(special_count - expected_specials) < expected_specials * 0.20);
    assert(found[BOOST_SPEED] && found[BOOST_SHRINK] && found[BOOST_LIFE]);
    GameDestroy(&game);
    puts("PASS: multiple pickups on every stage, all three rare boosters, at most one special at a time");
}

/* Clear the generated board so each attack test can place its own player, bosses and hazards. */
static void PrepareAttackFixture(Game *game, Spawn iron, Spawn frost)
{
    for (int i = 0; i < CHASE_WIDTH * CHASE_HEIGHT; ++i) game->tiles[i] = FLOOR;
    game->spawn = (Spawn){{2, 2}, EAST};
    game->bosses[BOSS_IRON] = ChaseFixture(iron);
    game->bosses[BOSS_IRON].spawn = (Spawn){{5, 3}, EAST};
    game->bosses[BOSS_FROST] = ChaseFixture(frost);
    game->bosses[BOSS_FROST].spawn = (Spawn){{5, 4}, EAST};
    game->pulse_left = 0;
    game->chase_delay = 0;
    game->ultimate_spacing = 0;
    HoldAttacks(game);
}

static void TestSoloBosses(void)
{
    Game game = {0};
    for (int index = 0; index < BOSS_COUNT; ++index) {
        bool ice = index == BOSS_FROST;
        assert(GameStartCampaign(&game, 18, 12, PILOT_COIL, RULE_OVERLAP));
        game.stage = ice ? FROST_STAGE : MAGMA_STAGE;
        game.ended = true;
        GameRetryStage(&game);
        assert(GameHasBoss(&game, index) && !GameHasBoss(&game, 1 - index));
        assert(game.chase_delay == 2 && game.ultimates[index].cooldown > 16);
        for (int i = 0; i < game.width * game.height; ++i) game.tiles[i] = FLOOR;
        game.spawn = (Spawn){{2, 2}, EAST};
        game.chase_delay = 0;
        game.bosses[index] = ChaseFixture((Spawn){ice ? (Cell){13, 5} : (Cell){7, 7}, EAST});
        game.bosses[index].spawn = (Spawn){{7, 3}, EAST};
        game.attacks[index].cooldown = game.ultimates[index].cooldown = 0;
        PutPlayer(&game, (Spawn){ice ? (Cell){5, 8} : (Cell){9, 7}, EAST});
        float baseline = GameInterval(&game);
        assert(GameStep(&game, EAST) == STEP_MOVED);
        assert(game.attacks[index].windup == ATTACK_WINDUP && game.attacks[index].count > 0);
        assert(game.ultimates[index].windup > 0 && game.ultimates[1 - index].windup == 0);
        assert(game.attacks[1 - index].windup == 0 && game.bosses[1 - index].next.x == -1);
        if (!ice) {
            assert(game.meteor_count > 0 && game.meteor_count <= 2);
            assert(GameMeteorTile(&game, game.meteors[0]));
        }
        game.attacks[index].windup = game.ultimates[index].windup = 1;
        assert(GameStep(&game, NORTH) == STEP_MOVED);
        assert(game.attacks[index].life > 0 && game.ultimates[index].life == (ice ? 6 : 5));
        assert(fabsf(GameInterval(&game) - baseline * (ice ? 1.50f : 1.0f)) < 0.0001f);
        Cell tail = game.bosses[index].body[BOSS_LENGTH - 1];
        PutPlayer(&game, (Spawn){{tail.x, tail.y + 1}, NORTH});
        assert(GameStep(&game, NORTH) == STEP_LOST && game.last_impact == IMPACT_BOSS);
    }
    GameDestroy(&game);
    puts("PASS: the two solo stages run only their own boss, attacks, ultimate and lethal body");
}

static void TestBossAttacks(void)
{
    Game game = {0};
    assert(GameStartCampaign(&game, 8, 7, PILOT_COIL, RULE_OVERLAP));
    PlayToChase(&game, NULL);
    PrepareAttackFixture(&game, (Spawn){{8, 8}, EAST}, (Spawn){{24, 15}, WEST});
    game.attacks[BOSS_IRON].cooldown = 0;
    PutPlayer(&game, (Spawn){{11, 8}, EAST});
    assert(GameStep(&game, EAST) == STEP_MOVED);
    BossAttack *fire = &game.attacks[BOSS_IRON];
    assert(fire->windup == ATTACK_WINDUP && fire->life == 0 && fire->count == ATTACK_CELLS);
    assert(fire->direction == EAST && GameSameCell(fire->cells[4], (Cell){13, 8}));
    assert(GamePulse(&game));
    assert(GameStep(&game, NORTH) == STEP_MOVED && fire->windup == ATTACK_WINDUP);
    assert(GameStep(&game, NORTH) == STEP_MOVED && fire->windup == ATTACK_WINDUP);
    assert(GameStep(&game, NORTH) == STEP_MOVED && fire->windup == 1 && fire->life == 0);
    PutPlayer(&game, (Spawn){{13, 9}, NORTH});
    assert(GameStep(&game, NORTH) == STEP_RESCUED && game.last_impact == IMPACT_FIRE);

    PrepareAttackFixture(&game, (Spawn){{24, 5}, WEST}, (Spawn){{14, 15}, WEST});
    game.attacks[BOSS_FROST].cooldown = 0;
    PutPlayer(&game, (Spawn){{9, 10}, EAST});
    assert(GameStep(&game, EAST) == STEP_MOVED);
    BossAttack *ice = &game.attacks[BOSS_FROST];
    assert(ice->windup == ATTACK_WINDUP && ice->life == 0 && ice->count == 3);
    assert(GameSameCell(ice->cells[0], (Cell){13, 9}) && GameSameCell(ice->cells[2], (Cell){13, 11}));
    assert(GameStep(&game, EAST) == STEP_MOVED && ice->windup == 1);
    assert(GameStep(&game, EAST) == STEP_MOVED && ice->windup == 0 && ice->life == ICE_WALL_STEPS);
    assert(GameStep(&game, EAST) == STEP_RESCUED && game.last_impact == IMPACT_ICE);

    PrepareAttackFixture(&game, (Spawn){{24, 5}, WEST}, (Spawn){{24, 15}, WEST});
    *ice = (BossAttack){.cells = {{13, 10}}, .count = 1, .life = 1, .cooldown = 10};
    PutPlayer(&game, (Spawn){{12, 10}, EAST});
    assert(GameStep(&game, EAST) == STEP_MOVED && ice->life == 0 && game.map[10][13] == FLOOR);
    GameDestroy(&game);
    puts("PASS: two-step fire and ice warnings, brake delay, distinct impacts and ice expiration");
}

static void TestPilotIceWalls(void)
{
    Game game = {0};
    assert(GameStartCampaign(&game, 8, 7, PILOT_AEGIS, RULE_CLASSIC));
    PlayToChase(&game, NULL);
    PrepareAttackFixture(&game, (Spawn){{22, 3}, WEST}, (Spawn){{24, 15}, WEST});
    PutPlayer(&game, (Spawn){{7, 10}, EAST});
    const Cell front = {8, 10};
    const Cell adjacent = {8, 11};
    BossAttack *wall = &game.attacks[BOSS_FROST];
    *wall = (BossAttack){.cells = {front, adjacent}, .count = 2, .life = 5, .cooldown = 12};
    game.pulse_charges = 1;
    assert(GamePulse(&game) && GameStep(&game, EAST) == STEP_MOVED);
    assert(game.wall_action == WALL_BROKEN && game.recoil_left > 0);
    assert(wall->count == 1 && GameSameCell(wall->cells[0], adjacent));

    game.pilot = PILOT_GLINT;
    game.pulse_charges = 1;
    PutPlayer(&game, (Spawn){{7, 10}, EAST});
    *wall = (BossAttack){.cells = {front, adjacent}, .count = 2, .life = 5, .cooldown = 12};
    assert(GamePulse(&game) && GameStep(&game, EAST) == STEP_MOVED);
    assert(game.wall_action == WALL_PHASED && wall->count == 2 && game.pulse_left > 0);
    GameDestroy(&game);
    puts("PASS: Stonebreaker removes only the impacted ice tile and Solar Flash leaves ice walls intact");
}

/* Start with overlapping cooldowns and check that new windups stay spaced apart. */
/* [Use of AI] These checks cover the later Ice Age, Meteor Volcano, and staggered warnings. */
static void TestUltimates(void)
{
    Game game = {0};
    assert(GameStartCampaign(&game, 8, 7, PILOT_AEGIS, RULE_OVERLAP));
    PlayToChase(&game, NULL);
    assert(game.ultimates[BOSS_IRON].cooldown - game.ultimates[BOSS_FROST].cooldown == ULTIMATE_GAP_STEPS);
    PrepareAttackFixture(&game, (Spawn){{24, 1}, WEST}, (Spawn){{24, 18}, WEST});
    game.exit = (Cell){CHASE_WIDTH - 1, 11};
    game.map[11][CHASE_WIDTH - 1] = EXIT_DOOR;
    game.map[10][25] = GATE;
    PutPlayer(&game, (Spawn){{7, 10}, EAST});
    Ultimate *ice = &game.ultimates[BOSS_FROST];
    Ultimate *magma = &game.ultimates[BOSS_IRON];
    ice->cooldown = 0;
    magma->cooldown = 2;
    float base = GameInterval(&game);
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(ice->windup == 3 && magma->windup == 0 && game.meteor_count == 0);
    for (int elapsed = 1; elapsed < ULTIMATE_GAP_STEPS; ++elapsed) {
        assert(GameStep(&game, EAST) == STEP_MOVED && magma->windup == 0);
        if (elapsed == 3) {
            assert(ice->life == ICE_AGE_STEPS && fabsf(GameInterval(&game) - base * 1.50f) < 0.0001f);
        }
    }
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(ice->windup == 0 && magma->windup == 4 && game.meteor_count == METEOR_COUNT);
    assert(!GameMeteorTile(&game, game.exit) && !GameMeteorTile(&game, (Cell){25, 10}));
    for (int i = 0; i < game.meteor_count; ++i) {
        assert(GameMeteorTile(&game, game.meteors[i]));
        for (int j = 0; j < i; ++j) assert(GameDistance(game.meteors[i], game.meteors[j]) >= 6);
    }
    for (int i = 0; i < 3; ++i) assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(magma->windup == 1 && magma->life == 0);
    Cell target = game.meteors[0];
    Spawn approach = target.y >= 3 ? (Spawn){{target.x, target.y - 1}, SOUTH} :
                                    (Spawn){{target.x, target.y + 1}, NORTH};
    PutPlayer(&game, approach);
    int shields = game.lives;
    assert(GamePulse(&game));
    assert(GameStep(&game, approach.direction) == STEP_RESCUED && game.last_impact == IMPACT_FIRE);
    assert(game.lives == shields - 1 && game.recoil_left == 0);
    assert(game.meteor_count == 0 && ice->life == 0 && game.ultimate_spacing == 0);

    PrepareAttackFixture(&game, (Spawn){{24, 1}, WEST}, (Spawn){{24, 18}, WEST});
    PutPlayer(&game, (Spawn){{7, 10}, EAST});
    ice->cooldown = magma->cooldown = 0;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(magma->windup == 4 && ice->windup == 0 && game.ultimate_spacing == ULTIMATE_GAP_STEPS);
    GameDestroy(&game);
    puts("PASS: staggered Viper ultimates, Ice Age slowdown, separated meteors, and Stonebreaker magma vulnerability");
}

int main(void)
{
    TestLayouts();
    TestMovement();
    TestBoosters();
    TestProgress();
    TestGatePlacement();
    TestGateTraversal();
    TestCargoChain();
    TestPilots();
    TestPaceZones();
    TestBodyOverlap();
    TestPilotPassives();
    TestCampaign();
    TestEarlyLengthGoal();
    TestChase();
    TestBossBodyCollisions();
    TestBossEscape();
    TestChaseLengthGoal();
    TestChaseCargoSpacing();
    TestCampaignFood();
    TestSoloBosses();
    TestBossAttacks();
    TestPilotIceWalls();
    TestUltimates();
    return 0;
}
