#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <iomanip>
using namespace std;
using Matrix = vector<vector<int>>;

// 判断两个资源向量是否逐项满足 a<=b。
bool enough(const vector<int>& a, const vector<int>& b) {
    for (int j = 0; j < (int)a.size(); j++)
        if (a[j] > b[j]) return false;
    return true;
}

void printVector(const vector<int>& v) {
    cout << '(';
    for (int j = 0; j < (int)v.size(); j++) cout << (j ? "," : "") << v[j];
    cout << ')';
}

// 保存各进程的资源信息；行表示进程，列表示资源类别。
class Banker {
public:
    Matrix Max, Allocation, Need;    // 最大需求、已经占有、还需要的资源
    vector<int> Available;          // 当前可用资源
    vector<bool> Finished;          // 进程是否已经结束
    bool GuideFormat = false;      // 单资源示例使用指导书规定的表格
    int Step = 0;                  // 分配、等待、释放等操作的自然序号
    Banker(vector<int> available, Matrix maximum, Matrix allocation);
    bool check(vector<int>& sequence) const;
    string request(int pid, vector<int> r, int policy);
    bool release(int pid, vector<int> r);
    bool finish(int pid, bool early = false);
    void printAction(int pid, const vector<int>& claim, const string& result,
                     const vector<int>& sequence = {});
    void show() const;
};

// 初始化矩阵，检查维数、非负数和最大需求，再求 Need=Max-Allocation。
Banker::Banker(vector<int> available, Matrix maximum, Matrix allocation)
    : Max(maximum), Allocation(allocation), Available(available) {
    int n = (int)Max.size(), m = (int)Available.size();
    if (!n || !m || (int)Allocation.size() != n)
        throw invalid_argument("invalid matrix size");
    vector<int> total = Available;
    for (int x : Available) if (x < 0) throw invalid_argument("negative available");
    for (int i = 0; i < n; i++) {
        if ((int)Max[i].size() != m || (int)Allocation[i].size() != m)
            throw invalid_argument("invalid row size");
        for (int j = 0; j < m; j++) {
            if (Allocation[i][j] < 0 || Max[i][j] < Allocation[i][j])
                throw invalid_argument("invalid allocation or maximum");
            total[j] += Allocation[i][j];
        }
    }
    Need = Max;
    for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) {
        if (Max[i][j] > total[j]) throw invalid_argument("maximum exceeds total");
        Need[i][j] -= Allocation[i][j];
    }
    Finished.assign(n, false);
}

// 安全性检查只在副本上进行，返回能否完成所有进程，并给出一条安全序列。
bool Banker::check(vector<int>& sequence) const {
    vector<int> work = Available;
    vector<bool> done = Finished;
    sequence.clear();
    bool progress = true;
    while (progress) {
        progress = false;
        for (int i = 0; i < (int)Max.size(); i++) {
            if (!done[i] && enough(Need[i], work)) {
                for (int j = 0; j < (int)work.size(); j++) work[j] += Allocation[i][j];
                done[i] = true;
                sequence.push_back(i);
                progress = true;
            }
        }
    }
    return all_of(done.begin(), done.end(), [](bool x) { return x; });
}

