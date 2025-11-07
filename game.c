#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <math.h>
#include "game.h"

// Global variables
struct Player players[3];
char *player_name_str[3] = {"A", "B", "C"};
bool maze[N_FLOORS][ROWS][COLS];
int consumable[N_FLOORS][ROWS][COLS];
int bonus[N_FLOORS][ROWS][COLS];
struct Pos flag;
struct Stair stairs[MAX_STAIRS];
int num_stairs = 0;
struct Pole poles[MAX_POLES];
int num_poles = 0;
struct Wall walls[MAX_WALLS];
int num_walls = 0;
struct Pos bawana_cells[12];
int bawana_types[12];
int round_count = 0;

void init_maze() {
  //all empty
    int f, r, c;
    for (f = 0; f < N_FLOORS; f++) 
      for (r = 0; r < ROWS; r++) 
         for (c = 0; c < COLS; c++) 
            maze[f][r][c] = false;
    // first floor :full 10x25 (1000ft)        
    for (r = 0; r < ROWS; r++) 
        for (c = 0; c < COLS; c++) 
           maze[0][r][c] = true;

      
    // second floor:Two 10x8 rectangles + 4x9 bridge (784 sq ft, 196 blocks)
    for (r = 0; r < ROWS; r++) 
        for (c = 0; c < 8; c++) 
            maze[1][r][c] = true;//Left rectangle 10x8
    for (r = 0; r < ROWS; r++) 
        for (c = 17; c < COLS; c++) 
            maze[1][r][c] = true;//Right rectangle 10x8

    for (r = 6; r < ROWS; r++) 
        for (c = 8; c < 17; c++) 
            maze[1][r][c] = true;//Bridge 4x9
    // third floor:10x9 above starting area (360 sq ft, 90 blocks)       
    for (r = 0; r < ROWS; r++) for (c = 8; c < 17; c++) maze[2][r][c] = true;

    // Bawana walls
    for (r = 6; r < 10; r++) maze[0][r][20] = false;
    for (c = 20; c < 25; c++) maze[0][6][c] = false;
}

void read_seed() {
    FILE *fp = fopen("seed.txt", "r");
    if (!fp) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: Could not open seed.txt\n");
            fclose(log_fp);
        }
        exit(1);
    }
    
    int seed;
    fscanf(fp, "%d", &seed);
    fclose(fp);
    srand(seed);
}

