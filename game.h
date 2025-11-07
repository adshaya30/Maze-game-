#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[34m"
#define RESET   "\x1b[0m"

#define N_FLOORS 3
#define ROWS 10
#define COLS 25
#define MAX_STAIRS 100
#define MAX_POLES 100
#define MAX_WALLS 100

struct Pos {
    int f, r, c;
};

struct Player {
    struct Pos pos;
    int last_dice_roll; // Store last dice roll for win message
    struct Pos prev_pos; // Track previous position for win logic
    char dir;
    int points;
    int turn_count;
    bool in_maze;
    int skipped_turns;
    int disoriented_turns;
    int disoriented_turns_prev;
    bool triggered;
    bool poisoned_just_ended;
};

struct Stair {
    struct Pos start, end;
    int current_dir;
};

struct Pole {
    int low, high;
    int r, c;
};

struct Wall {
    int f;
    int start_r, start_c, end_r, end_c;
};

// Function prototypes
void init_maze();
void read_seed();
void read_flag();
void read_stairs();
void read_poles();
void read_walls();
void init_consumable();
void init_bawana();
void init_players();
int roll_movement();
char roll_direction();
const char* dir_str(char d);
bool is_bawana(struct Pos p);
bool can_move_to(struct Pos current, char dir, struct Pos *next);
double pos_distance(struct Pos a, struct Pos b);
struct Pos find_stair(struct Pos p, int *dir_taken);
struct Pos find_pole(struct Pos p);
bool is_other_player(struct Pos p, int my_id);
void capture_other(struct Pos p, int my_id);
void reset_to_start(int id, bool reset_points);
int get_bawana_index(struct Pos p);
void apply_bawana(int id, struct Pos p, bool from_transport);
void random_bawana_place(int id);
void transport_to_bawana(int id);
bool detect_loop(struct Pos visited[], int v_count, struct Pos next);
bool try_move(int id, int steps);
void change_stairs_dir();
void play_turn(int id);
void game_logic();

#endif // GAME_H