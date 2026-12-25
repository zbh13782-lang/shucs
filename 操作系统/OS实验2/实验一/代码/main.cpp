#include <iostream>
#include <iomanip>
#include <vector>
#include <deque>
using namespace std;

// PCB 保存一个进程的基本信息和运行情况。
struct PCB {
    string name;  // 进程名
    // arrival 是到达时刻，total 是总运行片数，priority 越大优先级越高，quantum 是轮转片长度。
    int arrival, total, priority, quantum;
    // cpu 是已运行片数；first、finish 记录首次运行和完成时刻，-1 表示还未记录。
    int cpu = 0, first = -1, finish = -1;
    // level 是反馈队列下标；slice 记录在本级已用的时间片数。
    int level = 0, slice = 0;
    char state = 'N';  // N 未到达，W 就绪，R 运行，F 完成
};

// 更新并显示这一片开始前的状态：p 是进程表，t 是时刻，run 是当前运行下标。
void show(vector<PCB>& p, int t, int run) {
    cout << "t=" << setw(2) << t << " RUN=" << p[run].name;
    for (int i = 0; i < (int)p.size(); i++) {
        p[i].state = p[i].arrival > t ? 'N' :
                     p[i].cpu == p[i].total ? 'F' : i == run ? 'R' : 'W';
        cout << " | " << p[i].name << ':' << p[i].priority << '/'
             << p[i].cpu << '/' << p[i].total - p[i].cpu << '/'
             << p[i].state << '/' << p[i].level + 1;
    }
    cout << '\n';
}

// 模拟 p 中下标为 id 的进程运行一片；t 按引用传入，运行后会增加1。
void tick(vector<PCB>& p, int id, int& t) {
    // 只在第一次得到 CPU 时记录，后续运行不能覆盖首次运行时刻。
    if (p[id].first == -1) p[id].first = t;
    // 先显示再更新，输出对应的是 [t,t+1) 执行前的信息。
    show(p, t, id);
    p[id].cpu++;
    t++;
    if (p[id].cpu == p[id].total) {
        p[id].finish = t;
        p[id].state = 'F';
        cout << "FINISH t=" << t << ' ' << p[id].name << '\n';
    }
}

// 统计并显示 p 中所有进程的周转、等待和响应时间；p 只读，不改变进程数据。
void result(const vector<PCB>& p) {
    double turnSum = 0, waitSum = 0, responseSum = 0, weightSum = 0;
    cout << "ID  ARR CPU FIRST FINISH TURN WAIT RESPONSE WEIGHT STATE\n";
    for (const PCB& a : p) {
        int turn = a.finish - a.arrival;
        // 本程序没有 I/O 阻塞，所以等待时间等于周转时间减去 CPU 运行时间。
        int wait = turn - a.total, response = a.first - a.arrival;
        // 转成 double 再相除，避免整数除法丢掉小数。
        double weight = (double)turn / a.total;
        cout << a.name << setw(5) << a.arrival << setw(4) << a.cpu
             << setw(6) << a.first << setw(7) << a.finish << setw(5) << turn
             << setw(5) << wait << setw(9) << response << setw(7)
             << fixed << setprecision(2) << weight << " F\n";
        turnSum += turn; waitSum += wait;
        responseSum += response; weightSum += weight;
    }
    cout << fixed << setprecision(3) << "AVG turn=" << turnSum / p.size()
         << " wait=" << waitSum / p.size() << " response="
         << responseSum / p.size() << " weighted=" << weightSum / p.size() << '\n';
}

// 优先数法：p 按值传入，使用自己的副本，不影响其他算法的初始数据。
void prioritySchedule(vector<PCB> p) {
    cout << "\n=== PRIORITY ===\n";
    int t = 0, done = 0, current = -1;
    while (done < (int)p.size()) {
        // 先把当前进程作为候选，同优先数时仍让它继续运行。
        int best = current;
        for (int i = 0; i < (int)p.size(); i++) {
            // 只比较已经到达、还没有完成的进程。
            if (p[i].arrival <= t && p[i].cpu < p[i].total)
                if (best == -1 || p[i].priority > p[best].priority) best = i;
        }
        // 暂时没有可运行进程，就让模拟时钟前进，等待后续进程到达。
        if (best == -1) { cout << "IDLE t=" << t++ << '\n'; continue; }
        current = best;
        tick(p, current, t);
        // 运行一片后降低优先数，下一轮再比较是否需要换进程。
        p[current].priority -= 3;
        if (p[current].cpu == p[current].total) { done++; current = -1; }
    }
    result(p);
}

// 把新到达的进程下标加入 q；added 防止重复入队，t 用来判断是否已经到达。
void arrive(const vector<PCB>& p, deque<int>& q, vector<bool>& added, int t) {
    for (int i = 0; i < (int)p.size(); i++) {
        if (!added[i] && p[i].arrival <= t) {
            q.push_back(i);
            added[i] = true;
            cout << "ARRIVE t=" << t << ' ' << p[i].name << " -> Q1\n";
        }
    }
}