void read_flag() {
    FILE *fp = fopen("flag.txt", "r");
    if (!fp) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: Could not open flag.txt\n");
            fclose(log_fp);
        }
        exit(1);
    }
    fscanf(fp, "[%d, %d, %d]", &flag.f, &flag.r, &flag.c);
    fclose(fp);
       int flag_valid = 1;
     
     if (flag.f < 0 || flag.f >= N_FLOORS || flag.r < 0 || flag.r >= ROWS || flag.c < 0 || flag.c >= COLS) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: The flag is placed out of bounds at [%d, %d, %d]. Please choose a valid flag position in flag.txt.\n", flag.f, flag.r, flag.c);
            fclose(log_fp);
        }
        exit(1);
    }

        if (!maze[flag.f][flag.r][flag.c]) {
            int is_wall = 0;
            // Check if this cell was set to false by a wall from walls.txt
            for (int i = 0; i < num_walls; i++) {
                if (walls[i].f == flag.f) {
                    if (walls[i].start_r == walls[i].end_r && flag.r == walls[i].start_r && flag.c >= walls[i].start_c && flag.c <= walls[i].end_c) {
                        is_wall = 1;
                    } else if (walls[i].start_c == walls[i].end_c && flag.c == walls[i].start_c && flag.r >= walls[i].start_r && flag.r <= walls[i].end_r) {
                        is_wall = 1;
                    }
                }
            }
            FILE *log_fp = fopen("log.txt", "a");
            if (log_fp) {
                if (is_wall) {
                    fprintf(log_fp, "ERROR: The flag is placed on a blocked cell [%d, %d, %d]. Reason: wall (added by walls.txt).\n", flag.f, flag.r, flag.c);
                } else {
                    fprintf(log_fp, "ERROR: The flag is placed on a blocked cell [%d, %d, %d]. Reason: not game area (not walkable).\n", flag.f, flag.r, flag.c);
                }
                fclose(log_fp);
            }
            flag_valid = 0;
        }
    // Check if flag is in Bawana area
    if (flag.f == 0 && flag.r >= 7 && flag.r <= 9 && flag.c >= 21 && flag.c <= 24) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: The flag is placed in the Bawana area at [%d, %d, %d]. Please choose a different flag position in flag.txt.\n", flag.f, flag.r, flag.c);
            fclose(log_fp);
        }
        exit(1);
    }
    // Check if flag is in starting area
    if (flag.f == 0 && flag.r >= 6 && flag.r <= 9 && flag.c >= 8 && flag.c <= 16) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: The flag is placed in the starting area at [%d, %d, %d]. Please choose a different flag position in flag.txt.\n", flag.f, flag.r, flag.c);
            fclose(log_fp);
        }
        exit(1);
    }
    for (int i = 0; i < num_poles; i++) {
    // Pole works up to down, so if flag is on a pole cell (any floor between low and high, inclusive)
    if (flag.f >= poles[i].low && flag.f <= poles[i].high && flag.r == poles[i].r && flag.c == poles[i].c) {
            FILE *log_fp = fopen("log.txt", "a");
            if (log_fp) {
                fprintf(log_fp, "ERROR: The flag is placed on a pole cell at [%d, %d, %d]. Please choose a different flag position in flag.txt.\n", flag.f, flag.r, flag.c);
                fclose(log_fp);
            }
            exit(1);
        }
    }
  
    if (flag_valid) {
        // Success message, not an error, so keep as is or log if needed
    } else {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: Please choose a different flag position in flag.txt.\n");
            fclose(log_fp);
        }
        exit(1);
    }
    
}

void read_stairs() {
    FILE *fp = fopen("stairs.txt", "r");
    if (!fp) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: Could not open stairs.txt\n");
            fclose(log_fp);
        }
        exit(1);
    }

    char line[100];//to define maximum of number in stairs line 
    while (fgets(line, sizeof(line), fp))
     {
        sscanf(line, "[%d, %d, %d, %d, %d, %d]", &stairs[num_stairs].start.f, &stairs[num_stairs].start.r, &stairs[num_stairs].start.c,
               &stairs[num_stairs].end.f, &stairs[num_stairs].end.r, &stairs[num_stairs].end.c);
        stairs[num_stairs].current_dir = 1;
        if (stairs[num_stairs].end.f - stairs[num_stairs].start.f > 1) //to check howmany floors there 
         {
            for (int f = stairs[num_stairs].start.f + 1; f < stairs[num_stairs].end.f; f++)
             {
                maze[f][stairs[num_stairs].start.r][stairs[num_stairs].start.c] = false;//to clear the cell to movie stair endfloor
            }
        }
        num_stairs++;
    }
    fclose(fp);
}

void read_poles() {
    FILE *fp = fopen("poles.txt", "r");
    if (!fp) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: Could not open poles.txt\n");
            fclose(log_fp);
        }
        exit(1);
    }
     
    char line[100];
    while (fgets(line, sizeof(line), fp)) {
        int start, end, r, c;
        sscanf(line, "[%d, %d, %d, %d]", &start, &end, &r, &c);
        // Always define pole from dow (low) to up (high), but it works up to down
        if (end > start) {
            poles[num_poles].low = start;
            poles[num_poles].high = end;
            poles[num_poles].r = r;
            poles[num_poles].c = c;
            num_poles++;
        } else {
            FILE *log_fp = fopen("log.txt", "a");
            if (log_fp) {
                fprintf(log_fp, "ERROR: Invalid pole definition [%d, %d, %d, %d]. Poles must go upward (lower floor to higher floor). Skipping.\n", start, end, r, c);
                fclose(log_fp);
            }
        }
    }
    fclose(fp);
}

