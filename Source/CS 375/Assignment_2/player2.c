/*
 * player2.c
 * CS 375 Programming Assignment 2 — A Game of Pipes
 *
 * Author: Kevin Tieu
 *
 * Player 2 joins the game after player 1 is running.
 * It opens the two named pipes player 1 created, reads the first
 * board, then takes turns with player 1.
 *
 * Strategy for player 2:
 * Find the rightmost run of the same digit (all 5s or all 7s).
 * Delete that whole run. This is not the same rule player 1 uses.
 *
 * gcc -Wall -Wextra -std=c11 -o player2 player2.c
 * Start this program after player 1.
 * ./player2
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>

#define PIPE_PLAYER1_TO_PLAYER2 "pipe_player1_to_player2"
#define PIPE_PLAYER2_TO_PLAYER1 "pipe_player2_to_player1"
#define MAX_BOARD_LENGTH 128
#define WINNER_FLAG '1'

/*
 * open_existing_pipes
 * Open the named pipes player 1 already created.
 * Open the read end from player 1 first so player 1's write open
 * can finish. Then open the write end toward player 1.
 *
 * write_descriptor - filled with the write end toward player 1
 * read_descriptor  - filled with the read end from player 1
 * return 0 if it worked, 1 if it failed
 */
int open_existing_pipes(int *write_descriptor, int *read_descriptor)
{
    printf("Player 2 opening the pipes...\n");

    *read_descriptor = open(PIPE_PLAYER1_TO_PLAYER2, O_RDONLY);
    if (*read_descriptor == -1) {
        perror(PIPE_PLAYER1_TO_PLAYER2);
        return 1;
    }

    *write_descriptor = open(PIPE_PLAYER2_TO_PLAYER1, O_WRONLY);
    if (*write_descriptor == -1) {
        perror(PIPE_PLAYER2_TO_PLAYER1);
        close(*read_descriptor);
        return 1;
    }

    return 0;
}

/*
 * send_board
 * Write the board characters, then a newline.
 * An empty board is only a newline. That is how the other player
 * learns the board is gone.
 *
 * write_descriptor - write end of one named pipe
 * current_board    - current string; empty string means the board is gone
 * return 0 if it worked, 1 if it failed
 */
int send_board(int write_descriptor, const char *current_board)
{
    size_t length;
    ssize_t bytes_written;
    char newline;

    length = strlen(current_board);
    if (length > 0) {
        bytes_written = write(write_descriptor, current_board, length);
        if (bytes_written != (ssize_t)length) {
            perror("send_board");
            return 1;
        }
    }

    newline = '\n';
    bytes_written = write(write_descriptor, &newline, 1);
    if (bytes_written != 1) {
        perror("send_board");
        return 1;
    }

    return 0;
}

/*
 * receive_board
 * Read one byte at a time until a newline.
 * Store the characters in current_board and add a C string terminator.
 * A message that is only a newline becomes an empty board.
 *
 * read_descriptor - read end of one named pipe
 * current_board   - caller array, at least MAX_BOARD_LENGTH + 1 bytes
 * return 0 if it worked, 1 if the pipe closed or the read failed
 */
int receive_board(int read_descriptor, char *current_board)
{
    int index;
    ssize_t bytes_read;
    char incoming_character;

    index = 0;
    while (index < MAX_BOARD_LENGTH) {
        bytes_read = read(read_descriptor, &incoming_character, 1);
        if (bytes_read == 0) {
            fprintf(stderr, "The other player closed the pipe.\n");
            current_board[0] = '\0';
            return 1;
        }
        if (bytes_read == -1) {
            perror("receive_board");
            current_board[0] = '\0';
            return 1;
        }
        if (incoming_character == '\n') {
            current_board[index] = '\0';
            return 0;
        }
        current_board[index] = incoming_character;
        index++;
    }

    current_board[MAX_BOARD_LENGTH] = '\0';
    fprintf(stderr, "Received a board longer than MAX_BOARD_LENGTH.\n");
    return 1;
}

/*
 * apply_player2_move
 * Shorten one run of the same digit.
 *
 * Strategy: delete the whole rightmost run. Player 1 only removes
 * one character from its chosen run, so the two players do not
 * play the same way.
 *
 * current_board - in/out string, not including a newline
 */
void apply_player2_move(char *current_board)
{
    int board_length;
    int run_start;
    char run_digit;

    board_length = (int)strlen(current_board);
    if (board_length == 0) {
        return;
    }

    run_digit = current_board[board_length - 1];
    run_start = board_length - 1;
    while (run_start > 0 && current_board[run_start - 1] == run_digit) {
        run_start--;
    }

    current_board[run_start] = '\0';
}

/*
 * board_is_winner_flag
 * Return 1 if current_board is the single character 1.
 * That message means the other player already lost.
 *
 * current_board - the message just received
 */
int board_is_winner_flag(const char *current_board)
{
    return current_board[0] == WINNER_FLAG && current_board[1] == '\0';
}

/*
 * close_pipes
 * Close both descriptors. Player 1 removes the named-pipe files.
 *
 * write_descriptor - write end toward player 1
 * read_descriptor  - read end from player 1
 */
void close_pipes(int write_descriptor, int read_descriptor)
{
    if (write_descriptor >= 0) {
        close(write_descriptor);
    }
    if (read_descriptor >= 0) {
        close(read_descriptor);
    }
}

/*
 * main
 * Open the pipes player 1 created, listen first, then loop on
 * receive / check / move / send until the game ends.
 *
 * return 0 if the game finished, 1 if setup or a pipe call failed
 */
int main(void)
{
    char current_board[MAX_BOARD_LENGTH + 1];
    int write_descriptor;
    int read_descriptor;
    char winner_message[2];

    write_descriptor = -1;
    read_descriptor = -1;
    current_board[0] = '\0';
    winner_message[0] = WINNER_FLAG;
    winner_message[1] = '\0';

    if (open_existing_pipes(&write_descriptor, &read_descriptor) != 0) {
        return 1;
    }

    while (1) {
        if (receive_board(read_descriptor, current_board) != 0) {
            close_pipes(write_descriptor, read_descriptor);
            return 1;
        }

        if (current_board[0] == '\0') {
            printf("Player 2 lost.\n");
            if (send_board(write_descriptor, winner_message) != 0) {
                close_pipes(write_descriptor, read_descriptor);
                return 1;
            }
            close_pipes(write_descriptor, read_descriptor);
            return 0;
        }

        if (board_is_winner_flag(current_board)) {
            printf("Player 2 won.\n");
            close_pipes(write_descriptor, read_descriptor);
            return 0;
        }

        printf("Player 2 received: %s\n", current_board);
        apply_player2_move(current_board);
        printf("Player 2 sends: %s\n", current_board);
        if (send_board(write_descriptor, current_board) != 0) {
            close_pipes(write_descriptor, read_descriptor);
            return 1;
        }
    }
}
