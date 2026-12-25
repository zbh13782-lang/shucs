#include <algorithm>
#include <array>
#include <bitset>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
using namespace std;

constexpr int B = 16, N = 16, Files = 8, Handles = 4;
struct File {
    string name;
    bool linked = false;
    int first = -1, blocks = 0, size = 0;
};
struct OpenFile {
    int slot = -1, pos = 0;
};

array<array<char, B>, N> disk;
bitset<N> used;
array<int, N> linkTo;
array<File, Files> dir;
array<OpenFile, Handles> opened;

void init_system() {
    disk = {};
    used.reset();
    linkTo.fill(-1);
    dir = {};
    opened = {};
    cout << "初始化完成：" << N << " 块，每块 " << B << " 字节，"
         << "目录 " << Files << " 项，打开表 " << Handles << " 项\n";
}

int findFile(const string &name) {
    for (int i = 0; i < Files; ++i)
        if (dir[i].name == name) return i;
    return -1;
}

int handleOf(int slot) {
    for (int i = 0; i < Handles; ++i)
        if (opened[i].slot == slot) return i;
    return -1;
}

int freeBlock() {
    for (int i = 0; i < N; ++i)
        if (!used[i]) return i;
    throw runtime_error("磁盘空间不足");
}

void create_file(const string &name, const string &type) {
    if (type != "seq" && type != "link") throw runtime_error("结构应为 seq 或 link");
    if (name.size() > 19 || name.find('/') != string::npos ||
        name == "." || name == "..") throw runtime_error("文件名无效");
    if (findFile(name) >= 0) throw runtime_error("文件名重复");
    int slot = findFile("");
    if (slot < 0) throw runtime_error("目录已满");
    int b = freeBlock();
    dir[slot] = {name, type == "link", b, 1, 0};
    used.set(b);
    cout << "已创建 " << name << "，起始块 " << b << '\n';
}

void open_file(int slot) {
    if (handleOf(slot) >= 0) throw runtime_error("文件已打开");
    int h = handleOf(-1);
    if (h < 0) throw runtime_error("打开文件表已满");
    opened[h] = {slot, 0};
    cout << "已打开 " << dir[slot].name << "，句柄 " << h << '\n';
}

OpenFile &entry(int h) {
    if (h < 0 || h >= Handles || opened[h].slot < 0)
        throw runtime_error("无效句柄");
    return opened[h];
}

void close_file(int h) {
    entry(h) = {};
    cout << "已关闭 " << h << '\n';
}

int successor(const File &f, int b) {
    return f.linked ? linkTo[b] : b + 1;
}

int blockAt(const File &f, int index) {
    if (!f.linked) return f.first + index;
    int b = f.first;
    while (index-- > 0) b = linkTo[b];
    return b;
}

void delete_file(int slot) {
    if (handleOf(slot) >= 0) throw runtime_error("请先关闭文件");
    File &f = dir[slot];
    int b = f.first;
    for (int i = 0; i < f.blocks; ++i) {
        int next = successor(f, b);
        used.reset(b);
        linkTo[b] = -1;
        disk[b].fill(0);
        b = next;
    }
    cout << "已删除 " << f.name << "，回收 " << f.blocks << " 块\n";
    f = {};
}

void extend(File &f, int end) {
    int need = (end + B - 1) / B;
    if (need <= f.blocks) return;
    // 先检查所有待分配块，避免写到一半才发现空间不足。
    if (need - f.blocks > N - int(used.count()))
        throw runtime_error("磁盘空间不足");
    if (!f.linked) {
        for (int i = f.first + f.blocks; i < f.first + need; ++i)
            if (i >= N || used[i]) throw runtime_error("无连续空闲块");
    }
    int last = blockAt(f, f.blocks - 1);
    while (f.blocks < need) {
        int b = f.linked ? freeBlock() : last + 1;
        used.set(b);
        if (f.linked) linkTo[last] = b;
        last = b;
        ++f.blocks;
    }
}

