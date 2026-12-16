/*
 * Author: Kevin Tieu
 * Course: CS 375
 * Description: Crawling inchworms simulation using threads, semaphores, and curses.
 */

#include <ncurses.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>

/* Screen dimensions for the inchworm pen. Square shape simplifies edge calculations. */
#define PEN_HEIGHT 40
#define PEN_WIDTH 40
#define NUM_WORMS 4
#define EXTENDED_LENGTH 5
#define SCRUNCHED_LENGTH 3
#define MAX_SEGMENTS 5

/* Direction indices: 0 right, 1 down-right, 2 down, 3 down-left, 4 left, 5 up-left, 6 up, 7 up-right. */
#define NUM_DIRECTIONS 8

/* Delta row and column for each direction. */
const int DELTA_ROW[NUM_DIRECTIONS] = {0, 1, 1, 1, 0, -1, -1, -1};
const int DELTA_COL[NUM_DIRECTIONS] = {1, 1, 0, -1, -1, -1, 0, 1};

/* Global occupied screen matrix. Background is space or hyphen. */
char screen_matrix[PEN_HEIGHT][PEN_WIDTH];

/* Redisplay data structure shared between inchworm threads and display thread. */
struct RedisplayData {
    int thread_number;
    bool is_erasing; /* true for erase (scrunch), false for write (extend) */
    int coordinates[3][2]; /* row, col; lowest numbered is direction of movement */
};

struct RedisplayData redisplay;

/* Semaphores for synchronization. */
sem_t ready_semaphore;   /* Controls access to the display; starts at 1. */
sem_t go_semaphore;      /* Signals inchworm to continue after redisplay. */
sem_t display_semaphore; /* Inchworm signals display thread that data is ready. */

/*
 * initialize_screen_matrix
 * Description: Fills the screen matrix with background characters.
 * Parameters: none
 * return nothing
 */
void initialize_screen_matrix(void) {
    for (int row = 0; row < PEN_HEIGHT; row++) {
        for (int col = 0; col < PEN_WIDTH; col++) {
            screen_matrix[row][col] = ' ';
        }
    }
}

/*
 * draw_border
 * Description: Draws a simple border around the pen using curses.
 * Parameters: none
 * return nothing
 */
void draw_border(void) {
    /* Top and bottom borders. */
    for (int col = 0; col <= PEN_WIDTH + 1; col++) {
        mvaddch(0, col, '-');
        mvaddch(PEN_HEIGHT + 1, col, '-');
    }
    /* Left and right borders. */
    for (int row = 0; row <= PEN_HEIGHT + 1; row++) {
        mvaddch(row, 0, '|');
        mvaddch(row, PEN_WIDTH + 1, '|');
    }
}

/*
 * refresh_display
 * Description: Copies the screen matrix to the curses window and refreshes.
 * Parameters: none
 * return nothing
 */
void refresh_display(void) {
    for (int row = 0; row < PEN_HEIGHT; row++) {
        for (int col = 0; col < PEN_WIDTH; col++) {
            mvaddch(row + 1, col + 1, screen_matrix[row][col]);
        }
    }
    refresh();
}

/*
 * is_near_corner
 * Description: Checks if the head is within seven positions of any corner.
 * Parameters: head_row - current row of the head
 *             head_col - current column of the head
 * return true if near a corner, false otherwise
 */
bool is_near_corner(int head_row, int head_col) {
    bool near_top = head_row < 7;
    bool near_bottom = head_row > PEN_HEIGHT - 8;
    bool near_left = head_col < 7;
    bool near_right = head_col > PEN_WIDTH - 8;
    return (near_top && (near_left || near_right)) || (near_bottom && (near_left || near_right));
}

/*
 * is_near_side
 * Description: Checks if the head is within five positions of a side.
 * Parameters: head_row - current row of the head
 *             head_col - current column of the head
 *             side_out - pointer to store which side (0 top, 1 right, 2 bottom, 3 left) or -1
 * return true if near a side, false otherwise
 */
