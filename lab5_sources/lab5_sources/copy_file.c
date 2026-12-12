/*
 * copy_file.c — копирование одного файла в другой с сохранением
 * прав доступа. Имена файлов передаются аргументами командной
 * строки. Копирование выполняется только посимвольными функциями
 * getc()/putc(). Контролируются ошибки открытия, чтения, записи
 * и закрытия обоих файлов.
 */
#include <stdio.h>
#include <sys/stat.h>

int main(int argc, char *argv[])
{
    FILE *fin, *fout;
    struct stat st;
    int c;

    if (argc != 3) {
        fprintf(stderr, "Использование: %s источник приёмник\n", argv[0]);
        return 1;
    }
    fin = fopen(argv[1], "r");          /* контроль открытия источника */
    if (fin == NULL) {
        perror(argv[1]);
        return 1;
    }
    fout = fopen(argv[2], "w");         /* контроль открытия приёмника */
    if (fout == NULL) {
        perror(argv[2]);
        fclose(fin);
        return 1;
    }
    if (stat(argv[1], &st) != 0) {      /* чтение атрибутов источника */
        perror("stat");
        fclose(fin);
        fclose(fout);
        return 1;
    }
    if (chmod(argv[2], st.st_mode & 07777) != 0) {   /* перенос прав */
        perror("chmod");
        fclose(fin);
        fclose(fout);
        return 1;
    }
    while ((c = getc(fin)) != EOF)      /* посимвольное копирование */
        if (putc(c, fout) == EOF) {     /* контроль записи */
            perror("putc");
            fclose(fin);
            fclose(fout);
            return 1;
        }
    if (ferror(fin)) {                 /* контроль чтения */
        perror("getc");
        fclose(fin);
        fclose(fout);
        return 1;
    }
    if (fclose(fin) != 0) {            /* контроль закрытия источника */
        perror("fclose");
        fclose(fout);
        return 1;
    }
    if (fclose(fout) != 0) {           /* контроль закрытия приёмника */
        perror("fclose");
        return 1;
    }
    return 0;
}
