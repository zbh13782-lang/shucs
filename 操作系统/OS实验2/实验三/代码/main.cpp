#include <algorithm>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

enum Policy { FIFO, LRU, Clock, OPT, Stamp, Enhanced };
const string names[] = {"FIFO", "LRU", "Clock", "OPT", "LRU-TS", "Clock+"};
struct Access {
    int page;
    bool write;
};
struct Frame {
    int page, last, next;
    bool ref, dirty;
};
struct Result {
    int faults = 0, backs = 0;
};

// 逆序扫描，next[i] 表示本页下一次出现的位置，n 表示不再访问。
vector<int> future(const vector<Access> &a) {
    int n = int(a.size());
    vector<int> next(n, n);
    unordered_map<int, int> pos;
    for (int i = n - 1; i >= 0; --i) {
        auto it = pos.find(a[i].page);
        if (it != pos.end()) next[i] = it->second;
        pos[a[i].page] = i;
    }
    return next;
}

int clockVictim(vector<Frame> &m, int &hand, bool enhanced) {
    int k = int(m.size());
    for (;;) {
        // 改进型先找未访问的干净页，此轮保留访问位。
        if (enhanced) {
            for (int i = 0; i < k; ++i) {
                int j = (hand + i) % k;
                if (!m[j].ref && !m[j].dirty) {
                    hand = (j + 1) % k;
                    return j;
                }
            }
        }
        // 基础型只看访问位；改进型此时剩下的未访问页都是脏页。
        for (int i = 0; i < k; ++i) {
            int j = hand;
            hand = (hand + 1) % k;
            if (!m[j].ref) return j;
            m[j].ref = false;
        }
    }
}

int victim(Policy p, vector<Frame> &m, int &hand) {
    if (p == FIFO || p == LRU) return 0;
    if (p == Clock || p == Enhanced) return clockVictim(m, hand, p == Enhanced);
    int best = 0;
    for (int j = 1; j < int(m.size()); ++j) {
        if (p == Stamp && m[j].last < m[best].last) best = j;
        if (p == OPT && m[j].next > m[best].next) best = j;
    }
    return best;
}

void show(Policy p, int step, Access a, bool miss, int out,
          const vector<Frame> &m, int hand, Result r) {
    cout << names[p] << '\t' << step << '\t' << a.page << (a.write ? 'W' : 'R')
         << '\t' << (miss ? "缺页" : "命中") << '\t'
         << (out < 0 ? "-" : to_string(out)) << "\t[";
    for (int j = 0; j < int(m.size()); ++j) {
        const Frame &f = m[j];
        if (j) cout << ' ';
        if ((p == Clock || p == Enhanced) && j == hand) cout << '>';
        cout << f.page;
        if (p == Clock || p == Enhanced) cout << ':' << f.ref << f.dirty;
        if (p == Stamp) cout << '@' << f.last;
    }
    cout << "]\t" << r.faults << '\t' << r.backs << '\n';
}

Result simulate(Policy p, const vector<Access> &a, int k, bool trace) {
    vector<int> next;
    if (p == OPT) next = future(a);
    vector<Frame> m;
    Result r;
    int hand = 0;
    for (int i = 0; i < int(a.size()); ++i) {
        int j = 0, out = -1;
        while (j < int(m.size()) && m[j].page != a[i].page) ++j;
        bool miss = j == int(m.size());
        Frame f{a[i].page, i + 1, p == OPT ? next[i] : 0, true, a[i].write};
        if (!miss) {
            // 再读一个脏页不会消除尚未写回的修改。
            f.dirty |= m[j].dirty;
        } else {
            ++r.faults;
            if (int(m.size()) == k) {
                j = victim(p, m, hand);
                out = m[j].page;
                r.backs += m[j].dirty;
            }
        }
        if (j == int(m.size())) m.push_back(f);
        else if (p == LRU || (p == FIFO && miss)) {
            m.erase(m.begin() + j);
            m.push_back(f);
        } else m[j] = f;
        if (trace) show(p, i + 1, a[i], miss, out, m, hand, r);
    }
    return r;
}

int number(const string &s) {
    int x;
    istringstream input(s);
    if (!(input >> noskipws >> x) || !input.eof() ||
        s.front() == '+' || x < 0)
        throw runtime_error("请输入非负整数");
    return x;
}

string token() {
    string s;
    if (!(cin >> s)) throw runtime_error("输入不完整");
    return s;
}

// 页号可带 R/W 后缀，省略时按读访问处理。
vector<Access> readPages(int n) {
    vector<Access> a;
    for (int i = 0; i < n; ++i) {
        string s = token();
        char c = s.back();
        bool w = c == 'W' || c == 'w';
        if (w || c == 'R' || c == 'r') s.pop_back();
        a.push_back({number(s), w});
    }
    return a;
}

double rate(int faults, int n) {
    return n ? 100.0 * faults / n : 0.0;
}

void compareAll(const vector<Access> &a, int k, const string &mode) {
    int n = int(a.size());
    vector<Result> results;
    vector<double> times;
    bool bench = mode == "--bench";
    bool trace = mode == "--trace" || mode.empty();
    if (mode.empty())
        cout << "R 读，W 写；> 指针，页号:访问位修改位，@ 最近访问步号\n"
                "算法\t步号\t访问\t结果\t淘汰\t内存\t累计缺页\t写回\n";
    for (Policy p : {FIFO, LRU, Clock, OPT, Stamp, Enhanced}) {
        Result result;
        vector<double> us;
        // 计时包含 OPT 预处理，排除输入解析和逐步输出。
        for (int i = 0; i < (bench ? 9 : 1); ++i) {
            auto start = chrono::steady_clock::now();
            result = simulate(p, a, k, trace);
            auto dt = chrono::steady_clock::now() - start;
            us.push_back(chrono::duration<double, micro>(dt).count());
        }
        sort(us.begin(), us.end());
        times.push_back(us[us.size() / 2]);
        results.push_back(result);
    }
    if (mode == "--trace") return;
    cout << "算法\t页框\t访问\t缺页\t缺页率\t写回";
    if (bench) cout << "\t中位数(us)";
    cout << '\n' << fixed << setprecision(2);
    for (int j = 0; j < 6; ++j) {
        Result r = results[j];
        cout << names[j] << '\t' << k << '\t' << n << '\t' << r.faults
             << '\t' << rate(r.faults, n) << "%\t" << r.backs;
        if (bench) cout << '\t' << times[j];
        cout << '\n';
    }
}

int main(int argc, char **argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (argc > 2 || (mode != "" && mode != "--summary" &&
                     mode != "--trace" && mode != "--bench")) {
        cerr << "用法：./paging [--summary|--trace|--bench]\n";
        return 2;
    }
    try {
        if (mode.empty()) cout << "序列长度：";
        int n = number(token());
        if (mode.empty()) cout << "页面序列（空格分隔，如 1 2W 3R）：";
        auto pages = readPages(n);
        if (mode.empty()) cout << "物理页框数：";
        int k = number(token());
        if (!k) throw runtime_error("页框数必须为正整数");
        compareAll(pages, k, mode);
    } catch (const runtime_error &e) {
        cerr << "输入错误：" << e.what() << '\n';
        return 1;
    }
}
