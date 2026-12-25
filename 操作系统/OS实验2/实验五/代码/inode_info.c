#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdio.h>
#include <sys/stat.h>

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s PATH\n", argv[0]);
        return 2;
    }
    struct stat info;
    if (stat(argv[1], &info) < 0) {
        perror("stat");
        return 1;
    }
    printf("File Inode Number: %ju\n", (uintmax_t)info.st_ino);
    printf("File Type & Permissions (oct): %jo\n", (uintmax_t)info.st_mode);
    printf("Hard Link Count: %ju\n", (uintmax_t)info.st_nlink);
    printf("Owner UID: %ju\n", (uintmax_t)info.st_uid);
    printf("Owner GID: %ju\n", (uintmax_t)info.st_gid);
    printf("File Size: %jd bytes\n", (intmax_t)info.st_size);
    return 0;
}