// 轮转法：队首先运行，未完成时排回队尾；p 是本次调度使用的进程副本。
void roundRobin(vector<PCB> p) {
    cout << "\n=== ROUND ROBIN ===\n";
    deque<int> q;  // 只保存进程下标，详细信息仍在 PCB 中
    vector<bool> added(p.size(), false);
    int t = 0, done = 0;
    while (done < (int)p.size()) {
        arrive(p, q, added, t);
        if (q.empty()) { cout << "IDLE t=" << t++ << '\n'; continue; }
        int id = q.front(); q.pop_front();
        // 最多运行自己的轮转片数，也可能在片数用完前提前完成。
        for (int k = 0; k < p[id].quantum && p[id].cpu < p[id].total; k++) {
            tick(p, id, t);
            // 每片后检查新到达；轮转片恰好用尽时，新进程先入队。
            arrive(p, q, added, t);
        }
        if (p[id].cpu == p[id].total) done++;
        else q.push_back(id);
    }
    result(p);
}

// 反馈排队法：从最高的非空队列取进程；p 是本次调度使用的进程副本。
void feedback(vector<PCB> p) {
    cout << "\n=== FEEDBACK (Q1=1 Q2=2 Q3=4) ===\n";
    deque<int> q[3];  // q[0] 优先级最高，q[2] 最低
    vector<bool> added(p.size(), false);
    int t = 0, done = 0;
    while (done < (int)p.size()) {
        arrive(p, q[0], added, t);
        int level = 0;
        while (level < 3 && q[level].empty()) level++;
        if (level == 3) { cout << "IDLE t=" << t++ << '\n'; continue; }
        int id = q[level].front(); q[level].pop_front();
        int limit = 1 << level;  // 第0、1、2级的时间片分别为1、2、4
        bool preempted = false;
        while (p[id].slice < limit && p[id].cpu < p[id].total) {
            tick(p, id, t);
            p[id].slice++;
            arrive(p, q[0], added, t);
            // 每片结束后检查高级队列，有进程等待就让它先运行。
            for (int k = 0; k < level; k++)
                if (!q[k].empty()) preempted = true;
            if (preempted) break;
        }
        // 先判断是否完成，避免把已完成的进程重新放回队列。
        if (p[id].cpu == p[id].total) done++;
        else if (p[id].slice == limit) {
            // 用完本级时间片才重新计数；最低队列不再降级，继续在本级轮转。
            p[id].slice = 0;
            p[id].level = level < 2 ? level + 1 : 2;
            q[p[id].level].push_back(id);
        } else {
            // 只是被抢占时保留 slice，回原队首后继续用本级剩余时间。
            cout << "PREEMPT t=" << t << ' ' << p[id].name
                 << " slice_used=" << p[id].slice << " retained\n";
            q[level].push_front(id);
        }
    }
    result(p);
}

// main 直接给数据并调用算法；正常结束返回0，输入不合法时返回1。
int main() {
    // 初始化顺序：进程名、到达时刻、总运行片数、优先数、轮转片长度。
    vector<PCB> sample = {
        {"P1", 0, 5, 12, 2}, {"P2", 0, 3, 9, 2}, {"P3", 0, 1, 15, 1},
        {"P4", 0, 4, 6, 2}, {"P5", 0, 2, 3, 1}
    };
    // 第二组陆续到达，用来观察新进程加入和高级队列抢占的过程。
    vector<PCB> later = {
        {"P1", 0, 7, 12, 2}, {"P2", 2, 2, 9, 1}, {"P3", 4, 1, 15, 1},
        {"P4", 6, 4, 6, 2}, {"P5", 8, 2, 3, 1}
    };
    int choice;
    cout << "1 Priority  2 Round Robin  3 Feedback  4 Compare all\n";
    if (!(cin >> choice) || choice < 1 || choice > 4) return 1;
    cout << "Fields: priority/CPU used/CPU left/state/queue level\n"
         << "N=new W=ready R=running F=finished; one tick = one CPU unit.\n";
    // 每组使用自己的初始数据，三种算法再各自复制一份进行调度。
    for (int test = 0; test < 2; test++) {
        vector<PCB> data = test == 0 ? sample : later;
        cout << (test == 0 ? "\n--- Same arrival ---\n" : "\n--- Later arrivals ---\n");
        cout << "ID ARR TOTAL PRIORITY QUANTUM\n";
        for (const PCB& a : data)
            cout << a.name << ' ' << a.arrival << ' ' << a.total << ' '
                 << a.priority << ' ' << a.quantum << '\n';
        if (choice == 1 || choice == 4) prioritySchedule(data);
        if (choice == 2 || choice == 4) roundRobin(data);
        if (choice == 3 || choice == 4) feedback(data);
    }
    return 0;
}
