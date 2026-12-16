/*
 * Author: Kevin Tieu
 * Course: CS 375
 * Description: A simple interactive shell with built-in commands, PATH searching via execv, and selected extra-credit features.
 *
 * Extra credit implemented:
 * - echo -n (suppress trailing newline)
 * - relative paths, . and .. for cd
 * - quit (same as exit)
 * - OLDPWD set to previous directory on successful cd
 * - leading ~ expansion for cd
 * - marvin built-in (amusing customization)
 */

#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <errno.h>
#include <limits.h>

/* Maximum number of command-line arguments the shell will accept. */
#define MAX_ARGUMENTS 64

/* Prompt string. Short and identifiable as belonging to this shell. */
#define SHELL_PROMPT "tieu_sh> "

/*
 * print_marvin_quote
 * Description: Prints one of Marvin the Paranoid Android's classic lines as a fun built-in response.
 * Parameters: none
 * return nothing
 */
void print_marvin_quote(void) {
    /* A small selection of quotes; pick one at random for variety. */
    const char *quotes[] = {
        "Here I am, brain the size of a planet, and you ask me to change the directory...",
        "I think you ought to know I'm feeling very depressed.",
        "Life? Don't talk to me about life.",
        "This will all end in tears. I just know it.",
        "Do you want me to sit in a corner and rust, or just fall apart where I'm standing?"
    };
    int quote_count = (int)(sizeof(quotes) / sizeof(quotes[0]));
    int index = rand() % quote_count;
    printf("%s\n", quotes[index]);
}

/*
 * is_builtin_command
 * Description: Returns true if the given command name is one of the shell's built-in commands.
 * Parameters: command_name - the first token of the command line
 * return 1 if built-in, 0 otherwise
 */
int is_builtin_command(const char *command_name) {
    return strcmp(command_name, "echo") == 0
        || strcmp(command_name, "pwd") == 0
        || strcmp(command_name, "cd") == 0
        || strcmp(command_name, "exit") == 0
        || strcmp(command_name, "quit") == 0
        || strcmp(command_name, "marvin") == 0;
}

/*
 * execute_echo
 * Description: Implements the echo built-in, including the -n option that suppresses the trailing newline.
 *              Extra credit: supports the -n option.
 * Parameters: argument_list - null-terminated array of arguments (argument_list[0] is "echo")
 *             argument_count - number of arguments including the command name
 * return nothing
 */
void execute_echo(char **argument_list, int argument_count) {
    int start_index = 1;
    int suppress_newline = 0;

    /* Extra credit: handle the -n option (no trailing newline). */
    if (argument_count > 1 && strcmp(argument_list[1], "-n") == 0) {
        suppress_newline = 1;
        start_index = 2;
    }

    /* Print the remaining arguments separated by spaces. */
    for (int index = start_index; index < argument_count; index++) {
        printf("%s", argument_list[index]);
        if (index + 1 < argument_count) {
            printf(" ");
        }
    }

    if (!suppress_newline) {
        printf("\n");
    }
}

/*
 * execute_pwd
 * Description: Prints the current working directory using getcwd.
 * Parameters: none
 * return nothing
 */
void execute_pwd(void) {
    char current_directory[PATH_MAX];
    if (getcwd(current_directory, sizeof(current_directory)) != NULL) {
        printf("%s\n", current_directory);
    } else {
        perror("pwd");
    }
}

/*
 * expand_home_path
 * Description: If the path begins with ~, replace it with the value of HOME. Otherwise return a copy of the original.
 * Parameters: path - the path string supplied by the user
 * return a newly allocated string that must be freed by the caller, or NULL on failure
 */
char *expand_home_path(const char *path) {
    if (path == NULL) {
        return NULL;
    }
    if (path[0] == '~') {
        const char *home = getenv("HOME");
        if (home == NULL) {
            home = "/";
        }
        size_t length = strlen(home) + strlen(path); /* ~ is one character */
        char *expanded = malloc(length);
        if (expanded == NULL) {
            return NULL;
        }
        snprintf(expanded, length, "%s%s", home, path + 1);
        return expanded;
    }
    return strdup(path);
}

/*
 * execute_cd
 * Description: Changes the current directory. Supports absolute and relative paths, the HOME default, and updates OLDPWD.
 *              Extra credit: relative paths (including . and ..), leading ~ expansion, and setting OLDPWD.
 * Parameters: argument_list - null-terminated array of arguments
 *             argument_count - number of arguments
 * return nothing
 */
void execute_cd(char **argument_list, int argument_count) {
    char previous_directory[PATH_MAX];
    /* Remember the current directory so we can store it in OLDPWD (extra credit). */
    if (getcwd(previous_directory, sizeof(previous_directory)) == NULL) {
        perror("cd");
        return;
    }

    const char *target = NULL;
    char *expanded = NULL;

    if (argument_count == 1) {
        /* No argument: change to HOME. */
        target = getenv("HOME");
        if (target == NULL) {
            fprintf(stderr, "cd: HOME not set\n");
            return;
        }
    } else {
        /* Expand leading ~ if present. */
        expanded = expand_home_path(argument_list[1]);
        if (expanded == NULL) {
            perror("cd");
            return;
        }
        target = expanded;
    }

    if (chdir(target) != 0) {
        perror("cd");
    } else {
        /* Extra credit: successfully changed directory; record the previous one in OLDPWD. */
        if (setenv("OLDPWD", previous_directory, 1) != 0) {
            perror("setenv OLDPWD");
        }
    }

    free(expanded);
}

