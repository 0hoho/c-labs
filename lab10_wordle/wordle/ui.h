#ifndef UI_H
#define UI_H

#include "game.h"
#include "stats.h"

// Пункты главного меню
enum MenuItem {
    MENU_PLAY = 1,
    MENU_STATS = 2,
    MENU_RULES = 3,
    MENU_NICK = 4,
    MENU_EXIT = 5,
    MENU_INVALID,   // введено не число или такого пункта нет
    MENU_EOF        // ввод закончился (Ctrl+D)
};

// Определяет, нужны ли цвета: они выключаются, если задана переменная окружения NO_COLOR.
// Вызывать один раз в начале программы.
void ui_init(void);

// Рисует главное меню. nick == NULL означает гостя.
void ui_print_menu(const char *nick);

// Спрашивает пункт меню и возвращает его.
enum MenuItem ui_read_menu(void);

// Правила игры.
void ui_print_rules(void);

// Расшифровка цветов плиток.
void ui_print_legend(void);

// Сетка попыток и клавиатура. Рисуется заново после каждой догадки.
void ui_print_game(const struct Game *game);

// Итог партии: победа или поражение (с загаданным словом).
void ui_print_result(const struct Game *game);

// Таблица рекордов. current - игрок, строку которого нужно выделить (может быть NULL).
void ui_print_stats(const struct Stats *stats, const struct Player *current);

#endif
