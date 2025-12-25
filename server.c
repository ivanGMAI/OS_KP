#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <signal.h>
#include "common.h"

#define SECRET "APPLE"

typedef struct {
    int to_server;
    int from_server;
    pid_t pid;
    int alive;
} Client;

Client clients[MAX_PLAYERS];
int player_count;
int current_turn = 0;

/* ===== CLIENT ===== */
void client_process(int read_fd, int write_fd, int id) {
    char guess[WORD_LEN + 1];
    char cmd[16];

    while (1) {
        if (read(read_fd, cmd, sizeof(cmd)) <= 0)
            exit(0);

        if (strcmp(cmd, "YOUR_TURN") == 0) {
            printf("[Player %d] Enter guess (or exit): ", id + 1);
            fflush(stdout);

            scanf("%5s", guess);

            if (strcmp(guess, "exit") == 0) {
                write(write_fd, "EXIT", 5);
                exit(0);
            }

            write(write_fd, guess, WORD_LEN + 1);
        }
    }
}

/* ===== HELPERS ===== */
int alive_players() {
    int c = 0;
    for (int i = 0; i < player_count; i++)
        if (clients[i].alive) c++;
    return c;
}

int next_alive(int cur) {
    int i = cur;
    do {
        i = (i + 1) % player_count;
    } while (!clients[i].alive);
    return i;
}

/* ===== SERVER ===== */
int main() {
    printf("Enter number of players (2-%d): ", MAX_PLAYERS);
    scanf("%d", &player_count);

    if (player_count < 2) player_count = 2;
    if (player_count > MAX_PLAYERS) player_count = MAX_PLAYERS;

    int c2s[MAX_PLAYERS][2];
    int s2c[MAX_PLAYERS][2];

    for (int i = 0; i < player_count; i++) {
        pipe(c2s[i]);
        pipe(s2c[i]);

        pid_t pid = fork();

        if (pid == 0) {
            close(c2s[i][0]);
            close(s2c[i][1]);
            client_process(s2c[i][0], c2s[i][1], i);
            exit(0);
        }

        clients[i].pid = pid;
        clients[i].to_server = c2s[i][0];
        clients[i].from_server = s2c[i][1];
        clients[i].alive = 1;

        close(c2s[i][1]);
        close(s2c[i][0]);
    }

    printf("\n=== GAME STARTED (%d players) ===\n", player_count);

    char guess[WORD_LEN + 1];
    Result res;

    while (1) {
        write(clients[current_turn].from_server, "YOUR_TURN", 10);

        int n = read(clients[current_turn].to_server, guess, WORD_LEN + 1);

        if (n <= 0 || strcmp(guess, "EXIT") == 0) {
            printf("[Server] Player %d left the game\n", current_turn + 1);
            clients[current_turn].alive = 0;

            if (alive_players() == 1) {
                for (int i = 0; i < player_count; i++)
                    if (clients[i].alive)
                        printf("\n🏆 PLAYER %d WINS (others left)\n", i + 1);
                break;
            }

            current_turn = next_alive(current_turn);
            continue;
        }

        calculate_result(SECRET, guess, &res);

        printf("[Server] Player %d guessed %s → Bulls: %d\n",
               current_turn + 1, guess, res.bulls);

        if (res.win) {
            printf("\n🎉 PLAYER %d WINS! WORD = %s\n",
                   current_turn + 1, SECRET);
            break;
        }

        current_turn = next_alive(current_turn);
    }

    for (int i = 0; i < player_count; i++)
        kill(clients[i].pid, SIGKILL);

    while (wait(NULL) > 0);
    return 0;
}
