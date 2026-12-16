/*
 * Tieu_K_Assignment_1.c
 * CS 375 Programming Assignment 1 — Working with Files
 *
 * Author: Kevin Tieu
 *
 * Reads hey_boy.txt.
 * Copies it to file2.txt one character at a time. file2.txt is a copy of hey_boy.txt.
 * Copies file2.txt to file3.txt one line at a time, letters only. 
 * File3.txt contains only the letters from file2.txt without any delimiters.
 * Counts how many characters differ, then counts uppercase letters.
 * 
 * Lyrics provided by https://genius.com/The-billy-nayer-show-hey-boy-lyrics
 *
 * gcc -Wall -Wextra -std=c11 -o Tieu_K_Assignment_1 Tieu_K_Assignment_1.c
 * ./Tieu_K_Assignment_1
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define SONG_FILE "hey_boy.txt"
#define COPY_FILE "file2.txt"
#define LETTERS_FILE "file3.txt"
#define LINE_MAX 1024

/* Marks that strtok treats as split points (space and punctuation). */
#define DELIMITERS " \t\r\n!\"'(),-./:;?`"

/*
 * copy_char_by_char
 * Open song_file to read and copy_file to write.
 * Copy one character at a time with fread and fwrite.
 *
 * song_file - name of the file to read (hey_boy.txt)
 * copy_file - name of the file to write (file2.txt)
 * return 0 if it worked, 1 if it failed
 */
int copy_char_by_char(char *song_file, char *copy_file)
{
    FILE *input_file;
    FILE *output_file;
    char character;
    int items_read;

    input_file = fopen(song_file, "r");
    if (input_file == NULL) {
        perror(song_file);
        return 1;
    }

    output_file = fopen(copy_file, "w");
    if (output_file == NULL) {
        perror(copy_file);
        fclose(input_file);
        return 1;
    }

    /*
     * &character means "the address of character."
     * fread needs a place in memory to put the byte.
     * items_read is how many items we actually got (1 or 0).
     */
    items_read = fread(&character, 1, 1, input_file);
    while (items_read == 1) {
        fwrite(&character, 1, 1, output_file);
        items_read = fread(&character, 1, 1, input_file);
    }

    fclose(input_file);
    fclose(output_file);
    return 0;
}

/*
 * copy_letters_by_line
 * Read copy_file one line at a time with fgets.
 * strtok splits the line into tokens (words).
 * Write those tokens into letters_file.
 *
 * copy_file    - name of the file to read (file2, the copy)
 * letters_file - name of the file to write (file3, letters only)
 * return 0 if it worked, 1 if it failed
 */
int copy_letters_by_line(char *copy_file, char *letters_file)
{
    FILE *input_file;
    FILE *output_file;
    char line[LINE_MAX];
    char *token;

    input_file = fopen(copy_file, "r");
    if (input_file == NULL) {
        perror(copy_file);
        return 1;
    }

    output_file = fopen(letters_file, "w");
    if (output_file == NULL) {
        perror(letters_file);
        fclose(input_file);
        return 1;
    }

    /* fgets will not write past the line array. */
    while (fgets(line, LINE_MAX, input_file) != NULL) {
        token = strtok(line, DELIMITERS);
        while (token != NULL) {
            fputs(token, output_file);
            token = strtok(NULL, DELIMITERS);
        }
        fputc('\n', output_file);
    }

    fclose(input_file);
    fclose(output_file);
    return 0;
}

/*
 * count_differences
 * Read one character from first_file and one from second_file.
 * Stop when either file ends. Count pairs that do not match.
 *
 * first_file  - name of the first file
 * second_file - name of the second file
 * return how many characters were different, or -1 if a file would not open
 */
int count_differences(char *first_file, char *second_file)
{
    FILE *file_a;
    FILE *file_b;
    int character_a;
    int character_b;
    int difference_count;

    file_a = fopen(first_file, "r");
    if (file_a == NULL) {
        perror(first_file);
        return -1;
    }

    file_b = fopen(second_file, "r");
    if (file_b == NULL) {
        perror(second_file);
        fclose(file_a);
        return -1;
    }

    difference_count = 0;
    character_a = fgetc(file_a);
    character_b = fgetc(file_b);
    while (character_a != EOF && character_b != EOF) {
        if (character_a != character_b) {
            difference_count = difference_count + 1;
        }
        character_a = fgetc(file_a);
        character_b = fgetc(file_b);
    }

    fclose(file_a);
    fclose(file_b);
    return difference_count;
}

/*
 * count_uppercase
 * Read copy_file one character at a time. Count capital letters A-Z.
 *
 * copy_file - name of the file to read (file2.txt in this program)
 * return how many uppercase letters, or -1 if the file would not open
 */
int count_uppercase(char *copy_file)
{
    FILE *file;
    int character;
    int uppercase_count;

    file = fopen(copy_file, "r");
    if (file == NULL) {
        perror(copy_file);
        return -1;
    }

    uppercase_count = 0;
    character = fgetc(file);
    while (character != EOF) {
        if (isupper(character)) {
            uppercase_count = uppercase_count + 1;
        }
        character = fgetc(file);
    }

    fclose(file);
    fprintf(stdout, "file %s has %d uppercase characters\n",
            copy_file, uppercase_count);
    return uppercase_count;
}

/*
 * main
 * Run the four steps in order and print the results.
 * return 0 if it worked, 1 if a step failed
 */
int main(void)
{
    int differences_song_and_copy;
    int differences_song_and_letters;

    fprintf(stdout, "Copying %s to %s character by character...\n",
            SONG_FILE, COPY_FILE);
    if (copy_char_by_char(SONG_FILE, COPY_FILE) != 0) {
        return 1;
    }

    fprintf(stdout, "Copying letters from %s to %s line by line...\n",
            COPY_FILE, LETTERS_FILE);
    if (copy_letters_by_line(COPY_FILE, LETTERS_FILE) != 0) {
        return 1;
    }

    differences_song_and_copy = count_differences(SONG_FILE, COPY_FILE);
    if (differences_song_and_copy < 0) {
        return 1;
    }
    fprintf(stdout, "%s and %s differ in %d characters\n",
            SONG_FILE, COPY_FILE, differences_song_and_copy);

    differences_song_and_letters = count_differences(SONG_FILE, LETTERS_FILE);
    if (differences_song_and_letters < 0) {
        return 1;
    }
    fprintf(stdout, "%s and %s differ in %d characters\n",
            SONG_FILE, LETTERS_FILE, differences_song_and_letters);

    if (count_uppercase(COPY_FILE) < 0) {
        return 1;
    }

    return 0;
}