// policy: 0直接分配，1银行家算法，2按资源编号递增申请。
// 返回 GRANTED、WAIT、UNSAFE、ORDER_REJECT 或 INVALID；被拒绝时不改变矩阵。
string Banker::request(int pid, vector<int> r, int policy) {
    if (pid < 0 || pid >= (int)Max.size() || r.size() != Available.size() ||
        policy < 0 || policy > 2 || Finished[pid]) {
        printAction(pid,r,"INVALID"); return "INVALID";
    }
    for (int j = 0; j < (int)r.size(); j++) {
        if (r[j] < 0 || r[j] > Need[pid][j]) {
            printAction(pid,r,"INVALID"); return "INVALID";
        }
    }
    if (policy == 2) {
        int highest = -1;
        for (int j = 0; j < (int)r.size(); j++)
            if (Allocation[pid][j] > 0) highest = j;
        for (int j = 0; j < (int)r.size(); j++) if (r[j] > 0) {
            // 每类所需资源一次申请齐；未取得低编号需求前，不准申请高编号。
            bool ordered = j > highest && r[j] == Need[pid][j];
            for (int k = 0; k < j; k++) if (Need[pid][k] > r[k]) ordered = false;
            if (!ordered) { printAction(pid,r,"ORDER_REJECT"); return "ORDER_REJECT"; }
        }
    }
    if (!enough(r, Available)) { printAction(pid,r,"WAIT"); return "WAIT"; }
    for (int j = 0; j < (int)r.size(); j++) {
        Available[j] -= r[j]; Allocation[pid][j] += r[j]; Need[pid][j] -= r[j];
    }
    vector<int> sequence;
    if (policy == 1 && !check(sequence)) {
        // 试分配不安全，按相反运算恢复三个资源量。
        for (int j = 0; j < (int)r.size(); j++) {
            Available[j] += r[j]; Allocation[pid][j] -= r[j]; Need[pid][j] += r[j];
        }
        printAction(pid,r,"UNSAFE"); return "UNSAFE";
    }
    printAction(pid,r,"GRANTED",sequence);
    return "GRANTED";
}

// 释放不能超过已占资源；仍在运行的进程将来可以再次申请这部分资源。
bool Banker::release(int pid, vector<int> r) {
    if (pid < 0 || pid >= (int)Max.size() || Finished[pid] || r.size() != Available.size())
        return false;
    for (int j = 0; j < (int)r.size(); j++)
        if (r[j] < 0 || r[j] > Allocation[pid][j]) return false;
    for (int j = 0; j < (int)r.size(); j++) {
        Available[j] += r[j]; Allocation[pid][j] -= r[j]; Need[pid][j] += r[j];
    }
    vector<int> claim = r;
    for (int& x : claim) x = -x;
    printAction(pid,claim,"RELEASED");
    return true;
}

// 默认取得全部需求后结束；序列中的0也可表示提前结束，归还全部资源。
bool Banker::finish(int pid, bool early) {
    if (pid < 0 || pid >= (int)Max.size() || Finished[pid]) return false;
    if (!early) for (int x : Need[pid]) if (x != 0) return false;
    vector<int> returned = Allocation[pid];
    for (int j = 0; j < (int)Available.size(); j++) {
        Available[j] += Allocation[pid][j]; Allocation[pid][j] = 0; Need[pid][j] = 0;
    }
    Finished[pid] = true;
    printAction(pid,returned,"FINISHED");
    return true;
}

// 输出本次操作后的实际状态；不安全请求已经回退，不显示假定占有量。
void Banker::printAction(int pid, const vector<int>& claim, const string& result,
                         const vector<int>& sequence) {
    if (GuideFormat && pid >= 0 && pid < (int)Max.size() && !claim.empty()) {
        int amount = result == "FINISHED" ? 0 : claim[0];
        cout << left << setw(6) << ("(" + to_string(++Step) + ")")
             << right << setw(9) << pid + 1 << setw(9) << amount
             << setw(12) << Allocation[pid][0] << setw(12) << Available[0] << '\n';
        if (result == "GRANTED") cout << "RESOURCE IS ALLOCATED TO PROCESS " << pid + 1;
        else if (result == "WAIT") cout << "THE REMAINDER IS LESS THAN PROCESS " << pid + 1 << " CLAIMS";
        else if (result == "UNSAFE") cout << "IF ALLOCATED,DEADLOCK MAY OCCUR";
        else if (result == "RELEASED") cout << "PROCESS " << pid + 1 << " RELEASES " << -amount << " RESOURCE(S)";
        else if (result == "FINISHED") cout << "PROCESS " << pid + 1 << " HAS FINISHED, RETURN ITS RESOURCE";
        else cout << "INVALID REQUEST FOR PROCESS " << pid + 1;
        cout << '\n';
        return;
    }
    cout << 'P' << pid;
    if (result == "RELEASED") {
        vector<int> amount = claim;
        for (int& x : amount) x = -x;
        cout << " release "; printVector(amount);
    } else if (result == "FINISHED") {
        cout << " FINISH; return "; printVector(claim);
    } else {
        cout << " request "; printVector(claim); cout << " -> " << result;
        if (result == "UNSAFE") cout << " (rolled back)";
        if (result != "GRANTED") { cout << '\n'; return; }
    }
    cout << "; Available="; printVector(Available);
    if (!sequence.empty()) {
        cout << "; safe:";
        for (int id : sequence) cout << " P" << id;
    }
    cout << '\n';
}

