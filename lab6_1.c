/*
 * Лабораторная работа 6 "Процессы в ОС Linux"
 * Задание 1 (основное).
 *
 * Программа создаёт два дочерних процесса с помощью двух вызовов fork().
 * Родитель и оба потомка выводят свой pid, pid родительского процесса
 * и текущее время в формате "часы : минуты : секунды : миллисекунды".
 * Затем в родительском процессе выполняется команда "ps -x" (через system()).
 *
 * Компиляция:  gcc lab6_1.c -o lab6_1
 * Запуск:      ./lab6_1
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <time.h>

/* Печатает одну строку: кто это, pid, ppid и время ЧЧ:ММ:СС:мс */
void print_info(const char *who)
{
    struct timeval tv;   /* tv.tv_sec - секунды, tv.tv_usec - микросекунды */
    struct tm *tm;

    gettimeofday(&tv, NULL);     /* текущее время с микросекундами */
    tm = localtime(&tv.tv_sec);  /* раскладываем на часы/минуты/секунды */

    printf("%s: pid=%d, ppid=%d, время %02d:%02d:%02d:%03d\n",
           who, getpid(), getppid(),
           tm->tm_hour, tm->tm_min, tm->tm_sec, (int)(tv.tv_usec / 1000));
    fflush(stdout);   /* сразу показать строку (важно рядом с fork) */
}

int main(void)
{
    pid_t pid;

    print_info("Родитель до fork");

    /* ---------- первый fork(): рождается потомок 1 ---------- */
    pid = fork();
    if (pid == -1) {           /* fork не удался */
        perror("fork");
        exit(1);
    }
    if (pid == 0) {            /* 0 => этот код выполняет ПОТОМОК 1 */
        print_info("Потомок 1");
        sleep(2);              /* живём 2 сек, чтобы попасть в ps -x */
        exit(0);
    }

    /* ---------- второй fork(): рождается потомок 2 ---------- */
    pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(1);
    }
    if (pid == 0) {            /* этот код выполняет ПОТОМОК 2 */
        print_info("Потомок 2");
        sleep(2);
        exit(0);
    }

    /* ---------- сюда доходит только РОДИТЕЛЬ ---------- */
    print_info("Родитель после fork");

    system("ps -x");           /* список процессов; потомки ещё живы (спят) */

    wait(NULL);                /* ждём завершения потомка 1 */
    wait(NULL);                /* ждём завершения потомка 2 */
    printf("Родитель: оба потомка завершились.\n");
    return 0;
}