void read_walls() {
    FILE *fp = fopen("walls.txt", "r");
    if (!fp) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: Could not open walls.txt\n");
            fclose(log_fp);
        }
        exit(1);
    }
  
    char line[100];
    while (fgets(line, sizeof(line), fp)) {
        sscanf(line, "[%d, %d, %d, %d, %d]", &walls[num_walls].f, &walls[num_walls].start_r, &walls[num_walls].start_c,
               &walls[num_walls].end_r, &walls[num_walls].end_c);

        if (walls[num_walls].start_r == walls[num_walls].end_r)// horizontal wall
         {
            for (int c = walls[num_walls].start_c; c <= walls[num_walls].end_c; c++) 
            {
                maze[walls[num_walls].f][walls[num_walls].start_r][c] = false;//is not a walkable cell
            }
        } 
        else if (walls[num_walls].start_c == walls[num_walls].end_c)// vertical wall
         {
            for (int r = walls[num_walls].start_r; r <= walls[num_walls].end_r; r++) 
            {
                maze[walls[num_walls].f][r][walls[num_walls].start_c] = false;
            }
        }
        num_walls++;
    }
    fclose(fp);
}

void init_consumable() {
    int max_walkable_cells = N_FLOORS * ROWS * COLS;
    struct Pos *walkable_cells = (struct Pos *)malloc(max_walkable_cells * sizeof(struct Pos));
    if (!walkable_cells) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: Memory allocation failed for walkable_cells\n");
            fclose(log_fp);
        }
        exit(1);
    }
    int walkable_count = 0;
    for (int f = 0; f < N_FLOORS; f++) 
        for (int r = 0; r < ROWS; r++) 
            for (int c = 0; c < COLS; c++) 
                if (maze[f][r][c])
                    walkable_cells[walkable_count++] = (struct Pos){f, r, c};

    for (int i = walkable_count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        struct Pos tmp = walkable_cells[i];
        walkable_cells[i] = walkable_cells[j];
        walkable_cells[j] = tmp;
    }
    int cell_idx = 0;
    int zero_cells = (int)(walkable_count * 0.25);
    for (int i = 0; i < zero_cells; i++, cell_idx++) {
        struct Pos cell = walkable_cells[cell_idx];
        consumable[cell.f][cell.r][cell.c] = 0;
        bonus[cell.f][cell.r][cell.c] = 0;
    }
    int consumable_cells = (int)(walkable_count * 0.35);
    for (int i = 0; i < consumable_cells; i++, cell_idx++) {
        struct Pos cell = walkable_cells[cell_idx];
        consumable[cell.f][cell.r][cell.c] = 1 + rand() % 4;
        bonus[cell.f][cell.r][cell.c] = 0;
    }
    int bonus_low_cells = (int)(walkable_count * 0.25);
    for (int i = 0; i < bonus_low_cells; i++, cell_idx++) {
        struct Pos cell = walkable_cells[cell_idx];
        consumable[cell.f][cell.r][cell.c] = 0;
        bonus[cell.f][cell.r][cell.c] = 1 + rand() % 2;
    }
    int bonus_high_cells = (int)(walkable_count * 0.10);
    for (int i = 0; i < bonus_high_cells; i++, cell_idx++) {
        struct Pos cell = walkable_cells[cell_idx];
        consumable[cell.f][cell.r][cell.c] = 0;
        bonus[cell.f][cell.r][cell.c] = 3 + rand() % 3;
    }
    int mult_cells = (int)(walkable_count * 0.05);
    for (int i = 0; i < mult_cells; i++, cell_idx++) {
        struct Pos cell = walkable_cells[cell_idx];
        consumable[cell.f][cell.r][cell.c] = 0;
        bonus[cell.f][cell.r][cell.c] = - (2 + rand() % 2);
    }
    free(walkable_cells);
}

void init_bawana() {
    int idx = 0;
     //bawana cell allocation
    for (int r = 7; r < 10; r++) 
        for (int c = 21; c < 25; c++) 
            bawana_cells[idx++] = (struct Pos){0, r, c};//// bawana is ground floor  i used position floor 0
    int types[12] = {0,0,1,1,2,2,3,3,4,4,4,4};// To represent bawana types
    for (int i = 11; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = types[i];
        types[i] = types[j];
        types[j] = tmp;
    }
   for (int i = 0; i < 12; i++) 
    bawana_types[i] = types[i];
}

