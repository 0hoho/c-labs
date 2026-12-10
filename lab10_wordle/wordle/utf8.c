#include "utf8.h"

// Русская буква в UTF-8 занимает 2 байта:
//   А..П = D0 90..D0 9F   Р..Я = D0 A0..D0 AF   (заглавные)
//   а..п = D0 B0..D0 BF   р..я = D1 80..D1 8F   (строчные)
// "ё" и "Ё" лежат отдельно (D1 91 и D0 81), поэтому сюда не попадают.

// Возвращает номер буквы 0..31 или -1, если с адреса s не начинается
// русская буква. Вызывать можно только если *s != '\0'.
static int decode_letter(const char *s) {
    unsigned char b0 = (unsigned char)s[0];
    unsigned char b1 = (unsigned char)s[1];

    if (b0 == 0xD0) {
        if (b1 >= 0x90 && b1 <= 0xAF) {
            return b1 - 0x90;   // А..Я -> 0..31
        }
        if (b1 >= 0xB0 && b1 <= 0xBF) {
            return b1 - 0xB0;   // а..п -> 0..15
        }
    } else if (b0 == 0xD1) {
        if (b1 >= 0x80 && b1 <= 0x8F) {
            return 16 + (b1 - 0x80);   // р..я -> 16..31
        }
    }
    return -1;
}

int utf8_parse_letters(const char *s, int *out, int max) {
    int count = 0;

    while (*s != '\0') {
        int letter = decode_letter(s);
        if (letter < 0) {
            return -1;
        }
        if (count < max) {
            out[count] = letter;
        }
        count++;
        s += 2;   // буква заняла 2 байта
    }
    return count;
}

void utf8_put_letter(int letter, char *out) {
    if (letter < 16) {
        out[0] = (char)0xD0;
        out[1] = (char)(0xB0 + letter);
    } else {
        out[0] = (char)0xD1;
        out[1] = (char)(0x80 + (letter - 16));
    }
    out[2] = '\0';
}
