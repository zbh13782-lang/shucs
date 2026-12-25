#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <readline/history.h>
#include <readline/readline.h>

enum { MAX_ARGS = 128, MAX_CMDS = 32, MAX_WORD = 8192 };

typedef struct {
    char *argv[MAX_ARGS + 1];
    int argc;
    char *input, *output;
    bool append;
} Command;

typedef struct {
    Command cmds[MAX_CMDS];
    int count;
    bool background;
    char storage[65536];
    size_t used;
} Line;

typedef struct {
    char text[MAX_WORD], pattern[2 * MAX_WORD];
    size_t len, plen;
    bool wildcard;
} Word;

static bool put_char(Word *word, char c, bool quoted) {
    if (word->len == MAX_WORD - 1)
        return false;
    word->text[word->len++] = c;
    // 同一参数里可以同时出现字面星号和通配符。
    if (c == '\\' || (quoted && strchr("*?[]", c)))
        word->pattern[word->plen++] = '\\';
    if (!quoted && (c == '*' || c == '?'))
        word->wildcard = true;
    word->pattern[word->plen++] = c;
    return true;
}

static bool variable(const char **cursor, Word *word, bool quoted) {
    const char *p = *cursor;
    bool braces = *p == '{';
    if (braces)
        p++;
    if (!isalpha((unsigned char)*p) && *p != '_')
        return !braces && put_char(word, '$', quoted);
    const char *start = p;
    while (isalnum((unsigned char)*p) || *p == '_')
        p++;
    if ((braces && *p != '}') || p - start >= MAX_WORD)
        return false;
    char name[MAX_WORD];
    memcpy(name, start, p - start);
    name[p - start] = '\0';
    *cursor = p + braces;
    const char *value = getenv(name);
    if (value)
        for (; *value; value++)
            if (!put_char(word, *value, quoted))
                return false;
    return true;
}

static bool read_word(const char **cursor, Word *word) {
    const char *p = *cursor;
    const char *start = p;
    char quote = 0;
    while (*p && (quote || !strchr(" \t\r\n|<>&", *p))) {
        char c = *p++;
        if (c == quote) {
            quote = 0;
        } else if (!quote && (c == '\'' || c == '"')) {
            quote = c;
        } else if (c == '$' && quote != '\'') {
            if (!variable(&p, word, quote != 0))
                return false;
        } else {
            bool literal = quote != 0;
            if (c == '\\' && quote != '\'' && (!quote || strchr("\"\\$", *p))) {
                if (!*p)
                    return false;
                c = *p++;
                literal = true;
            }
            if (!put_char(word, c, literal))
                return false;
        }
    }
    *cursor = p;
    return !quote && p != start;
}

static bool add_arg(Line *line, Command *cmd, char **path, const char *text) {
    size_t size = strlen(text) + 1;
    if (size > sizeof line->storage - line->used)
        return false;
    char *saved = line->storage + line->used;
    memcpy(saved, text, size);
    line->used += size;
    if (path) {
        *path = saved;
        return true;
    }
    if (cmd->argc == MAX_ARGS)
        return false;
    cmd->argv[cmd->argc++] = saved;
    cmd->argv[cmd->argc] = NULL;
    return true;
}

static bool expand_word(Line *line, Command *cmd, char **path, const Word *word) {
    if (!word->wildcard)
        return add_arg(line, cmd, path, word->text);
    glob_t matches = {0};
    int rc = glob(word->pattern, 0, NULL, &matches);
    bool ok = rc == 0 && (!path || matches.gl_pathc == 1);
    if (rc == GLOB_NOMATCH)
        ok = add_arg(line, cmd, path, word->text);
    else if (ok)
        for (size_t i = 0; ok && i < matches.gl_pathc; i++)
            ok = add_arg(line, cmd, path, matches.gl_pathv[i]);
    globfree(&matches);
    return ok;
}

static bool parse(const char *p, Line *line) {
    Command *cmd = &line->cmds[0];
    for (;;) {
        p += strspn(p, " \t\r\n");
        if (!*p || *p == '&') {
            line->background = *p == '&';
            if (line->background && p[1 + strspn(p + 1, " \t\r\n")])
                return false;
            if (!cmd->argc)
                return !line->count && !cmd->input && !cmd->output && !*p;
            line->count++;
            return true;
        }
        if (*p == '|') {
            if (!cmd->argc || line->count + 1 == MAX_CMDS)
                return false;
            cmd = &line->cmds[++line->count];
            p++;
            continue;
        }
        char **path = NULL;
        if (*p == '<' || *p == '>') {
            char op = *p++;
            path = op == '<' ? &cmd->input : &cmd->output;
            if (*path)
                return false;
            if (op == '>' && *p == '>') {
                cmd->append = true;
                p++;
            }
            p += strspn(p, " \t\r\n");
        }
        Word word = {0};
        if (!read_word(&p, &word) || !expand_word(line, cmd, path, &word))
            return false;
    }
}

static void reap(int sig) {
    int saved = errno;
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0)
        ;
    errno = saved;
}

static bool init_once(void) {
    struct sigaction action = {0};
    action.sa_handler = reap;
    action.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGCHLD, &action, NULL) < 0 ||
        signal(SIGINT, SIG_IGN) == SIG_ERR ||
        signal(SIGQUIT, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return false;
    }
    // 避免预读本应由子进程从标准输入读取的数据。
    return setvbuf(stdin, NULL, _IONBF, 0) == 0;
}

