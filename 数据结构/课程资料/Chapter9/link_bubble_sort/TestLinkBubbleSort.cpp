#include "LinkBubbleSort.h"  // 静态链表上的冒泡排序
#include <ctime>

// 按数组构造静态双向链表：1..n 为有效结点，0为头结点
void BuildList(Node<int> table[], int a[], int n)
{
    table[0].next = (n > 0) ? 1 : -1;
    for (int i = 1; i <= n; i++) {
        table[i].data = a[i - 1];
        table[i].prev = (i == 1) ? -1 : (i - 1);
        table[i].next = (i == n) ? -1 : (i + 1);
    }
}

bool CheckSorted(Node<int> table[])
{
    int p = table[0].next;
    if (p == -1) return true;

    int prevVal = table[p].data;
    p = table[p].next;
    while (p != -1) {
        if (table[p].data < prevVal) return false;
        prevVal = table[p].data;
        p = table[p].next;
    }
    return true;
}

void PrintFirst(Node<int> table[], int limit)
{
    int p = table[0].next;
    int cnt = 0;
    while (p != -1 && cnt < limit) {
        cout << table[p].data << " ";
        p = table[p].next;
        cnt++;
    }
    cout << endl;
}

void GenRandomArray(int a[], int n, int maxVal)
{
    for (int i = 0; i < n; i++)
        a[i] = rand() % maxVal;
}

int main(void)
{
    srand((unsigned)time(NULL));

    const int n = 10000;
    int *a = new int[n];
    Node<int> *table1 = new Node<int>[n + 1];
    Node<int> *table2 = new Node<int>[n + 1];

    GenRandomArray(a, n, n * 10);

    BuildList(table1, a, n);
    BuildList(table2, a, n);

    cout << "原始数据前20个: ";
    PrintFirst(table1, 20);

    clock_t st1 = clock();
    LinkBubbleSortMaxToEnd(table1, n);
    clock_t ed1 = clock();

    clock_t st2 = clock();
    LinkBubbleSortMinMax(table2, n);
    clock_t ed2 = clock();

    double t1 = (double)(ed1 - st1) / CLOCKS_PER_SEC * 1000.0;
    double t2 = (double)(ed2 - st2) / CLOCKS_PER_SEC * 1000.0;

    bool ok1 = CheckSorted(table1);
    bool ok2 = CheckSorted(table2);

    cout << "\n排序后前20个(算法1): ";
    PrintFirst(table1, 20);

    cout << "排序后前20个(算法2): ";
    PrintFirst(table2, 20);

    cout << "\n================ 10000数据量对比 ================\n";
    cout << setw(20) << "算法"
         << setw(16) << "耗时(ms)"
         << setw(12) << "排序正确" << endl;
    cout << "-----------------------------------------------\n";
    cout << setw(20) << "冒泡1(最大放最后)"
         << setw(16) << fixed << setprecision(3) << t1
         << setw(12) << (ok1 ? "Yes" : "No") << endl;
    cout << setw(20) << "冒泡2(最大最小双向)"
         << setw(16) << fixed << setprecision(3) << t2
         << setw(12) << (ok2 ? "Yes" : "No") << endl;
    cout << "===============================================\n";

    delete[] a;
    delete[] table1;
    delete[] table2;

    return 0;
}
