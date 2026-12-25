#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s PATH [PATH ...]\n", argv[0]);
        return 2;
    }

    int status = 0;
    for (int i = 1; i < argc; ++i) {
        struct stat buf;
        if (lstat(argv[i], &buf) < 0) {
            perror(argv[i]);
            status = 1;
            continue;
        }

        printf("%s dev=%u %u", argv[i],
               major(buf.st_dev), minor(buf.st_dev));
        if (S_ISCHR(buf.st_mode) || S_ISBLK(buf.st_mode)) {
            const char *type = S_ISCHR(buf.st_mode) ? "character" : "block";
            printf(" (%s)rdev=%u %u", type,
                   major(buf.st_rdev), minor(buf.st_rdev));
        }
        putchar('\n');
    }
    return status;
}