void Banker::show() const {
    cout << "Available="; printVector(Available); cout << "\nPID  Max  Allocation  Need  State\n";
    for (int i = 0; i < (int)Max.size(); i++) {
        cout << 'P' << i << "  "; printVector(Max[i]); cout << "  ";
        printVector(Allocation[i]); cout << "  "; printVector(Need[i]);
        cout << (Finished[i] ? "  F\n" : "  W\n");
    }
}

// 用当前未满足的 Request 化简资源图，而不是用银行家算法的最大剩余需求 Need。
// 返回化简后仍占有资源而不能完成的进程；输入矩阵保持不变。
vector<int> detectDeadlock(const Matrix& allocation, const Matrix& request,
                           const vector<int>& available) {
    int n = (int)allocation.size(), m = (int)available.size();
    if (!n || !m || (int)request.size() != n) throw invalid_argument("invalid detection size");
    for (int x : available) if (x < 0) throw invalid_argument("negative available");
    vector<bool> done(n, true);
    for (int i = 0; i < n; i++) {
        if ((int)allocation[i].size() != m || (int)request[i].size() != m)
            throw invalid_argument("invalid detection row");
        for (int j = 0; j < m; j++) {
            if (allocation[i][j] < 0 || request[i][j] < 0)
                throw invalid_argument("negative detection value");
            if (allocation[i][j] > 0) done[i] = false;
        }
    }
    vector<int> work = available;
    bool progress = true;
    while (progress) {
        progress = false;
        for (int i = 0; i < n; i++) if (!done[i] && enough(request[i], work)) {
            for (int j = 0; j < m; j++) work[j] += allocation[i][j];
            done[i] = true; progress = true;
        }
    }
    vector<int> blocked;
    for (int i = 0; i < n; i++) if (!done[i]) blocked.push_back(i);
    return blocked;
}

void printDetection(const Matrix& a, const Matrix& r, const vector<int>& av) {
    cout << "Allocation / Request\n";
    for (int i = 0; i < (int)a.size(); i++) {
        cout << 'P' << i << "  "; printVector(a[i]); cout << " / "; printVector(r[i]); cout << '\n';
    }
    cout << "Available="; printVector(av);
    vector<int> blocked = detectDeadlock(a, r, av);
    if (blocked.empty()) cout << " -> NO DEADLOCK\n";
    else { cout << " -> DEADLOCK:"; for (int p : blocked) cout << " P" << p; cout << '\n'; }
}

