#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io.h"
#include "stats.h"

void stats_init(struct Stats *stats) {
    stats->count = 0;
    stats->skipped = 0;
}

int nick_normalize(const char *input, char *out) {
    if (strlen(input) != NICK_LEN) {
        return 0;
    }
    for (int i = 0; i < NICK_LEN; i++) {
        char c = input[i];
        if (c >= 'a' && c <= 'z') {
            c = c - 'a' + 'A';   // в верхний регистр
        }
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) {
            return 0;
        }
        out[i] = c;
    }
    out[NICK_LEN] = '\0';
    return 1;
}

// В файле ник обязан быть уже в верхнем регистре
static int nick_is_valid_in_file(const char *nick) {
    char normalized[NICK_LEN + 1];
    return nick_normalize(nick, normalized) && strcmp(nick, normalized) == 0;
}

struct Player *stats_find(struct Stats *stats, const char *nick) {
    for (int i = 0; i < stats->count; i++) {
        if (strcmp(stats->players[i].nick, nick) == 0) {
            return &stats->players[i];
        }
    }
    return NULL;
}

struct Player *stats_add(struct Stats *stats, const char *nick) {
    if (stats->count == MAX_PLAYERS) {
        return NULL;
    }
    struct Player *player = &stats->players[stats->count];
    stats->count++;

    snprintf(player->nick, sizeof(player->nick), "%s", nick);
    player->played = 0;
    player->wins = 0;
    player->streak = 0;
    player->best_streak = 0;
    return player;
}

void player_record_result(struct Player *player, int won) {
    player->played++;
    if (won) {
        player->wins++;
        player->streak++;
        if (player->streak > player->best_streak) {
            player->best_streak = player->streak;
        }
    } else {
        player->streak = 0;
    }
}

// Разбирает строку файла в игрока. Возвращает 1, если строка корректна.
static int parse_player(const char *line, struct Player *player) {
    char nick[8];   // читаем до 7 символов, чтобы заметить слишком длинный ник
    int played, wins, streak, best;
    char extra;

    // %9d - не больше 9 цифр, чтобы число точно поместилось в int.
    // Шестая переменная (%c) нужна только для проверки: если она прочиталась,
    // в строке есть лишнее после пяти полей.
    int n = sscanf(line, "%7s %9d %9d %9d %9d %c", nick, &played, &wins, &streak, &best, &extra);
    if (n != 5) {
        return 0;   // не хватает полей, вместо числа буквы или в конце мусор
    }
    if (!nick_is_valid_in_file(nick)) {
        return 0;
    }
    if (played < 0 || wins < 0 || streak < 0 || best < 0) {
        return 0;
    }
    // Числа должны быть согласованы: побед не больше игр, серия не больше лучшей и т.д.
    if (wins > played || best > wins || streak > best) {
        return 0;
    }

    // длина ника уже проверена (ровно NICK_LEN символов), поэтому копируем без опаски
    memcpy(player->nick, nick, NICK_LEN);
    player->nick[NICK_LEN] = '\0';
    player->played = played;
    player->wins = wins;
    player->streak = streak;
    player->best_streak = best;
    return 1;
}

enum StatsLoad stats_load(struct Stats *stats, const char *path) {
    stats_init(stats);

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return STATS_NO_FILE;
    }

    char line[256];
    enum ReadStatus status;
    while ((status = read_line(f, line, sizeof(line))) != READ_EOF) {
        if (status == READ_OK && line[strspn(line, " \t")] == '\0') {
            continue;   // пустая строка
        }

        struct Player player;
        if (status == READ_TOO_LONG ||
            !parse_player(line, &player) ||
            stats_find(stats, player.nick) != NULL ||   // такой ник уже был
            stats->count == MAX_PLAYERS) {
            stats->skipped++;
            continue;
        }
        stats->players[stats->count] = player;
        stats->count++;
    }
    fclose(f);
    return STATS_LOADED;
}

int stats_save(const struct Stats *stats, const char *path) {
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        return 0;
    }
    for (int i = 0; i < stats->count; i++) {
        const struct Player *p = &stats->players[i];
        fprintf(f, "%s %d %d %d %d\n", p->nick, p->played, p->wins, p->streak, p->best_streak);
    }
    // fclose тоже может вернуть ошибку (например, на диске кончилось место)
    return fclose(f) == 0;
}

// Функция сравнения для qsort: возвращает отрицательное число, если a должен идти раньше b
static int compare_players(const void *a, const void *b) {
    const struct Player *pa = a;
    const struct Player *pb = b;

    if (pa->wins != pb->wins) {
        return pb->wins - pa->wins;         // больше побед - выше
    }
    if (pa->played != pb->played) {
        return pa->played - pb->played;     // при равенстве меньше партий - выше
    }
    return strcmp(pa->nick, pb->nick);
}

int stats_sorted(const struct Stats *stats, struct Player *out) {
    memcpy(out, stats->players, stats->count * sizeof(struct Player));
    qsort(out, stats->count, sizeof(struct Player), compare_players);
    return stats->count;
}
