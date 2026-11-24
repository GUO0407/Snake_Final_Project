#include "game.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void CheckLayout(Game *game)
{
    int cargo = 0, rocks = 0;
    assert(game->map[game->food.y][game->food.x] == CARGO);
    for (int y = 0; y < game->height; ++y) {
        assert(game->map[y] == game->tiles + y * game->width);
        for (int x = 0; x < game->width; ++x) {
            if (game->map[y][x] == ROCK) {
                ++rocks;
                continue;
            }
            if (game->map[y][x] == CARGO) ++cargo;
            int exits = (x > 0 && game->map[y][x - 1] != ROCK) +
                        (x + 1 < game->width && game->map[y][x + 1] != ROCK) +
                        (y > 0 && game->map[y - 1][x] != ROCK) +
                        (y + 1 < game->height && game->map[y + 1][x] != ROCK);
            assert(exits >= 2);
        }
    }
    assert(cargo == 1 && rocks == game->rocks && rocks > 0);
    for (int i = 0; i < START_LENGTH; ++i) {
        Cell cell = GameSegment(game, i);
        assert(game->map[cell.y][cell.x] == FLOOR);
    }
    for (int x = 0; x < 5; ++x) assert(game->map[game->height / 2][x] != ROCK);
}

static void TestLayouts(void)
{
    Game game = {0};
    const int shapes[][2] = {{5, 5}, {5, 36}, {36, 5}, {11, 19}, {36, 36}};
    assert(!GameStart(&game, 4, 5));
    assert(!GameStart(&game, 36, 37));
    for (unsigned seed = 0; seed < 64; ++seed) {
        srand(seed);
        for (size_t i = 0; i < sizeof shapes / sizeof shapes[0]; ++i) {
            assert(GameStart(&game, shapes[i][0], shapes[i][1]));
            assert(game.width == shapes[i][0] && game.height == shapes[i][1]);
            CheckLayout(&game);
        }
    }
    Tile **map = game.map;
    assert(!GameStart(&game, 1, 1) && game.map == map);
    GameDestroy(&game);
    GameDestroy(&game);
    assert(game.map == NULL && game.body == NULL);
    puts("PASS: 320 seeded rectangular layouts, limits, restart and cleanup");
}

static void PutCargo(Game *game, int x, int y, Tile food)
{
    game->map[game->food.y][game->food.x] = FLOOR;
    game->food = (Cell){x, y};
    game->map[y][x] = food;
}

static void TestMovement(void)
{
    Game game = {0};
    assert(GameStart(&game, 5, 5));
    PutCargo(&game, 3, 2, CARGO);
    assert(GameStep(&game, WEST) == STEP_ATE);
    assert(game.length == 4 && game.delivered == 1);
    assert(GameSameCell(GameSegment(&game, 0), (Cell){3, 2}));
    assert(GameSameCell(GameSegment(&game, 3), (Cell){0, 2}));

    game.map[2][4] = FLOOR;
    assert(GameStep(&game, EAST) == STEP_MOVED);
    assert(GameStep(&game, EAST) == STEP_LOST && game.ended);

    assert(GameStart(&game, 6, 5));
    game.map[1][2] = ROCK;
    assert(GameStep(&game, NORTH) == STEP_LOST);

    assert(GameStart(&game, 6, 5));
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
    GameDestroy(&game);
    puts("PASS: growth, reverse rejection, wall, rock, vacating tail and self collision");
}

static void TestBoosters(void)
{
    Game game = {0};
    bool found[4] = {false};
    for (unsigned seed = 0; seed < 100; ++seed) {
        assert(GameStart(&game, 10, 8));
        game.goal = 24;
        game.delivered = 2;
        game.length = 5;
        game.body[3] = (Cell){0, 3};
        game.body[4] = (Cell){0, 2};
        PutCargo(&game, 3, 4, CHARGED);
        float base = GameInterval(&game);
        srand(seed);
        assert(GameStep(&game, EAST) == STEP_ATE);
        found[game.last_booster] = true;
        switch (game.last_booster) {
            case BOOST_SPEED:
                assert(game.length == 6 && game.speed_left == 5.0f);
                assert(GameInterval(&game) < base);
                GameAdvanceTimers(&game, 5.0f);
                assert(GameInterval(&game) == base);
                break;
            case BOOST_SHRINK:
                assert(game.length == START_LENGTH);
                break;
            case BOOST_LIFE: {
                assert(game.lives == 1);
                Cell food = game.food;
                game.map[3][3] = ROCK;
                assert(GameStep(&game, NORTH) == STEP_RESCUED);
                assert(game.lives == 0 && game.delivered == 3 && !game.ended);
                assert(GameSameCell(game.food, food));
                assert(game.length == START_LENGTH && game.direction == EAST);
                break;
            }
            case BOOST_NONE: assert(!"Charged cargo must grant a booster."); break;
        }
    }
    assert(found[BOOST_SPEED] && found[BOOST_SHRINK] && found[BOOST_LIFE]);
    GameDestroy(&game);
    puts("PASS: randomized speed, size reducer and extra life, including recovery");
}

static void TestProgress(void)
{
    Game game = {0};
    assert(GameStart(&game, 5, 5));
    assert(game.goal == 6);
    float base = GameInterval(&game);
    assert(GamePulse(&game) && !GamePulse(&game) && game.pulse_charges == 0);
    assert(GameInterval(&game) > base);
    GameAdvanceTimers(&game, 2.5f);
    assert(GameInterval(&game) == base && !GamePulse(&game));

    game.delivered = 1;
    PutCargo(&game, 3, 2, CARGO);
    assert(GameStep(&game, EAST) == STEP_ATE && game.sector == 2);
    assert(game.map[game.food.y][game.food.x] == CHARGED);
    game.delivered = 3;
    PutCargo(&game, 4, 2, CARGO);
    assert(GameStep(&game, EAST) == STEP_ATE && game.sector == 3);
    assert(game.pulse_charges == 1 && GameInterval(&game) < base);
    game.delivered = 5;
    PutCargo(&game, 4, 1, CHARGED);
    assert(GameStep(&game, NORTH) == STEP_WON && game.ended);
    assert(game.delivered == game.goal && game.food.x == -1);
    assert(!GamePulse(&game) && GameStep(&game, NORTH) == STEP_WON);
    GameDestroy(&game);
    puts("PASS: sector progression, pulse inventory, charged cadence and win state");
}

int main(void)
{
    TestLayouts();
    TestMovement();
    TestBoosters();
    TestProgress();
    return 0;
}
