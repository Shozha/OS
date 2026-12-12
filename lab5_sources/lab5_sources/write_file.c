/*
 * write_file.c — ввод символов с клавиатуры и запись их в файл.
 * Имя файла передаётся первым аргументом командной строки.
 * Ввод и запись выполняются только функциями fgetc()/fputc().
 * Завершение ввода — комбинация Ctrl-F (код 0x06).
 * Контролируются ошибки открытия, чтения, записи и закрытия файла.
 */
#include <stdio.h>

#define CTRL_F 6                /* код комбинации Ctrl-F (ACK) */

int main(int argc, char *argv[])
{
    FILE *f;
    int c;

    if (argc != 2) {
        fprintf(stderr, "Использование: %s имя_файла\n", argv[0]);
        return 1;
    }
    f = fopen(argv[1], "w");            /* контроль открытия */
    if (f == NULL) {
        perror(argv[1]);
        return 1;
    }
    printf("Введите текст, по окончании нажмите Ctrl-F и Enter.\n");

    while ((c = fgetc(stdin)) != EOF) {
        if (c == CTRL_F)                /* признак конца ввода */
            break;
        if (fputc(c, f) == EOF) {       /* контроль записи */
            perror("fputc");
            fclose(f);
            return 1;
        }
    }
    if (ferror(stdin)) {                /* контроль чтения */
        perror("stdin");
        fclose(f);
        return 1;
    }
    if (fclose(f) != 0) {               /* контроль закрытия */
        perror("fclose");
        return 1;
    }
    printf("Ввод завершён, файл %s записан.\n", argv[1]);
    return 0;
}
