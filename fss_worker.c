/* fss_worker.c - minimal stub for testing exec from fss_manager */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

char *current_timestamp() {
    static char buf[64];
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, sizeof(buf), "[%Y-%m-%d %H:%M:%S]", tm);
    return buf;
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Stub worker usage: %s <src> <tgt> ALL FULL\n", argv[0]);
        return EXIT_FAILURE;
    }
    printf("%s fss_worker stub: src=%s, tgt=%s, file=%s, op=%s\n",
           current_timestamp(), argv[1], argv[2], argv[3], argv[4]);
    return EXIT_SUCCESS;
}
