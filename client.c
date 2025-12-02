#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 55000
#define BUFFER_SIZE 2048

static void die(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

static void send_line(int fd, const char *line) {
    size_t len = strlen(line);
    if (send(fd, line, len, 0) == -1) {
        die("send");
    }
}

static void send_json(int fd, const char *fmt, ...) {
    char buffer[BUFFER_SIZE];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer) - 2, fmt, args);
    va_end(args);
    strncat(buffer, "\n", sizeof(buffer) - strlen(buffer) - 1);
    send_line(fd, buffer);
}

static int read_line(int fd, char *out, size_t out_sz) {
    size_t pos = 0;
    while (pos + 1 < out_sz) {
        char c;
        ssize_t n = recv(fd, &c, 1, 0);
        if (n == 0) {
            return 0;
        } else if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (c == '\n') {
            break;
        }
        out[pos++] = c;
    }
    out[pos] = '\0';
    return (int)pos;
}

static int parse_int_field(const char *json, const char *key, int *out) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    const char *loc = strstr(json, pattern);
    if (!loc)
        return 0;
    loc += strlen(pattern);
    *out = atoi(loc);
    return 1;
}

static int parse_string_field(const char *json, const char *key, char *out, size_t out_sz) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
    const char *loc = strstr(json, pattern);
    if (!loc)
        return 0;
    loc += strlen(pattern);
    const char *end = strchr(loc, '"');
    if (!end)
        return 0;
    size_t len = (size_t)(end - loc);
    if (len >= out_sz)
        len = out_sz - 1;
    strncpy(out, loc, len);
    out[len] = '\0';
    return 1;
}

static int parse_bool_field(const char *json, const char *key, int *out) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    const char *loc = strstr(json, pattern);
    if (!loc)
        return 0;
    loc += strlen(pattern);
    if (strncmp(loc, "true", 4) == 0) {
        *out = 1;
    } else if (strncmp(loc, "false", 5) == 0) {
        *out = 0;
    } else {
        return 0;
    }
    return 1;
}

static void print_banner(void) {
    const char *reset = "\033[0m";
    const char *cyan = "\033[36m";
    const char *yellow = "\033[33m";
    printf("\n%s███████ ██    ██ ███████ ███████ ███████ %s\n", cyan, reset);
    printf("%s██      ██    ██ ██      ██      ██      %s\n", cyan, reset);
    printf("%s█████   ██    ██ █████   █████   ███████ %s   WELCOME TO %sGUESS-GUESS!%s\n",
           cyan, reset, yellow, reset);
    printf("%s██      ██    ██ ██      ██           ██ %s   Guess letters, crack the word, have fun!\n",
           cyan, reset);
    printf("%s██       ██████  ███████ ███████ ███████ %s\n\n", cyan, reset);
}

static int prompt_yes_no(const char *prompt) {
    char line[16];
    while (1) {
        printf("%s (y/n): ", prompt);
        if (!fgets(line, sizeof(line), stdin)) {
            return 0;
        }
        if (line[0] == 'y' || line[0] == 'Y')
            return 1;
        if (line[0] == 'n' || line[0] == 'N')
            return 0;
        printf("Please enter y or n.\n");
    }
}

static void prompt_turn(int sock_fd) {
    char letter_input[16];
    char word_input[BUFFER_SIZE];
    while (1) {
        printf("Guess a letter: ");
        if (!fgets(letter_input, sizeof(letter_input), stdin)) {
            exit(0);
        }
        if (strlen(letter_input) > 0 && letter_input[strlen(letter_input) - 1] == '\n') {
            letter_input[strlen(letter_input) - 1] = '\0';
        }
        if (strlen(letter_input) == 1 && isalpha(letter_input[0])) {
            break;
        }
        printf("Please enter a single alphabetic character.\n");
    }

    printf("Optional full word/phrase guess (press Enter to skip): ");
    if (!fgets(word_input, sizeof(word_input), stdin)) {
        exit(0);
    }
    if (strlen(word_input) > 0 && word_input[strlen(word_input) - 1] == '\n') {
        word_input[strlen(word_input) - 1] = '\0';
    }

    send_json(sock_fd,
              "{\"op\":\"TURN\",\"letter\":\"%c\",\"word\":\"%s\"}",
              tolower(letter_input[0]), word_input);
}