bool is_near_side(int head_row, int head_col, int *side_out) {
    if (head_row < 5) {
        *side_out = 0; /* top */
        return true;
    }
    if (head_col > PEN_WIDTH - 6) {
        *side_out = 1; /* right */
        return true;
    }
    if (head_row > PEN_HEIGHT - 6) {
        *side_out = 2; /* bottom */
        return true;
    }
    if (head_col < 5) {
        *side_out = 3; /* left */
        return true;
    }
    *side_out = -1;
    return false;
}

/*
 * choose_direction
 * Description: Selects the next direction following the assignment rules.
 *              50% straight, 25% left, 25% right, with edge and corner overrides.
 * Parameters: current_dir - current direction index
 *             head_row - current head row
 *             head_col - current head column
 * return the chosen direction index
 */
int choose_direction(int current_dir, int head_row, int head_col) {
    int side = -1;
    if (is_near_corner(head_row, head_col)) {
        /* Always turn 45 degrees right near a corner. */
        return (current_dir + 1) % NUM_DIRECTIONS;
    }
    if (is_near_side(head_row, head_col, &side)) {
        /* Turn 45 degrees right toward the furthest corner of the near side. */
        /* Simplified: turn right, then adjust if it heads into the wall. */
        int proposed = (current_dir + 1) % NUM_DIRECTIONS;
        /* Prevent turning directly into the near side. */
        int new_row = head_row + DELTA_ROW[proposed];
        int new_col = head_col + DELTA_COL[proposed];
        if (new_row < 0 || new_row >= PEN_HEIGHT || new_col < 0 || new_col >= PEN_WIDTH) {
            proposed = (current_dir - 1 + NUM_DIRECTIONS) % NUM_DIRECTIONS;
        }
        return proposed;
    }
    /* Random choice: 50% continue, 25% left, 25% right. */
    int roll = rand() % 4;
    if (roll < 2) {
        return current_dir; /* 50% straight */
    } else if (roll == 2) {
        return (current_dir - 1 + NUM_DIRECTIONS) % NUM_DIRECTIONS; /* left 45 */
    } else {
        return (current_dir + 1) % NUM_DIRECTIONS; /* right 45 */
    }
}

/*
 * calculate_scrunch_coordinates
 * Description: Determines the two rear positions to erase for scrunching.
 * Parameters: positions - array of current segment positions
 *             length - current length
 *             out_coords - output array for the two coordinates
 * return nothing
 */
void calculate_scrunch_coordinates(int positions[][2], int length, int out_coords[2][2]) {
    /* Erase the two rearmost segments. */
    out_coords[0][0] = positions[length - 2][0];
    out_coords[0][1] = positions[length - 2][1];
    out_coords[1][0] = positions[length - 1][0];
    out_coords[1][1] = positions[length - 1][1];
}

/*
 * calculate_extend_coordinates
 * Description: Computes the three positions involved in extending the inchworm.
 *              New head, old head (now body), and the previous second segment.
 * Parameters: positions - current (scrunched) positions
 *             length - current length (should be 3)
 *             direction - movement direction
 *             out_coords - output three coordinates; [0] is new head
 * return nothing
 */
void calculate_extend_coordinates(int positions[][2], int length, int direction, int out_coords[3][2]) {
    int head_row = positions[0][0];
    int head_col = positions[0][1];
    int new_head_row = head_row + DELTA_ROW[direction];
    int new_head_col = head_col + DELTA_COL[direction];
    /* Clamp to stay inside if calculation slightly overshoots. */
    if (new_head_row < 0) new_head_row = 0;
    if (new_head_row >= PEN_HEIGHT) new_head_row = PEN_HEIGHT - 1;
    if (new_head_col < 0) new_head_col = 0;
    if (new_head_col >= PEN_WIDTH) new_head_col = PEN_WIDTH - 1;
    out_coords[0][0] = new_head_row;
    out_coords[0][1] = new_head_col; /* new head */
    out_coords[1][0] = head_row;
    out_coords[1][1] = head_col;     /* old head becomes body */
    out_coords[2][0] = positions[1][0];
    out_coords[2][1] = positions[1][1]; /* previous body stays or adjusts */
}

