#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

void run_team(int team_id, Config config, int pieces[]) {
    int pipes[config.members - 1][2];

    for (int i = 0; i < config.members - 1; i++) {
        if (pipe(pipes[i]) == -1) {
            printf("Pipe failed\n");
            exit(1);
        }
    }

    for (int i = 0; i < config.members; i++) {
        pid_t pid = fork();

        if (pid == 0) {
            srand(time(NULL) ^ getpid());

            int fatigue = 0;   // fatigue for this member process

            for (int piece_index = 0; piece_index < config.pieces; piece_index++) {
                int piece;

                int effective_min = config.min_delay + fatigue;

		if (effective_min > config.max_delay) {
		    effective_min = config.max_delay;
		}

		int delay = effective_min +
			    rand() % (config.max_delay - effective_min + 1);

                if (i == 0) {
                    piece = pieces[piece_index];

                    sleep(delay);

                    write(pipes[0][1], &piece, sizeof(int));

                    printf("Team %d Member 0 sent piece %d (delay %d sec, fatigue %d)\n",
                           team_id, piece, delay, fatigue);
                    fflush(stdout);
                }
                else if (i == config.members - 1) {
                    read(pipes[i - 1][0], &piece, sizeof(int));

                    sleep(delay);

                    printf("Team %d Sink Member %d received piece %d (delay %d sec, fatigue %d)\n",
                           team_id, i, piece, delay, fatigue);
                    fflush(stdout);
                }
                else {
                    read(pipes[i - 1][0], &piece, sizeof(int));

                    sleep(delay);

                    write(pipes[i][1], &piece, sizeof(int));

                    printf("Team %d Member %d passed piece %d (delay %d sec, fatigue %d)\n",
                           team_id, i, piece, delay, fatigue);
                    fflush(stdout);
                }

                fatigue++;
            }

            exit(0);
        }
    }

    for (int i = 0; i < config.members - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    for (int i = 0; i < config.members; i++) {
        wait(NULL);
    }
}

int main() {
    Config config;

    FILE *file = fopen("config.txt", "r");

    if (file == NULL) {
        printf("Error: cannot open config.txt\n");
        return 1;
    }

    fscanf(file, "members=%d\n", &config.members);
    fscanf(file, "pieces=%d\n", &config.pieces);
    fscanf(file, "min_delay=%d\n", &config.min_delay);
    fscanf(file, "max_delay=%d\n", &config.max_delay);
    fscanf(file, "wins_to_end=%d\n", &config.wins_to_end);

    fclose(file);

    printf("Members: %d\n", config.members);
    printf("Pieces: %d\n", config.pieces);
    printf("Delay: %d - %d\n", config.min_delay, config.max_delay);
    printf("Wins to end: %d\n", config.wins_to_end);

    srand(time(NULL));

    int pieces[config.pieces];

    for (int i = 0; i < config.pieces; i++) {
        pieces[i] = i + 1;
    }

    for (int i = config.pieces - 1; i > 0; i--) {
        int j = rand() % (i + 1);

        int temp = pieces[i];
        pieces[i] = pieces[j];
        pieces[j] = temp;
    }

    printf("First 20 random serial numbers:\n");

    for (int i = 0; i < 20 && i < config.pieces; i++) {
        printf("%d ", pieces[i]);
    }

    printf("\n");

    pid_t team0 = fork();

    if (team0 == 0) {
        run_team(0, config, pieces);
        exit(0);
    }

    pid_t team1 = fork();

    if (team1 == 0) {
        run_team(1, config, pieces);
        exit(0);
    }

    wait(NULL);
    wait(NULL);

    return 0;
}