void init_players() {
    for (int i = 0; i < 3; i++) {
        players[i].points = 100;
        players[i].turn_count = 0;
        players[i].in_maze = false;
        players[i].skipped_turns = 0;
        players[i].disoriented_turns = 0;
        players[i].disoriented_turns_prev = 0;
        players[i].triggered = false;
        players[i].poisoned_just_ended = false;
    }
    players[0].pos = (struct Pos){0,6,12}; // A starting area
    players[0].dir = 'N';
    players[1].pos = (struct Pos){0,9,8};//starting position of player B
    players[1].dir = 'W';
    players[2].pos = (struct Pos){0,9,16};//starting position of player C (0,9,16)
    players[2].dir = 'E';
}

int roll_movement() {
    return rand() % 6 + 1;
}

char roll_direction() {
    int face = rand() % 6 + 1;
    switch (face) {
        case 1: case 6: return 0;
        case 2: return 'N';
        case 3: return 'E';
        case 4: return 'S';
        case 5: return 'W';
    }
    return 0;
}
//i used for to avoide used repeating North East South West
const char* dir_str(char d) {
    switch (d) {
        case 'N': return "North";
        case 'E': return "East";
        case 'S': return "South";
        case 'W': return "West";
    }
    return "?";
}
//to bawana cell or not
bool is_bawana(struct Pos p) {
    return p.f == 0 && p.r >= 7 && p.r <= 9 && p.c >= 21 && p.c <= 24;
}

bool can_move_to(struct Pos current, char dir, struct Pos *next) {
    int dr = 0, dc = 0;
    //to change new position
    if (dir == 'N') dr = -1;
    if (dir == 'S') dr = 1;
    if (dir == 'E') dc = 1;
    if (dir == 'W') dc = -1;
    next->f = current.f;
    next->r = current.r + dr;
    next->c = current.c + dc;
    //to check if the nwe position is valid or not
    if (next->r < 0 || next->r >= ROWS || next->c < 0 || next->c >= COLS || !maze[next->f][next->r][next->c]) 
    return false;
    //player cannot entered bawana cell directly
    if (!is_bawana(current) && is_bawana(*next)) return false;
    return true;
}
//to check closest differentce

double pos_distance(struct Pos a, struct Pos b) {
    return fabs(a.r - b.r) + fabs(a.c - b.c) + fabs(a.f - b.f) * 10.0;
}