/*
 * update_local_positions_after_scrunch
 * Description: Removes the two rear segments from the local position array.
 * Parameters: positions - position array to modify
 *             length_ptr - pointer to length to update
 * return nothing
 */
void update_local_positions_after_scrunch(int positions[][2], int *length_ptr) {
    *length_ptr = SCRUNCHED_LENGTH;
    /* Positions 0,1,2 remain; no shift needed. */
}

/*
 * update_local_positions_after_extend
 * Description: Shifts positions and inserts the new head after extension.
 * Parameters: positions - position array to modify
 *             length_ptr - pointer to length to update
 *             new_head_row - row of the new head
 *             new_head_col - column of the new head
 * return nothing
 */
void update_local_positions_after_extend(int positions[][2], int *length_ptr, int new_head_row, int new_head_col) {
    /* Shift existing segments back. */
    for (int i = EXTENDED_LENGTH - 1; i > 0; i--) {
        positions[i][0] = positions[i - 1][0];
        positions[i][1] = positions[i - 1][1];
    }
    positions[0][0] = new_head_row;
    positions[0][1] = new_head_col;
    *length_ptr = EXTENDED_LENGTH;
}

/*
 * inchworm_thread
 * Description: Thread function that manages the state and movement of one inchworm.
 * Parameters: arg - pointer to the integer thread identifier
 * return NULL
 */
void *inchworm_thread(void *arg) {
    int thread_id = *(int *)arg;
    free(arg); /* Ownership transferred. */

    int positions[MAX_SEGMENTS][2];
    int length = EXTENDED_LENGTH;
    int direction = thread_id % NUM_DIRECTIONS; /* Different starting directions. */

    /* Initial placement, spread out and away from edges. */
    int start_row = 10 + (thread_id * 5);
    int start_col = 10 + (thread_id * 3);
    for (int i = 0; i < length; i++) {
        positions[i][0] = start_row;
        positions[i][1] = start_col + i; /* Initially horizontal. */
    }

    /* Seed random per thread. */
    srand(time(NULL) + thread_id);

    while (true) {
        int head_row = positions[0][0];
        int head_col = positions[0][1];
        direction = choose_direction(direction, head_row, head_col);

        /* Scrunch phase. */
        int scrunch_coords[2][2];
        calculate_scrunch_coordinates(positions, length, scrunch_coords);

        sem_wait(&ready_semaphore);
        redisplay.thread_number = thread_id;
        redisplay.is_erasing = true;
        redisplay.coordinates[0][0] = scrunch_coords[0][0];
        redisplay.coordinates[0][1] = scrunch_coords[0][1];
        redisplay.coordinates[1][0] = scrunch_coords[1][0];
        redisplay.coordinates[1][1] = scrunch_coords[1][1];
        /* Third coordinate unused for erase. */
        sem_post(&display_semaphore);
        sem_wait(&go_semaphore);

        update_local_positions_after_scrunch(positions, &length);

        /* Extend phase. */
        int extend_coords[3][2];
        calculate_extend_coordinates(positions, length, direction, extend_coords);

        sem_wait(&ready_semaphore);
        redisplay.thread_number = thread_id;
        redisplay.is_erasing = false;
        for (int i = 0; i < 3; i++) {
            redisplay.coordinates[i][0] = extend_coords[i][0];
            redisplay.coordinates[i][1] = extend_coords[i][1];
        }
        sem_post(&display_semaphore);
        sem_wait(&go_semaphore);

        update_local_positions_after_extend(positions, &length,
                                            extend_coords[0][0], extend_coords[0][1]);
    }
    return NULL;
}

/*
 * display_thread
 * Description: Thread function that waits for redisplay requests and updates the curses screen.
 * Parameters: arg - unused
 * return NULL
 */
