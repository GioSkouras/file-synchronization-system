#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>

#define BUF_SIZE 8192
#define MAX_ERRORS 128 //just a number
static char *errors[MAX_ERRORS]; // array of error messages
static int   err_count = 0;

// Function to print a report in the required format
static void print_report(const char *status, const char *details) {
    printf("EXEC_REPORT_START\n");
    printf("STATUS: %s\n", status);
    printf("DETAILS: %s\n", details);
    printf("ERRORS:\n");
    for (int i = 0; i < err_count; i++) {
        printf("- %s\n", errors[i]);
    }
    printf("EXEC_REPORT_END\n");
}

// Function to copy a file from source to destination
static int copy_file(const char *source, const char *destination) {
    FILE *src_file = fopen(source, "rb");
    if (!src_file) {
        if (err_count < MAX_ERRORS) {
            errors[err_count++] = strdup("Could not open source file");
        }
        return -1;
    }

    FILE *dst_file = fopen(destination, "wb");
    if (!dst_file) {
        if (err_count < MAX_ERRORS) {
            errors[err_count++] = strdup("Could not open destination file");
        }
        fclose(src_file);
        return -1;
    }

    char buffer[BUF_SIZE];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, BUF_SIZE, src_file)) > 0) {
        if (fwrite(buffer, 1, bytes_read, dst_file) != bytes_read) {
            if (err_count < MAX_ERRORS) {
                errors[err_count++] = strdup("Error writing to destination file");
            }
            fclose(src_file);
            fclose(dst_file);
            return -1;
        }
    }

    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int main(int argc, char **argv) {

    err_count = 0;

    // Check for correct number of arguments
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <source> <destination> <file|ALL> <FULL|ADDED|MODIFIED|DELETED>\n", argv[0]);
        return 1;
    }

    // Parse arguments
    const char *source_dir = argv[1];
    const char *destination_dir = argv[2];
    const char *file_name = argv[3];
    const char *operation = argv[4];
    int files_copied = 0;

    // Handle the "FULL" operation
    if (strcmp(operation, "FULL") == 0) {
        DIR *dir = opendir(source_dir);
        if (!dir) {
            fprintf(stderr, "Error: Could not open source directory %s\n", source_dir);
            print_report("ERROR", "Cannot open source directory");
            return 1;
        }

        struct dirent *entry;
        struct stat file_stat;
        char src_path[PATH_MAX], dst_path[PATH_MAX];

        // Iterate through directory entries
        while ((entry = readdir(dir))) {
            // Skip hidden files and directories (found it)
            if (entry->d_name[0] == '.') continue;

            // Construct full paths for source and destination
            snprintf(src_path, sizeof(src_path), "%s/%s", source_dir, entry->d_name);
            snprintf(dst_path, sizeof(dst_path), "%s/%s", destination_dir, entry->d_name);

            // Check if the source is a regular file
            if (stat(src_path, &file_stat) != 0 || !S_ISREG(file_stat.st_mode)) continue;

            // Attempt to copy the file
            if (copy_file(src_path, dst_path) == 0) {
                files_copied++;
            } else {
                if (err_count < MAX_ERRORS) {
                    errors[err_count++] = strdup("Error copying file");
                }

            }
        }

        closedir(dir);

        // Prepare and print the report
        char details[64];
        snprintf(details, sizeof(details), "%d files copied", files_copied);
        print_report(files_copied > 0 ? "SUCCESS" : "ERROR", details);

    } else if (strcmp(operation, "ADDED") == 0 || strcmp(operation, "MODIFIED") == 0) {
        // Handle "ADDED" or "MODIFIED" operations
        char src_path[PATH_MAX], dst_path[PATH_MAX];
        snprintf(src_path, sizeof(src_path), "%s/%s", source_dir, file_name);
        snprintf(dst_path, sizeof(dst_path), "%s/%s", destination_dir, file_name);

        if (copy_file(src_path, dst_path) == 0) {
            print_report("SUCCESS", "1 file processed");
        } else {
            if (err_count < MAX_ERRORS) {
                errors[err_count++] = strdup("Error copying file");
            }
            fprintf(stderr, "Error: Failed to copy file %s\n", src_path);
            print_report("ERROR", "Failed to copy file");
        }

    } else if (strcmp(operation, "DELETED") == 0) {
        // Handle "DELETED" operation
        char dst_path[PATH_MAX];
        snprintf(dst_path, sizeof(dst_path), "%s/%s", destination_dir, file_name);

        if (unlink(dst_path) == 0) {
            print_report("SUCCESS", "1 file deleted");
        } else {
            if (err_count < MAX_ERRORS) {
                errors[err_count++] = strdup("Error deleting file");
            }
            fprintf(stderr, "Error: Failed to delete file %s\n", dst_path);
            print_report("ERROR", "Failed to delete file");
        }

    } else {
        // Handle unknown operations
        if (err_count < MAX_ERRORS) {
            errors[err_count++] = strdup("Unknown operation");
        }
        fprintf(stderr, "Error: Unknown operation %s\n", operation);
        print_report("ERROR", "Unknown operation");
    }

    return 0;
}







// #include <stdio.h>
// #include <stdlib.h>
// #include <time.h>

// char *current_timestamp() {
//     static char buf[64];
//     time_t t = time(NULL);
//     struct tm *tm = localtime(&t);
//     strftime(buf, sizeof(buf), "[%Y-%m-%d %H:%M:%S]", tm);
//     return buf;
// }

// int main(int argc, char *argv[]) {
//     printf("EXEC_REPORT_START\n");
//     printf("STATUS: SUCCESS\n");
//     printf("DETAILS: stub test OK\n");
//     printf("EXEC_REPORT_END\n");
//     return 0;
// }
