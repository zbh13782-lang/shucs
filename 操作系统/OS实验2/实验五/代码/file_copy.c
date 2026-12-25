#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static int parse_size(const char *s, off_t *value)
{
    char *end;
    if (*s < '0' || *s > '9') return -1;
    errno = 0;
    intmax_t n = strtoimax(s, &end, 10);
    if (errno || *end || (off_t)n != n) return -1;
    *value = (off_t)n;
    return 0;
}

static int transfer(int src, int dst, off_t left)
{
    char buf[1024];
    while (left > 0) {
        size_t size = left < (off_t)sizeof buf ? (size_t)left : sizeof buf;
        ssize_t n = read(src, buf, size);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) { perror("read"); return 1; }
        if (n == 0) { fputs("Unexpected end of file\n", stderr); return 1; }

        // 一次 write 可能只写入缓冲区的一部分。
        ssize_t done = 0;
        while (done < n) {
            ssize_t m = write(dst, buf + done, (size_t)(n - done));
            if (m < 0 && errno == EINTR) continue;
            if (m == 0) errno = EIO;
            if (m <= 0) { perror("write"); return 1; }
            done += m;
        }
        left -= n;
    }
    return 0;
}

static int copy_to(int src, int dst, const struct stat *info, off_t count)
{
    struct stat target;
    if (fstat(dst, &target) < 0) { perror("fstat destination"); return 1; }
    if (!S_ISREG(target.st_mode)) {
        fputs("Destination must be a regular file\n", stderr);
        return 1;
    }
    // 硬链接路径不同，必须在截断前比较设备号和 inode。
    if (info->st_dev == target.st_dev && info->st_ino == target.st_ino) {
        fputs("Source and destination are the same file\n", stderr);
        return 1;
    }
    if (ftruncate(dst, 0) < 0) { perror("ftruncate"); return 1; }
    if (transfer(src, dst, count)) return 1;
    if (fchmod(dst, info->st_mode & 0777) < 0) { perror("fchmod"); return 1; }
    return 0;
}

static int copy_from(int src, const char *path, off_t offset, off_t *count)
{
    struct stat info;
    if (fstat(src, &info) < 0) { perror("fstat source"); return 1; }
    if (!S_ISREG(info.st_mode)) {
        fputs("Source must be a regular file\n", stderr);
        return 1;
    }
    if (*count < 0) *count = info.st_size;
    if (offset > info.st_size || *count > info.st_size - offset) {
        fputs("Range exceeds source size\n", stderr);
        return 1;
    }
    if (lseek(src, offset, SEEK_SET) < 0) { perror("lseek"); return 1; }
    int dst = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK, 0600);
    if (dst < 0) { perror("open destination"); return 1; }
    int status = copy_to(src, dst, &info, *count);
    if (close(dst) < 0) { perror("close destination"); return 1; }
    return status;
}

int main(int argc, char **argv)
{
    off_t offset = 0, count = -1;
    if ((argc != 3 && argc != 5) ||
        (argc == 5 && (parse_size(argv[3], &offset) || parse_size(argv[4], &count)))) {
        fprintf(stderr, "Usage: %s SRC DST [OFFSET COUNT]\n", argv[0]);
        return 2;
    }
    int src = open(argv[1], O_RDONLY | O_NONBLOCK);
    if (src < 0) { perror("open source"); return 1; }
    int status = copy_from(src, argv[2], offset, &count);
    if (close(src) < 0) { perror("close source"); return 1; }
    if (!status) puts("File copy success!");
    return status;
}