struct Pos find_stair(struct Pos p, int *dir_taken) {
    *dir_taken = 0;
    struct Stair candidates[2];
    int num_cand = 0;
    for (int i = 0; i < num_stairs; i++) {
        bool is_start = (p.f == stairs[i].start.f && p.r == stairs[i].start.r && p.c == stairs[i].start.c && stairs[i].current_dir == 1);
        bool is_end = (p.f == stairs[i].end.f && p.r == stairs[i].end.r && p.c == stairs[i].end.c && stairs[i].current_dir == -1);
        if (is_start || is_end) {
            if (num_cand < 2) candidates[num_cand++] = stairs[i];
        }
    }
    if (num_cand == 0) return p;
    if (num_cand == 1) {
        *dir_taken = (p.f == candidates[0].start.f) ? 1 : -1;
        return (*dir_taken == 1) ? candidates[0].end : candidates[0].start;
    }
    // to check which stair is closer to flag
    double min_dist = INFINITY;
    int best_idx = 0;
    double dists[2];
    for (int i = 0; i < num_cand; i++) {
        struct Pos target = (p.f == candidates[i].start.f) ? candidates[i].end : candidates[i].start;
        double dist = pos_distance(target, flag);
        dists[i] = dist;
        if (dist < min_dist) {
            min_dist = dist;
            best_idx = i;
        }
    }
    // if two stairs are at same distance, pick one randomly
    int ties[2], nt = 0;
    for (int i = 0; i < num_cand; i++) {
        struct Pos target = (p.f == candidates[i].start.f) ? candidates[i].end : candidates[i].start;
        if (pos_distance(target, flag) == min_dist) ties[nt++] = i;
    }
    if (nt > 1) {
        int chosen = ties[rand() % nt];
        printf("\033[1;36mTwo stairs detected! Distances to flag: %.1f and %.1f. Tie detected, choosing randomly: stair %d.\033[0m\n", dists[ties[0]], dists[ties[1]], chosen+1);
        best_idx = chosen;
    } else {
        printf("\033[1;36mTwo stairs detected! Distances to flag: %.1f and %.1f. Chose stair %d as it is closer to the flag.\033[0m\n", dists[0], dists[1], best_idx+1);
    }
    *dir_taken = (p.f == candidates[best_idx].start.f) ? 1 : -1;
    return (*dir_taken == 1) ? candidates[best_idx].end : candidates[best_idx].start;
}
//to check pole position
struct Pos find_pole(struct Pos p) {
    for (int i = 0; i < num_poles; i++) {
        // If player lands on a pole cell (between low and high, not at the lowest floor), slide down
        if (p.r == poles[i].r && p.c == poles[i].c && p.f > poles[i].low && p.f <= poles[i].high) {
            return (struct Pos){poles[i].low, p.r, p.c};
        }
    }
    return p;
}
//to check capture other player or not 
bool is_other_player(struct Pos p, int my_id) {
    for (int i = 0; i < 3; i++)
     if (i != my_id && players[i].pos.f == p.f && players[i].pos.r == p.r && players[i].pos.c == p.c) return true;
    return false;
}
//if capture other player, reset to start
void capture_other(struct Pos p, int my_id) {
    for (int i = 0; i < 3; i++) {
        if (i != my_id && players[i].pos.f == p.f && players[i].pos.r == p.r && players[i].pos.c == p.c) {
            reset_to_start(i, true);
            printf("%sPlayer %s captured by %s, sent to start.%s\n", YELLOW, player_name_str[i], player_name_str[my_id], RESET);
        }
    }
}

void reset_to_start(int id, bool reset_points) {
    players[id].pos = (id == 0) ? (struct Pos){0,6,12} : (id == 1) ? (struct Pos){0,9,8} : (struct Pos){0,9,16};
    players[id].in_maze = false;
    players[id].turn_count = 0;
    players[id].skipped_turns = 0;
    players[id].disoriented_turns = 0;
    players[id].disoriented_turns_prev = 0;
    players[id].triggered = false;
    players[id].poisoned_just_ended = false;
    if (reset_points) players[id].points = 100;
}
//to check bawana or not 
int get_bawana_index(struct Pos p) {
    for (int i = 0; i < 12; i++) 
    if (bawana_cells[i].f == p.f && bawana_cells[i].r == p.r && bawana_cells[i].c == p.c) return i;
    return -1;
}

void apply_bawana(int id, struct Pos p, bool from_transport) {
    int idx = get_bawana_index(p);
    if (idx == -1) return;
    int type = bawana_types[idx];
    const char *cell_type = (type == 0) ? "Food Poisoning" : (type == 1) ? "Disoriented" : (type == 2) ? "Triggered" : (type == 3) ? "Happy" : "Random";
    printf("\033[1;35m%s is placed on a %s Bawana cell and effects take place.\033[0m\n", player_name_str[id], cell_type);
    if (type == 0) {
        printf("\033[1;35m%s eats from Bawana and has a bad case of food poisoning. Will need three rounds to recover.\033[0m\n", player_name_str[id]);
        players[id].skipped_turns = 3;
        players[id].points = 0;
        // Stay at current pos
    } else {
        players[id].pos = (struct Pos){0,9,19};
        players[id].dir = 'N';
        if (type == 1) {
            printf("\033[1;35m%s eats from Bawana and is disoriented and is placed at the entrance of Bawana with 50 movement points.\033[0m\n", player_name_str[id]);
            players[id].points += 50;
            if (players[id].points > 250) 
            players[id].points = 250;
            players[id].disoriented_turns = 4;
        } else if (type == 2) {
            printf("\033[1;35m%s eats from Bawana and is triggered due to bad quality of food. %s is placed at the entrance of Bawana with 50 movement points.\033[0m\n", player_name_str[id], player_name_str[id]);
            players[id].points += 50;
            if (players[id].points > 250) 
            players[id].points = 250;
            players[id].triggered = true;
        } else if (type == 3) {
            printf("\033[1;35m%s eats from Bawana and is happy. %s is placed at the entrance of Bawana with 200 movement points.\033[0m\n", player_name_str[id], player_name_str[id]);
            players[id].points += 200;
            if (players[id].points > 250) 
            players[id].points = 250;
        } else if (type == 4) {
            int rand_pts = 10 + rand() % 91;
            printf("\033[1;35m%s eats from Bawana and earns %d movement points and is placed at the [0,9,19].\033[0m\n", player_name_str[id], rand_pts);
            players[id].points += rand_pts;
            if (players[id].points > 250) players[id].points = 250;
        }
    }
}