/*
 * find_executable_in_path
 * Description: Searches the directories listed in the PATH environment variable for an executable with the given name.
 * Parameters: command_name - the program name to locate
 *             result_path - buffer that receives the full path on success (must be at least PATH_MAX bytes)
 * return 1 if found, 0 otherwise
 */
int find_executable_in_path(const char *command_name, char *result_path) {
    const char *path_environment = getenv("PATH");
    if (path_environment == NULL) {
        path_environment = "/bin:/usr/bin";
    }

    /* strtok modifies its argument, so work on a copy. */
    char *path_copy = strdup(path_environment);
    if (path_copy == NULL) {
        return 0;
    }

    char *directory = strtok(path_copy, ":");
    int found = 0;

    while (directory != NULL) {
        snprintf(result_path, PATH_MAX, "%s/%s", directory, command_name);
        if (access(result_path, X_OK) == 0) {
            found = 1;
            break;
        }
        directory = strtok(NULL, ":");
    }

    free(path_copy);
    return found;
}

/*
 * execute_external_command
 * Description: Forks a child process and uses execv to run an external utility, searching PATH when necessary.
 * Parameters: argument_list - null-terminated argument vector
 * return nothing
 */
void execute_external_command(char **argument_list) {
    pid_t process_id = fork();

    if (process_id < 0) {
        perror("fork");
        return;
    }

    if (process_id == 0) {
        /* Child process. */
        char full_path[PATH_MAX];
        const char *command_name = argument_list[0];

        /* If the command contains a slash, treat it as a path and do not search PATH. */
        if (strchr(command_name, '/') != NULL) {
            execv(command_name, argument_list);
            perror(command_name);
            exit(127);
        }

        /* Otherwise search the PATH. */
        if (find_executable_in_path(command_name, full_path)) {
            execv(full_path, argument_list);
            perror(command_name);
            exit(127);
        }

        /* Not found anywhere. */
        fprintf(stderr, "%s: command not found\n", command_name);
        exit(127);
    }

    /* Parent process waits for the child to finish. */
    int status;
    if (waitpid(process_id, &status, 0) < 0) {
        perror("waitpid");
    }
}

/*
 * execute_command
 * Description: Dispatches a parsed command to either a built-in handler or the external execution path.
 * Parameters: argument_list - null-terminated argument vector
 *             argument_count - number of arguments
 * return nothing
 */
void execute_command(char **argument_list, int argument_count) {
    if (argument_count == 0 || argument_list[0] == NULL) {
        return;
    }

    const char *command_name = argument_list[0];

    if (strcmp(command_name, "exit") == 0 || strcmp(command_name, "quit") == 0) {
        /* Extra credit: quit does the same thing as exit. */
        exit(0);
    } else if (strcmp(command_name, "echo") == 0) {
        execute_echo(argument_list, argument_count);
    } else if (strcmp(command_name, "pwd") == 0) {
        execute_pwd();
    } else if (strcmp(command_name, "cd") == 0) {
        execute_cd(argument_list, argument_count);
    } else if (strcmp(command_name, "marvin") == 0) {
        /* Extra credit / customization: amusing built-in that prints a Marvin quote. */
        print_marvin_quote();
    } else {
        execute_external_command(argument_list);
    }
}

/*
 * parse_and_execute_line
 * Description: Tokenizes one input line and executes the resulting command if it is not blank or a comment.
 * Parameters: input_line - the raw line read from the user (may contain a trailing newline)
 * return nothing
 */
void parse_and_execute_line(char *input_line) {
    /* Skip leading whitespace. */
    while (*input_line == ' ' || *input_line == '\t') {
        input_line++;
    }

    /* Ignore completely blank lines. */
    if (*input_line == '\0' || *input_line == '\n') {
        return;
    }

    /* Treat lines that begin with # as comments. */
    if (*input_line == '#') {
        return;
    }

    /* Make a working copy because strtok modifies its input. */
    char *line_copy = strdup(input_line);
    if (line_copy == NULL) {
        perror("strdup");
        return;
    }

    char *argument_list[MAX_ARGUMENTS];
    int argument_count = 0;

    char *token = strtok(line_copy, " \t\n");
    while (token != NULL && argument_count < MAX_ARGUMENTS - 1) {
        argument_list[argument_count++] = token;
        token = strtok(NULL, " \t\n");
    }
    argument_list[argument_count] = NULL;

    if (argument_count > 0) {
        execute_command(argument_list, argument_count);
    }

    free(line_copy);
}

/*
 * main
 * Description: The shell's read-eval-print loop. Prints a prompt, reads a line, and executes it until the user exits.
 * Parameters: argument_count - number of command-line arguments (unused)
 *             argument_values - array of command-line argument strings (unused)
 * return 0 on normal termination
 */
int main(int argument_count, char **argument_values) {
    /* Suppress unused-parameter warnings. */
    (void)argument_count;
    (void)argument_values;

    /* Seed the random number generator for the marvin quotes. */
    srand((unsigned int)getpid());

    char *input_line = NULL;
    size_t buffer_size = 0;

    while (1) {
        printf("%s", SHELL_PROMPT);
        fflush(stdout);

        ssize_t characters_read = getline(&input_line, &buffer_size, stdin);
        if (characters_read < 0) {
            /* End of file or error. Exit cleanly. */
            printf("\n");
            break;
        }

        parse_and_execute_line(input_line);
    }

    free(input_line);
    return 0;
}