void write_file(int h, const string &text) {
    OpenFile &o = entry(h);
    File &f = dir[o.slot];
    if (text.size() > size_t(N * B - o.pos)) throw runtime_error("磁盘空间不足");
    int end = o.pos + int(text.size());
    extend(f, end);
    int b = blockAt(f, o.pos / B);
    for (char c : text) {
        disk[b][o.pos % B] = c;
        if (++o.pos % B == 0) b = successor(f, b);
    }
    // 从中间覆盖时保留后面的原有内容。
    f.size = max(f.size, end);
    cout << "写入 " << text.size() << " 字节，位置 " << o.pos
         << "，长度 " << f.size << '\n';
}

void read_file(int h, int count) {
    OpenFile &o = entry(h);
    const File &f = dir[o.slot];
    if (count < 0) throw runtime_error("读取长度无效");
    int n = min(count, f.size - o.pos);
    string data;
    if (n > 0) {
        int b = blockAt(f, o.pos / B);
        for (int i = 0; i < n; ++i) {
            data += disk[b][o.pos % B];
            if (++o.pos % B == 0) b = successor(f, b);
        }
    }
    cout << "读取 " << n << " 字节，位置 " << o.pos << "：" << data << '\n';
}

void seek_file(int h, int pos) {
    OpenFile &o = entry(h);
    if (pos < 0 || pos > dir[o.slot].size) throw runtime_error("位置越界");
    o.pos = pos;
    cout << "位置 " << pos << '\n';
}

void list_files() {
    cout << "NAME                TYPE  SIZE  FD  BLOCKS\n";
    for (int i = 0; i < Files; ++i) {
        const File &f = dir[i];
        if (f.name.empty()) continue;
        int h = handleOf(i);
        cout << left << setw(20) << f.name << setw(6) << (f.linked ? "link" : "seq")
             << setw(6) << f.size << setw(4) << (h < 0 ? "-" : to_string(h));
        int b = f.first;
        for (int j = 0; j < f.blocks; ++j) {
            cout << (j ? "->" : "") << b;
            b = successor(f, b);
        }
        cout << '\n';
    }
    cout << "空闲块 " << N - used.count() << "/" << N << '\n';
}

void help() {
    cout << "create 文件名 seq|link   open 文件名   close 句柄   delete 文件名\n"
            "write 句柄 文本   read 句柄 字节数   seek 句柄 偏移量   ls   help   exit\n";
}

template<class... T>
void args(istringstream &in, T &...values) {
    string extra;
    if (!(in >> ... >> values) || in >> extra) throw runtime_error("参数错误");
}

void execute(const string &cmd, istringstream &in) {
    int h, n;
    string name, type;
    if (cmd == "create") {
        args(in, name, type);
        create_file(name, type);
    } else if (cmd == "open" || cmd == "delete") {
        args(in, name);
        int slot = findFile(name);
        if (slot < 0) throw runtime_error("文件不存在");
        if (cmd == "open") open_file(slot);
        else delete_file(slot);
    } else if (cmd == "close") {
        args(in, h);
        close_file(h);
    } else if (cmd == "write") {
        string text;
        char sep;
        if (!(in >> h) || !in.get(sep) || (sep != ' ' && sep != '\t') ||
            !getline(in, text)) throw runtime_error("缺少句柄或文本");
        write_file(h, text);
    } else if (cmd == "read" || cmd == "seek") {
        args(in, h, n);
        if (cmd == "read") read_file(h, n);
        else seek_file(h, n);
    } else if (cmd == "ls" || cmd == "help") {
        args(in);
        if (cmd == "ls") list_files();
        else help();
    } else throw runtime_error("未知命令，请输入 help");
}

int main() {
    init_system();
    help();
    string line, cmd;
    while (cout << "fs> " && getline(cin, line)) {
        istringstream in(line);
        if (!(in >> cmd)) continue;
        try {
            if (cmd == "exit") {
                args(in);
                break;
            }
            execute(cmd, in);
        } catch (const runtime_error &e) {
            cout << "错误：" << e.what() << '\n';
        }
    }
}