void *display_thread(void *arg) {
    (void)arg;
    while (true) {
        sem_wait(&display_semaphore);
        /* Apply the redisplay data to the matrix. */
        if (redisplay.is_erasing) {
            for (int i = 0; i < 2; i++) {
                int row = redisplay.coordinates[i][0];
                int col = redisplay.coordinates[i][1];
                if (row >= 0 && row < PEN_HEIGHT && col >= 0 && col < PEN_WIDTH) {
                    screen_matrix[row][col] = ' ';
                }
            }
        } else {
            /* Write: coordinates[0] is new head (@), others are body (#). */
            int head_row = redisplay.coordinates[0][0];
            int head_col = redisplay.coordinates[0][1];
            if (head_row >= 0 && head_row < PEN_HEIGHT && head_col >= 0 && head_col < PEN_WIDTH) {
                screen_matrix[head_row][head_col] = '@';
            }
            for (int i = 1; i < 3; i++) {
                int row = redisplay.coordinates[i][0];
                int col = redisplay.coordinates[i][1];
                if (row >= 0 && row < PEN_HEIGHT && col >= 0 && col < PEN_WIDTH) {
                    screen_matrix[row][col] = '#';
                }
            }
        }
        refresh_display();
        usleep(250000); /* Pause 1/4 second. */
        sem_post(&ready_semaphore);
        sem_post(&go_semaphore);
    }
    return NULL;
}

/*
 * main
 * Description: Initializes curses, semaphores, screen, and launches the display and inchworm threads.
 * Parameters: argument_count - number of command-line arguments
 *             argument_values - array of argument strings
 * return 0 on normal exit
 */
int main(int argument_count, char *argument_values[]) {
    (void)argument_count;
    (void)argument_values;

    /* Initialize curses. */
    initscr();
    noecho();
    cbreak();
    curs_set(0);
    clear();

    initialize_screen_matrix();
    draw_border();

    /* Place initial inchworms on the matrix so they appear before movement. */
    /* Worm 0 */
    for (int i = 0; i < EXTENDED_LENGTH; i++) {
        screen_matrix[10][10 + i] = (i == 0) ? '@' : '#';
    }
    /* Worm 1 */
    for (int i = 0; i < EXTENDED_LENGTH; i++) {
        screen_matrix[15][13 + i] = (i == 0) ? '@' : '#';
    }
    /* Worm 2 */
    for (int i = 0; i < EXTENDED_LENGTH; i++) {
        screen_matrix[20][16 + i] = (i == 0) ? '@' : '#';
    }
    /* Worm 3 */
    for (int i = 0; i < EXTENDED_LENGTH; i++) {
        screen_matrix[25][19 + i] = (i == 0) ? '@' : '#';
    }
    refresh_display();

    /* Initialize semaphores. */
    sem_init(&ready_semaphore, 0, 1);
    sem_init(&go_semaphore, 0, 0);
    sem_init(&display_semaphore, 0, 0);

    pthread_t display_tid;
    pthread_t worm_tids[NUM_WORMS];

    /* Start the display thread. */
    if (pthread_create(&display_tid, NULL, display_thread, NULL) != 0) {
        endwin();
        return 1;
    }

    /* Start the four inchworm threads. */
    for (int i = 0; i < NUM_WORMS; i++) {
        int *id_ptr = malloc(sizeof(int));
        if (id_ptr == NULL) {
            endwin();
            return 1;
        }
        *id_ptr = i;
        if (pthread_create(&worm_tids[i], NULL, inchworm_thread, id_ptr) != 0) {
            endwin();
            return 1;
        }
    }

    /* The loops are infinite; the program is terminated with Ctrl-C. */
    /* Join threads to keep main alive (they never exit). */
    pthread_join(display_tid, NULL);
    for (int i = 0; i < NUM_WORMS; i++) {
        pthread_join(worm_tids[i], NULL);
    }

    /* Cleanup (reached only if threads exit, which they do not). */
    sem_destroy(&ready_semaphore);
    sem_destroy(&go_semaphore);
    sem_destroy(&display_semaphore);
    endwin();
    return 0;
}
