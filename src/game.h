#ifndef SIGNAL_COIL_GAME_H
#define SIGNAL_COIL_GAME_H

#include <stdbool.h>

enum {
    MIN_EDGE = 5, MAX_EDGE = 36, START_LENGTH = 3,
    MAX_FOOD = 4, BOOSTER_SPAWN_PERCENT = 20,
    MAX_CHARGES = 3, CHAIN_TARGET = 3, CHAIN_WINDOW = 12,
    FROST_STAGE = 3, MAGMA_STAGE = 4, CAMPAIGN_STAGES = 5,
    BOSS_IRON = 0, BOSS_FROST = 1, BOSS_COUNT = 2, BOSS_LENGTH = 6,
    SOLO_MIN_WIDTH = 14, SOLO_MIN_HEIGHT = 10,
    CHASE_WIDTH = 30, CHASE_HEIGHT = 20, CHASE_MIN_ROUTE = 22, CHASE_TARGET_LENGTH = 7,
    CHASE_CARGO_MIN = 17, CHASE_CARGO_MAX = 25,
    ATTACK_CELLS = 5, ATTACK_WINDUP = 2, METEOR_COUNT = 3,
    ICE_WALL_STEPS = 8, ICE_AGE_STEPS = 11, MAGMA_STEPS = 6, ULTIMATE_GAP_STEPS = 6,
    TERRAIN_CHARGE_STEPS = 3
};

/* [Self-authored] Grid coordinates and heading are the foundation of the original game model. */
typedef struct { int x, y; } Cell;
typedef enum { NORTH, EAST, SOUTH, WEST } Direction;
typedef struct { Cell head; Direction direction; } Spawn;
typedef enum { PILOT_COIL, PILOT_GLINT, PILOT_AEGIS, PILOT_COUNT } Pilot;
typedef enum { RULE_OVERLAP, RULE_CLASSIC } BodyRule;
typedef enum {
    FLOOR, ROCK, CARGO, GATE, SLOW_ZONE, FAST_ZONE, EXIT_DOOR,
    CHARGED_SPEED, CHARGED_SHRINK, CHARGED_LIFE, LOCKED_EXIT
} Tile;
typedef enum { BOOST_NONE, BOOST_SPEED, BOOST_SHRINK, BOOST_LIFE } Booster;
typedef enum { IMPACT_NONE, IMPACT_WALL, IMPACT_ROCK, IMPACT_BODY, IMPACT_BOSS, IMPACT_FIRE, IMPACT_ICE } Impact;
typedef enum {
    STEP_MOVED, STEP_ATE, STEP_WARPED, STEP_GATE_BLOCKED, STEP_RESCUED, STEP_LOST, STEP_WON,
    STEP_EXIT_OPEN, STEP_STAGE
} Step;
typedef enum { WALL_NONE, WALL_PHASED, WALL_BROKEN } WallAction;

/* The preview gives the view both gate positions and whether the exit is blocked. */
/* [Self-authored] The expanded warp preview needs both endpoints and the exit heading. */
typedef struct { Cell entry, exit; Direction direction; bool blocked; } GateArrow;
typedef struct {
    Spawn spawn;
    /* The next cell is the warned move. A negative x means the boss will hold. */
    /* [Use of AI] The later Viper update tracks all six occupied cells and keeps the next move visible. */
    Cell body[BOSS_LENGTH], old_tail, next;
    Direction direction, next_direction;
    int cadence;
    bool moved, intercepting, turning_back;
} Boss;

typedef struct {
    Cell cells[ATTACK_CELLS];
    /* Windup counts down to activation. Life counts down after the attack is active. */
    int count, windup, life, cooldown;
    Direction direction;
} BossAttack;

typedef struct { int windup, life, cooldown; Cell source; } Ultimate;

/* A Game owns its five allocations and must start zero-initialized. */
typedef struct {
    int width, height;
    /* [Self-authored] The board and snake buffers belong to the game state and are sized for the layout. */
    Tile **map;
    Tile *tiles;
    Cell *body;
    Cell *search;
    bool *seen;
    /* First indexes the head in the ring buffer. Length counts the live segments. */
    int first, length;
    Direction direction;
    Pilot pilot;
    BodyRule body_rule;
    Cell food[MAX_FOOD], old_tail, impact, wall_cell;
    int food_count;
    Cell gates[2], warp_entry;
    Cell exit;
    Spawn spawn;
    Boss bosses[BOSS_COUNT];
    int delivered, goal, lives, sector, rocks, pulse_charges;
    int stage, cleared_cargo, chase_delay, ultimate_spacing;
    unsigned chase_cargo_regions;
    int chain_count, chain_left;
    int pilot_charge_sector;
    /* These effects run in seconds. Chain and boss countdowns use grid steps. */
    float speed_left, pulse_left, recoil_left;
    WallAction wall_action;
    Booster last_booster;
    Impact last_impact;
    bool ended, smooth_step;
    bool gates_open, chain_reward, passive_triggered;
    /* [Use of AI] Fire, ice and ultimate timing are part of the later boss updates. */
    BossAttack attacks[BOSS_COUNT];
    Ultimate ultimates[BOSS_COUNT];
    Cell meteors[METEOR_COUNT];
    int meteor_count;
    Tile terrain_last;
    int terrain_steps;
    unsigned terrain_rewards;
} Game;

/* GameStart is the standalone rules entry point. GameStartCampaign begins at Stage 1. */
/* [Self-authored] The original lifecycle exposes a start, a single grid step, and a cleanup operation. */
bool GameStart(Game *game, int width, int height, Pilot pilot, BodyRule body_rule);
bool GameStartCampaign(Game *game, int width, int height, Pilot pilot, BodyRule body_rule);
void GameRetryStage(Game *game);
bool GameRematch(Game *game);
void GameDestroy(Game *game);
Cell GameSegment(const Game *game, int index);
bool GameSameCell(Cell a, Cell b);
int GameDistance(Cell a, Cell b);
bool GameCanTurn(Direction current, Direction next);
bool GameGateAhead(const Game *game, Direction direction, GateArrow *arrow);
bool GameGatePreview(const Game *game, Direction first, Direction second, GateArrow *arrow);
bool GameExitOpen(const Game *game);
bool GameHasBoss(const Game *game, int index);
Step GameStep(Game *game, Direction direction);
Booster GameTileBooster(Tile tile);
Tile GamePaceTile(const Game *game);
/* The app converts elapsed time into grid steps using this interval in seconds. */
float GameInterval(const Game *game);
float GameAbilityDuration(Pilot pilot);
void GameAdvanceTimers(Game *game, float seconds);
bool GamePulse(Game *game);
bool GameMeteorTile(const Game *game, Cell cell);

#endif