void random_bawana_place(int id) {
    int idx = rand() % 12;
    players[id].pos = bawana_cells[idx];
    apply_bawana(id, players[id].pos, false);
}

void transport_to_bawana(int id) {
    printf("%s%s movement points are depleted and requires replenishment. Transporting to Bawana.%s\n", RED, player_name_str[id], RESET);
    random_bawana_place(id);
}

bool detect_loop(struct Pos visited[], int v_count, struct Pos next) {
    for (int i = 0; i < v_count; i++) if (visited[i].f == next.f && visited[i].r == next.r && visited[i].c == next.c) return true;
    return false;
}

bool try_move(int id, int steps) {
    struct Pos curr = players[id].pos;
    char d = players[id].dir;
    int cost = 0;
    struct Pos *visited = (struct Pos *)calloc(steps + 1, sizeof(struct Pos));
    if (!visited) {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "ERROR: Memory allocation failed for visited array\n");
            fclose(log_fp);
        }
        exit(1);
    }
    int v_count = 0;
    visited[v_count++] = curr;
    for (int s = 0; s < steps; s++) {
        struct Pos next;
        if (!can_move_to(curr, d, &next)) return false;
        cost += consumable[next.f][next.r][next.c];
        players[id].points -= consumable[next.f][next.r][next.c];
        if (players[id].points <= 0) {
            transport_to_bawana(id);
            return true;
        }
        int b = bonus[next.f][next.r][next.c];
        if (b > 0) {
           players[id].points += b;
               if (players[id].points > 250) {
                   printf("%sMovement points exceeded 250, setting to 250.%s\n", YELLOW, RESET);
                   players[id].points = 250;
               }
          } 
        else if (b < 0) {
           players[id].points *= -b;
               if (players[id].points > 250) {
                   printf("%sMovement points exceeded 250, setting to 250.%s\n", YELLOW, RESET);
                   players[id].points = 250;
               }
}
        int dir_taken = 0;
        struct Pos tele = find_stair(next, &dir_taken);
        if (dir_taken != 0) {
            printf("%s%s lands on [%d, %d, %d] which is a stair cell. %s takes the stairs and now placed at [%d, %d, %d] in floor %d, moving in the \033[1;1;36m%s\033[0m.%s\n", BLUE, player_name_str[id], next.f, next.r, next.c, player_name_str[id], tele.f, tele.r, tele.c, tele.f, dir_str(players[id].dir), RESET);
            next = tele;
        } else {
            tele = find_pole(next);
            if (tele.f != next.f) {
                printf("%s%s lands on [%d, %d, %d] which is a pole cell. %s slides down and now placed at [%d, %d, %d] in floor %d, moving in the \033[1;1;36m%s\033[0m.%s\n", BLUE, player_name_str[id], next.f, next.r, next.c, player_name_str[id], tele.f, tele.r, tele.c, tele.f, dir_str(players[id].dir), RESET);
                next = tele;
            }
        }
    if (detect_loop(visited, v_count, next)) {
            printf("\033[1;33mLoop detected! Player %s is sent to their starting cell but keeps their movement points.\033[0m\n", player_name_str[id]);
            reset_to_start(id, false);
            return true;
        }
    visited[v_count++] = next;
        // Check if in starting area
        if (next.f == 0 && next.r >= 6 && next.r <= 9 && next.c >= 8 && next.c <= 16) {
            reset_to_start(id, false);
            return true;
        }
        apply_bawana(id, next, false);
        curr = next;
    }
    capture_other(curr, id);
    free(visited);
   
    printf("\n%s%s moved %d and is left with \033[0;34m%d\033[0m %spoints and is moving in the \033[0;34m%s\033[0m  \033[0;34m[%d, %d, %d]\033[0m.%s\n", BLUE, player_name_str[id], steps, players[id].points, BLUE, dir_str(players[id].dir), curr.f, curr.r, curr.c, RESET);
    players[id].pos = curr;
    return true;
}