// 正数申请，负数释放，0结束；未满足的请求留到下一轮，不跳过它。
void singleDemo(int option, Banker b, const Matrix& script) {
    b.GuideFormat = true;
    b.Step = 0;
    // 指导书OPTION与内部policy分开：0采用避免算法，1不用避免算法。
    int policy = option == 0 ? 1 : 0;
    cout << "\nINPUT:\nOPTION =" << option << '\n';
    for (int i = 0; i < 3; i++) {
        cout << "CLAIM OF PROCESS " << i + 1 << " IS:";
        for (int value : script[i]) cout << ' ' << value;
        cout << '\n';
    }
    for (int i = 0; i < 3; i++)
        cout << "MAXCLAIM OF PROCESS " << i + 1 << " IS: " << b.Max[i][0] << '\n';
    cout << "THE SYSTEM ALLOCATION PROCESS IS AS FOLLOWS:\n"
         << setw(6) << " " << setw(9) << "PROCESS" << setw(9) << "CLAIM"
         << setw(12) << "ALLOCATION" << setw(12) << "REMAINDER" << '\n';
    vector<int> next(3,0);
    int remaining = 3;
    while (remaining > 0) {
        bool progress = false;
        for (int i = 0; i < 3; i++) if (!b.Finished[i]) {
            int event = script[i][next[i]];
            bool accepted;
            if (event > 0) accepted = b.request(i,{event},policy) == "GRANTED";
            else if (event < 0) accepted = b.release(i,{-event});
            else { accepted = b.finish(i,true); if (accepted) --remaining; }
            if (accepted) { ++next[i]; progress = true; }
        }
        if (!progress) {
            Matrix outstanding(3,vector<int>(1,0));
            for (int i = 0; i < 3; i++) if (!b.Finished[i])
                outstanding[i][0] = script[i][next[i]];
            vector<int> blocked = detectDeadlock(b.Allocation,outstanding,b.Available);
            cout << "DEADLOCK OCCURRED. BLOCKED PROCESSES:";
            for (int id : blocked) cout << ' ' << id + 1;
            cout << '\n';
            break;
        }
    }
    if (!remaining) cout << "THE WHOLE WORK IS COMPLETED\n";
    cout << "REMAINDER = " << b.Available[0] << "\n********************************************\n";
}

void multiDemo(Banker b) {
    cout << "\n=== MULTIPLE RESOURCES / BANKER ===\n";
    b.show();
    vector<int> sequence;
    cout << "Initial safe:";
    if (b.check(sequence)) for (int p : sequence) cout << " P" << p;
    cout << '\n';
    b.request(1,{1,0,2},1); b.show();
    b.request(0,{0,2,0},1); b.show();
    b.request(0,{3,0,0},1); // 当前可用不足，需要等待。
    b.request(1,{1,0,0},1); // 超过最大剩余需求，属于非法请求。
    b.request(1,{0,2,0},1); b.finish(1);
    b.show();
}

void orderDemo(Banker plain) {
    Banker ordered = plain;
    cout << "\n=== RESOURCE ORDER R0 < R1 ===\n";
    cout << "Without ordering: P0 holds R0, P1 holds R1; both request the other\n";
    plain.request(0,{1,0},0); plain.request(1,{0,1},0);
    plain.request(0,{0,1},0); plain.request(1,{1,0},0);
    printDetection(plain.Allocation,{{0,1},{1,0}},plain.Available);
    cout << "With ordering: reject skipping R0, then both apply R0 before R1\n";
    ordered.request(0,{1,0},2); ordered.request(1,{0,1},2);
    ordered.request(1,{1,0},2); ordered.request(0,{0,1},2); ordered.finish(0);
    ordered.request(1,{1,0},2); ordered.request(1,{0,1},2); ordered.finish(1);
    cout << "ALL FINISHED; "; ordered.show();
}

void detectionDemo() {
    cout << "\n=== MATRIX DEADLOCK DETECTION ===\n";
    printDetection({{1,0},{0,1}},{{0,1},{1,0}},{0,0});
    printDetection({{1,0},{0,1}},{{0,1},{0,0}},{0,0});
    printDetection({{1,0},{0,1}},{{0,1},{1,0}},{1,0});
    cout << "Unsafe does not mean deadlocked: Need=(1,1), current Request=(0,0)\n";
    Banker b({0},{{2},{2}},{{1},{1}});
    vector<int> sequence;
    cout << "Banker safe=" << (b.check(sequence) ? "YES" : "NO") << '\n';
    printDetection(b.Allocation,{{0},{0}},b.Available);
}