int main(int argc, char *argv[]) {
    const char *host = "127.0.0.1";
    int port = PORT;
    if (argc >= 2) {
        host = argv[1];
    }
    if (argc >= 3) {
        port = atoi(argv[2]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Invalid port: %s\n", argv[2]);
            return 1;
        }
    }

    printf("Connecting to %s:%d ...\n", host, port);

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        die("socket");
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) <= 0) {
        die("inet_pton");
    }
    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        die("connect");
    }

    char buffer[BUFFER_SIZE];

    // initial welcome
    print_banner();
    if (read_line(sock_fd, buffer, sizeof(buffer)) > 0) {
        printf("%s\n", buffer);
    }

    char username[64];
    printf("Enter username: ");
    if (!fgets(username, sizeof(username), stdin)) {
        return 0;
    }
    if (strlen(username) > 0 && username[strlen(username) - 1] == '\n') {
        username[strlen(username) - 1] = '\0';
    }

    send_json(sock_fd, "{\"op\":\"HELLO\",\"user\":\"%s\"}", username);

    printf("Do you want to create a room or join? (c/j): ");
    char choice[8];
    if (!fgets(choice, sizeof(choice), stdin)) {
        return 0;
    }
    int room_id = 0;
    if (choice[0] == 'c' || choice[0] == 'C') {
        send_json(sock_fd, "{\"op\":\"CREATE_ROOM\"}");
    } else {
        printf("Enter room id to join: ");
        char room_buf[32];
        if (!fgets(room_buf, sizeof(room_buf), stdin)) {
            return 0;
        }
        room_id = atoi(room_buf);
        send_json(sock_fd, "{\"op\":\"JOIN_ROOM\",\"room\":%d}", room_id);
    }

    while (1) {
        int n = read_line(sock_fd, buffer, sizeof(buffer));
        if (n == 0) {
            printf("Server closed connection.\n");
            break;
        } else if (n < 0) {
            perror("recv");
            break;
        }

        if (strstr(buffer, "\"type\":\"ERROR\"")) {
            char msg[256];
            if (parse_string_field(buffer, "message", msg, sizeof(msg))) {
                printf("Error: %s\n", msg);
            } else {
                printf("%s\n", buffer);
            }
            continue;
        }

        if (strstr(buffer, "\"type\":\"INFO\"") || strstr(buffer, "\"type\":\"WELCOME\"") ||
            strstr(buffer, "\"type\":\"ROOM_CREATED\"") || strstr(buffer, "\"type\":\"ROOM_JOINED\"") ||
            strstr(buffer, "\"type\":\"PONG\"")) {
            printf("%s\n", buffer);
            continue;
        }

        if (strstr(buffer, "\"type\":\"GAME_START\"")) {
            int len = 0;
            char category[128] = {0};
            char hint[256] = {0};
            parse_int_field(buffer, "word_length", &len);
            parse_string_field(buffer, "category", category, sizeof(category));
            parse_string_field(buffer, "hint", hint, sizeof(hint));
            printf("\n=== GAME START ===\n");
            printf("Category : %s\n", category);
            printf("Hint     : %s\n", hint);
            printf("Word len : %d\n", len);
            printf("Guesses  : 3 letter turns\n\n");
            continue;
        }

        if (strstr(buffer, "\"type\":\"TURN\"")) {
            int your_turn = 0;
            int guesses_left = 0;
            int letters_found = 0;
            int opp_letters = 0;
            int opp_guess = 0;
            char progress[BUFFER_SIZE] = {0};
            parse_bool_field(buffer, "your_turn", &your_turn);
            parse_int_field(buffer, "guesses_left", &guesses_left);
            parse_int_field(buffer, "letters_found", &letters_found);
            parse_int_field(buffer, "opponent_letters", &opp_letters);
            parse_int_field(buffer, "opponent_guesses_left", &opp_guess);
            parse_string_field(buffer, "progress", progress, sizeof(progress));
            printf("\n--- TURN UPDATE ---\n");
            printf("Your letters   : %d\n", letters_found);
            printf("Word guesses   : %d left\n", guesses_left);
            printf("Your progress  : %s\n", progress);
            printf("Opponent found : %d letters\n", opp_letters);
            printf("Opponent word guesses : %d left\n", opp_guess);
            if (your_turn) {
                printf("It's your turn!\n");
                prompt_turn(sock_fd);
            } else {
                printf("Waiting for opponent...\n");
            }
            continue;
        }

        if (strstr(buffer, "\"type\":\"RESULT\"")) {
            char result[32];
            char progress[BUFFER_SIZE];
            int guesses_left = 0;
            parse_string_field(buffer, "result", result, sizeof(result));
            parse_string_field(buffer, "progress", progress, sizeof(progress));
            parse_int_field(buffer, "guesses_left", &guesses_left);
            printf("\nLetter guess %s.\nProgress: %s\nGuesses left: %d\n", result, progress,
                   guesses_left);
            continue;
        }

        if (strstr(buffer, "\"type\":\"OPPONENT_UPDATE\"")) {
            int letters = 0, guesses = 0;
            parse_int_field(buffer, "opponent_letters", &letters);
            parse_int_field(buffer, "opponent_guesses_left", &guesses);
            printf("\nOpponent progress: %d letters found, %d guesses left.\n", letters, guesses);
            continue;
        }

        if (strstr(buffer, "\"type\":\"WORD_RESULT\"")) {
            char result[32];
            parse_string_field(buffer, "result", result, sizeof(result));
            printf("Word guess %s.\n", result);
            continue;
        }

        if (strstr(buffer, "\"type\":\"GAME_OVER\"")) {
            char status[16];
            char word[BUFFER_SIZE];
            int you = 0, opp = 0;
            int your_wins = 0, opp_wins = 0;
            parse_string_field(buffer, "status", status, sizeof(status));
            parse_string_field(buffer, "word", word, sizeof(word));
            parse_int_field(buffer, "your_letters", &you);
            parse_int_field(buffer, "opponent_letters", &opp);
            parse_int_field(buffer, "your_wins", &your_wins);
            parse_int_field(buffer, "opponent_wins", &opp_wins);
            printf("\n=== GAME OVER ===\n");
            printf("Result   : %s\n", status);
            printf("Word     : %s\n", word);
            printf("You      : %d letters\n", you);
            printf("Opponent : %d letters\n", opp);
            printf("Score    : You %d - %d Opponent\n\n", your_wins, opp_wins);

            if (prompt_yes_no("Play another round?")) {
                send_json(sock_fd, "{\"op\":\"REMATCH\"}");
                printf("Waiting for opponent to agree...\n");
                continue;
            } else {
                printf("Thanks for playing!\n");
                break;
            }
        }

        // fallback
        printf("%s\n", buffer);
    }

    close(sock_fd);
    return 0;
}