static bool redirect(const char *path, int flags, int target, bool parent) {
    if (!path)
        return true;
    int fd = open(path, flags, 0666);
    if (fd < 0) {
        perror(path);
        return false;
    }
    // 父进程的内建命令只检查文件并保留创建、截断效果。
    if (!parent && fd != target && dup2(fd, target) < 0) {
        perror("dup2");
        close(fd);
        return false;
    }
    if (parent || fd != target)
        close(fd);
    return true;
}

static int change_dir(const Command *cmd) {
    const char *path = cmd->argc == 1 ? getenv("HOME") : cmd->argv[1];
    if (!path || cmd->argc > 2) {
        fprintf(stderr, "cd: expected one directory or HOME\n");
        return 1;
    }
    if (chdir(path) < 0) {
        perror(path);
        return 1;
    }
    char pwd[MAX_WORD];
    if (getcwd(pwd, sizeof pwd))
        setenv("PWD", pwd, 1);
    return 0;
}

static int exit_shell(const Command *cmd, int last) {
    if (cmd->argc == 1)
        exit(last);
    char *end;
    errno = 0;
    long status = strtol(cmd->argv[1], &end, 10);
    if (cmd->argc > 2 || errno || end == cmd->argv[1] || *end) {
        fprintf(stderr, "exit: expected one integer\n");
        return 2;
    }
    exit((unsigned char)status);
}

static int run_command(const Command *cmd, bool parent, int last) {
    const char *name = cmd->argv[0];
    bool cd = strcmp(name, "cd") == 0;
    bool quit = strcmp(name, "exit") == 0;
    bool wait_all = strcmp(name, "wait") == 0;
    if (parent && !cd && !quit && !wait_all)
        return -1;

    int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
    if (!redirect(cmd->input, O_RDONLY, STDIN_FILENO, parent) ||
        !redirect(cmd->output, flags, STDOUT_FILENO, parent))
        return 1;
    if (cd)
        return change_dir(cmd);
    if (quit)
        return exit_shell(cmd, last);
    if (wait_all) {
        while (waitpid(-1, NULL, 0) > 0 || errno == EINTR)
            ;
        return 0;
    }
    execvp(name, cmd->argv);
    int status = errno == ENOENT ? 127 : 126;
    perror(name);
    return status;
}

static void connect_fd(int fd, int target) {
    if (fd == target)
        return;
    if (fd < 0 || dup2(fd, target) < 0) {
        perror("connect");
        _exit(1);
    }
    close(fd);
}

static int wait_for(pid_t pid) {
    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR)
            continue;
        perror("waitpid");
        return 1;
    }
    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);
    return WEXITSTATUS(status);
}

static void run_stage(const Line *line, int i, int previous,
                      const int fd[2], const sigset_t *old, int last) {
    if (line->background)
        setpgid(0, 0);
    signal(SIGINT, SIG_DFL);
    signal(SIGQUIT, SIG_DFL);
    sigprocmask(SIG_SETMASK, old, NULL);
    if (previous >= 0)
        connect_fd(previous, STDIN_FILENO);
    else if (line->background && !line->cmds[i].input)
        connect_fd(open("/dev/null", O_RDONLY), STDIN_FILENO);
    if (fd[1] >= 0) {
        close(fd[0]);
        connect_fd(fd[1], STDOUT_FILENO);
    }
    _exit(run_command(&line->cmds[i], false, last));
}

static int execute(const Line *line, int last) {
    if (line->count == 1 && !line->background) {
        int result = run_command(&line->cmds[0], true, last);
        if (result >= 0)
            return result;
    }

    // 避免信号处理函数提前回收前台进程。
    sigset_t mask, old;
    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);
    sigprocmask(SIG_BLOCK, &mask, &old);

    pid_t pids[MAX_CMDS];
    int n = 0, previous = -1;
    for (int i = 0; i < line->count; i++) {
        int fd[2] = {-1, -1};
        if (i + 1 < line->count && pipe(fd) < 0) {
            perror("pipe");
            break;
        }
        pid_t pid = fork();
        if (pid == 0)
            run_stage(line, i, previous, fd, &old, last);

        if (previous >= 0)
            close(previous);
        if (fd[1] >= 0)
            close(fd[1]);
        previous = fd[0];
        if (pid < 0) {
            perror("fork");
            break;
        }
        pids[n++] = pid;
    }
    if (previous >= 0)
        close(previous);

    int status = 0;
    if (n != line->count) {
        for (int i = 0; i < n; i++)
            kill(pids[i], SIGKILL);
        status = 1;
    } else if (line->background) {
        printf("[background] %ld\n", (long)pids[n - 1]);
        fflush(stdout);
    } else {
        for (int i = 0; i < n; i++)
            status = wait_for(pids[i]);
    }
    sigprocmask(SIG_SETMASK, &old, NULL);
    return status;
}

static char *read_command(bool interactive) {
    if (interactive) {
        char *s = readline("myshell$ ");
        if (s && s[strspn(s, " \t")])
            add_history(s);
        return s;
    }
    char *s = NULL;
    size_t size = 0;
    if (getline(&s, &size, stdin) >= 0)
        return s;
    free(s);
    return NULL;
}

int main(void) {
    if (!init_once())
        return 1;
    bool interactive = isatty(STDIN_FILENO);
    if (interactive)
        using_history();
    int last = 0;
    char *input;
    while ((input = read_command(interactive)) != NULL) {
        Line line = {0};
        bool ok = parse(input, &line);
        free(input);
        if (!ok) {
            fputs("myshell: syntax error or expansion limit\n", stderr);
            last = 2;
            continue;
        }
        if (line.count)
            last = execute(&line, last);
    }
    if (interactive) {
        putchar('\n');
        clear_history();
    }
    return ferror(stdin) ? 1 : last;
}