// 手动模式使用同一套多资源初值，可输入请求、释放、查看矩阵和安全序列。
void manualDemo(Banker b) {
    cout << "policy: 0=direct 1=banker\n";
    int policy;
    if (!(cin >> policy) || policy < 0 || policy > 1) return;
    cout << "r pid a b c=request; l pid a b c=release; f pid=finish; s=show; c=check; q=quit\n";
    char command;
    while (cin >> command && command != 'q') {
        if (command == 's') { b.show(); continue; }
        if (command == 'c') {
            vector<int> sequence; bool safe=b.check(sequence);
            cout << (safe ? "SAFE:" : "UNSAFE:");
            for (int p : sequence) cout << " P" << p;
            cout << '\n'; continue;
        }
        int pid;
        if (command != 'r' && command != 'l' && command != 'f') { cout << "INVALID COMMAND\n"; continue; }
        if (!(cin >> pid)) return;
        if (command == 'f') { if (!b.finish(pid)) cout << "CANNOT FINISH\n"; continue; }
        vector<int> r(3);
        if (!(cin >> r[0] >> r[1] >> r[2])) return;
        if (command == 'r') b.request(pid,r,policy);
        else if (!b.release(pid,r)) cout << "INVALID RELEASE\n";
    }
}

// 人工输入单资源示例：三个进程各输入一条以0结束的序列，再输入最大需求。
bool inputSingleDemo() {
    int option;
    cout << "OPTION (0=avoid, 1=direct): ";
    if (!(cin >> option) || option < 0 || option > 1) return false;
    Matrix script(3), maximum(3,vector<int>(1));
    for (int i = 0; i < 3; i++) {
        cout << "CLAIM OF PROCESS " << i + 1 << " (end with 0): ";
        int value;
        do {
            if (!(cin >> value)) return false;
            script[i].push_back(value);
        } while (value != 0);
    }
    for (int i = 0; i < 3; i++) {
        cout << "MAXCLAIM OF PROCESS " << i + 1 << ": ";
        if (!(cin >> maximum[i][0]) || maximum[i][0] < 0 || maximum[i][0] > 10) {
            cout << "ERROR 1: MAXIMUM EXCEEDS SYSTEM RESOURCES\n"; return false;
        }
        long long held = 0;
        for (int value : script[i]) {
            held += value;
            if (held < 0 || held > maximum[i][0]) {
                cout << "ERROR 2: INVALID REQUEST OR RELEASE\n"; return false;
            }
        }
    }
    Banker b({10},maximum,{{0},{0},{0}});
    singleDemo(option,b,script);
    return true;
}

#ifndef LAB_NO_MAIN
int main() {
    // 测试数据直接在main中初始化；各演示使用副本，互不影响。
    Banker single({10}, {{6},{7},{8}}, {{0},{0},{0}});
    Matrix script = {{1,2,3,-1,-1,0},{2,3,1,1,-2,0},{1,2,5,-1,-2,0}};
    Banker multiple({3,3,2},{{7,5,3},{3,2,2},{9,0,2},{2,2,2},{4,3,3}},
                    {{0,1,0},{2,0,0},{3,0,2},{2,1,1},{0,0,2}});
    Banker pair({1,1},{{1,1},{1,1}},{{0,0},{0,0}});
    cout << "Experiment 2: Deadlock observation and avoidance\n"
         << "1 Single/direct  2 Single/banker  3 Multiple/banker\n"
         << "4 Resource ordering  5 Matrix detection  6 Run all  7 Manual  8 Guide input\n";
    int choice;
    if (!(cin >> choice) || choice < 1 || choice > 8) return 1;
    if (choice==1 || choice==6) singleDemo(1,single,script);
    if (choice==2 || choice==6) singleDemo(0,single,script);
    if (choice==3 || choice==6) multiDemo(multiple);
    if (choice==4 || choice==6) orderDemo(pair);
    if (choice==5 || choice==6) detectionDemo();
    if (choice==7) manualDemo(multiple);
    if (choice==8 && !inputSingleDemo()) return 1;
    return 0;
}
#endif