void change_stairs_dir() {
    if (round_count % 5 == 0 && round_count > 0) {
        for (int i = 0; i < num_stairs; i++) {
            stairs[i].current_dir = (rand() % 2) ? 1 : -1;
        }
        printf("%sStairs directions changed randomly.%s\n", YELLOW, RESET);
    }
}

void play_turn(int id) {
    players[id].disoriented_turns_prev = players[id].disoriented_turns;
    // Store previous position for win check
    players[id].prev_pos = players[id].pos;
    if (players[id].skipped_turns > 0) {
        printf("\033[1;31mPlayer %s misses 3 turns due to food poisoning!\033[0m\n", player_name_str[id]);
        players[id].skipped_turns--;
        if (players[id].skipped_turns == 0) {
            printf("\033[1;34mAfter 3 turns, %s is placed on another bawana cell and a new effect is applied.\033[0m\n", player_name_str[id]);
            random_bawana_place(id);
        }
        return;
    }
    int move_dice = roll_movement();
    players[id].last_dice_roll = move_dice;
    bool roll_dir = players[id].in_maze && (players[id].turn_count % 4 == 0);
    char dir_roll = 0;
    const char *dir_roll_str = "empty";
    if (roll_dir) {
        dir_roll = roll_direction();
        if (dir_roll != 0) {
            players[id].dir = dir_roll;
            dir_roll_str = dir_str(dir_roll);
        }
    }
    int effective_move = move_dice;
    if (players[id].triggered) effective_move *= 2;
    if (players[id].disoriented_turns > 0) {
        const char dirs[4] = {'N', 'E', 'S', 'W'};
        players[id].dir = dirs[rand() % 4];
    }
    if (!players[id].in_maze) {
        printf("%s%s is at the starting area and rolls %d on the movement dice", BLUE, player_name_str[id], move_dice);
        if (move_dice == 6) {
            // First maze cell to enter for each player
            players[id].pos = (id == 0) ? (struct Pos){0,5,12} : (id == 1) ? (struct Pos){0,9,7} : (struct Pos){0,9,17};
                        printf(" and is placed on \033[0;34m[%d, %d, %d]\033[0m \033[0;34mof the maze\033[0m.%s\n",
                            players[id].pos.f, players[id].pos.r, players[id].pos.c, RESET);


            players[id].in_maze = true;
            players[id].turn_count = 0;
            capture_other(players[id].pos, id);
        } else {
            printf(" cannot enter the maze.%s\n", RESET);
        }
        return;
    }
    // In maze
    players[id].turn_count++;
    if (roll_dir) {
        printf("%s%s rolls and %d on the movement dice and %s on the direction dice, changes direction to %s\n", BLUE, player_name_str[id], move_dice, dir_roll_str, dir_str(players[id].dir));
    } else {
        printf("\n%s%s rolls and %d on the movement dice and moves %s by %d cells\n", BLUE, player_name_str[id], move_dice, dir_str(players[id].dir), effective_move);
    }
    bool moved = try_move(id, effective_move);
    if (moved) {
   printf("\033[0;34mand is now \033[0;34m \033[0m \033[0;34m[%d, %d, %d]\033[0m.\n",
       players[id].pos.f, players[id].pos.r, players[id].pos.c);


    } else {
    printf("\n%s%s rolls and %d on the movement dice and cannot move in the %s. Player remains at \033[0;34m[%d, %d, %d]\033[0m%s\n", RED, player_name_str[id], move_dice, dir_str(players[id].dir), players[id].pos.f, players[id].pos.r, players[id].pos.c, RESET);
        players[id].points -= 2;
        if (players[id].points <= 0) transport_to_bawana(id);
    }
    if (players[id].disoriented_turns == 0 && players[id].disoriented_turns_prev > 0) {
        printf("%s%s has recovered from disorientation.%s\n", BLUE, player_name_str[id], RESET);
    }
}

