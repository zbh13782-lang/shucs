#include "Searchs.h"                // 顺序查找头文件

void RunOneDataSet(int n, int fibs[])
{
    int *elem = new int[n];
    for (int i = 0; i < n; i++)
        elem[i] = i;

    long long seqCompareSum = 0;
    long long binCompareSum = 0;
    long long fibCompareSum = 0;
    double seqTimeSum = 0.0;
    double binTimeSum = 0.0;
    double fibTimeSum = 0.0;
    int pos = -1;
    long long compareCount = 0;
    clock_t startTime, endTime;

    startTime = clock();
    for (int i = 0; i < n; i++) {
        pos = SeqSearch(elem, n, elem[i], compareCount);
        seqCompareSum += compareCount;
    }
    endTime = clock();
    seqTimeSum = (double)(endTime - startTime) / CLOCKS_PER_SEC;

    startTime = clock();
    for (int i = 0; i < n; i++) {
        pos = BinSerach(elem, n, elem[i], compareCount);
        binCompareSum += compareCount;
    }
    endTime = clock();
    binTimeSum = (double)(endTime - startTime) / CLOCKS_PER_SEC;

    startTime = clock();
    for (int i = 0; i < n; i++) {
        pos = FibSearch(elem, n, elem[i], fibs, compareCount);
        fibCompareSum += compareCount;
    }
    endTime = clock();
    fibTimeSum = (double)(endTime - startTime) / CLOCKS_PER_SEC;

    cout << "数据规模 n = " << n << endl;
    cout << setw(12) << "算法" << setw(18) << "比较次数总和" << setw(16) << "时间(s)" << endl;
    cout << setw(12) << "顺序查找" << setw(18) << seqCompareSum << setw(16) << seqTimeSum << endl;
    cout << setw(12) << "折半查找" << setw(18) << binCompareSum << setw(16) << binTimeSum << endl;
    cout << setw(12) << "斐波那契" << setw(18) << fibCompareSum << setw(16) << fibTimeSum << endl;
    cout << endl;

    delete[] elem;
}

int main(void)
{
    int fibs[100];
    fibs[1] = 1;
    fibs[2] = 1;
    for (int i = 3; i < 100; i++)
        fibs[i] = fibs[i - 1] + fibs[i - 2];

    int sizes[] = {4, 40, 400, 4000, 40000, 400000, 4000000, 40000000};
    int count = sizeof(sizes) / sizeof(sizes[0]);

    cout << "有序表查找验证：顺序查找、折半查找和斐波那契查找" << endl;
    cout << "数据内容为自动生成的升序整数表，按每个元素都查找一次统计总比较次数和总时间。" << endl;
    cout << endl;

    for (int i = 0; i < count; i++)
        RunOneDataSet(sizes[i], fibs);

    return 0;
}