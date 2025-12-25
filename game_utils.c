#include "common.h"
#include <string.h>

void calculate_result(const char *secret, const char *guess, Result *res) {
    res->bulls = 0;

    for (int i = 0; i < WORD_LEN; i++) {
        if (secret[i] == guess[i])
            res->bulls++;
    }

    res->win = (res->bulls == WORD_LEN);
}