void game_logic() {
    // Clear log.txt at the start of each execution
    FILE *log_fp = fopen("log.txt", "w");
    if (log_fp) fclose(log_fp);
    read_seed();
    init_maze();
    // Only read stairs.txt if it exists
    FILE *fp_stairs = fopen("stairs.txt", "r");
    if (fp_stairs) {
        fclose(fp_stairs);
        read_stairs();
    } else {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "INFO: stairs.txt not found, skipping stairs setup.\n");
            fclose(log_fp);
        }
    }

    // Only read poles.txt if it exists
    FILE *fp_poles = fopen("poles.txt", "r");
    if (fp_poles) {
        fclose(fp_poles);
        read_poles();
    } else {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "INFO: poles.txt not found, skipping poles setup.\n");
            fclose(log_fp);
        }
    }

    // Only read walls.txt if it exists
    FILE *fp_walls = fopen("walls.txt", "r");
    if (fp_walls) {
        fclose(fp_walls);
        read_walls();
    } else {
        FILE *log_fp = fopen("log.txt", "a");
        if (log_fp) {
            fprintf(log_fp, "INFO: walls.txt not found, skipping walls setup.\n");
            fclose(log_fp);
        }
    }

    // Always require flag.txt
    read_flag();
    init_consumable();
    init_bawana();
    init_players();
    bool win = false;
     round_count = 0;
    
   
      while (!win) {
        round_count++;
        change_stairs_dir();
        printf("\n%s*** Round %d ***%s\n", YELLOW, round_count, RESET);
        for (int i = 0; i < 3; i++) {
            play_turn(i);
            // Win if landed on flag
            if (players[i].pos.f == flag.f && players[i].pos.r == flag.r && players[i].pos.c == flag.c) {
                printf("%s%s landed exactly on the flag position, captured the flag and wins!%s\n", GREEN, player_name_str[i], RESET);
                win = true;
                break;
            }
            // Win if moved past the flag in one move
            else {
                struct Pos prev = players[i].prev_pos;
                struct Pos curr = players[i].pos;
                // Check if flag is between prev and curr (same direction)
                if (prev.f == curr.f && curr.f == flag.f) {
                    int dice_roll = players[i].last_dice_roll;
                    // Horizontal move
                    if (prev.r == curr.r && curr.r == flag.r) {
                        int flag_dist = abs(flag.c - prev.c);
                        if ((prev.c < flag.c && curr.c > flag.c) || (prev.c > flag.c && curr.c < flag.c)) {
                            printf("%s%s passes through the flag position (flag was %d cell(s) in front, dice roll: %d), captured the flag and wins!%s\n", GREEN, player_name_str[i], flag_dist, dice_roll, RESET);
                            win = true;
                            break;
                        }
                    }
                    // Vertical move
                    if (prev.c == curr.c && curr.c == flag.c) {
                        int flag_dist = abs(flag.r - prev.r);
                        if ((prev.r < flag.r && curr.r > flag.r) || (prev.r > flag.r && curr.r < flag.r)) {
                            printf("%s%s passes through the flag position (flag was %d cell(s) in front, dice roll: %d), captured the flag and wins!%s\n", GREEN, player_name_str[i], flag_dist, dice_roll, RESET);
                            win = true;
                            break;
                        }
                    }
                }
            }
        }
    }
    
}



