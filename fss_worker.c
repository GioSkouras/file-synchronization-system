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
    printf("EXEC_REPORT_START\n");
    printf("STATUS: SUCCESS\n");
    printf("DETAILS: stub test OK\n");
    printf("EXEC_REPORT_END\n");
    return 0;
}
