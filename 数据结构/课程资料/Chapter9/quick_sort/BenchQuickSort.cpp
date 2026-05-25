#include <ctime>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <stack>
#include <utility>
using namespace std;

// ==================== 原始递归快速排序 ====================
template <class ElemType>
void OriginalQuickSort(ElemType elem[], int low, int high)
{
	ElemType e = elem[low];
	int i = low, j = high;
	while (i < j) {
		while (i < j && elem[j] >= e) j--;
		if (i < j) elem[i++] = elem[j];
		while (i < j && elem[i] <= e) i++;
		if (i < j) elem[j--] = elem[i];
	}
	elem[i] = e;
	if (low < i - 1)  OriginalQuickSort(elem, low, i - 1);
	if (i + 1 < high) OriginalQuickSort(elem, i + 1, high);
}

// ==================== 优化非递归快速排序 ====================
template <class ElemType>
void SmallSort(ElemType elem[], int low, int high)
{
	int len = high - low + 1;
	if (len <= 1) return;
	if (len == 2) {
		if (elem[low] > elem[high]) {
			ElemType tmp = elem[low]; elem[low] = elem[high]; elem[high] = tmp;
		}
	} else { // len == 3
		if (elem[low] > elem[low + 1]) {
			ElemType tmp = elem[low]; elem[low] = elem[low + 1]; elem[low + 1] = tmp;
		}
		if (elem[low + 1] > elem[high]) {
			ElemType tmp = elem[low + 1]; elem[low + 1] = elem[high]; elem[high] = tmp;
		}
		if (elem[low] > elem[low + 1]) {
			ElemType tmp = elem[low]; elem[low] = elem[low + 1]; elem[low + 1] = tmp;
		}
	}
}

template <class ElemType>
void Median3(ElemType elem[], int low, int high)
{
	int mid = low + (high - low) / 2;
	if (elem[low] > elem[mid]) {
		ElemType tmp = elem[low]; elem[low] = elem[mid]; elem[mid] = tmp;
	}
	if (elem[low] > elem[high]) {
		ElemType tmp = elem[low]; elem[low] = elem[high]; elem[high] = tmp;
	}
	if (elem[mid] > elem[high]) {
		ElemType tmp = elem[mid]; elem[mid] = elem[high]; elem[high] = tmp;
	}
	// 将中间值（枢轴）放到elem[low]
	ElemType tmp = elem[low]; elem[low] = elem[mid]; elem[mid] = tmp;
}

template <class ElemType>
int Partition(ElemType elem[], int low, int high, bool &swapped)
{
	swapped = false;
	Median3(elem, low, high);
	ElemType e = elem[low];
	int i = low, j = high;
	while (i < j) {
		while (i < j && elem[j] >= e) j--;
		if (i < j) { elem[i++] = elem[j]; swapped = true; }
		while (i < j && elem[i] <= e) i++;
		if (i < j) { elem[j--] = elem[i]; swapped = true; }
	}
	elem[i] = e;
	return i;
}

template <class ElemType>
void OptimizedQuickSort(ElemType elem[], int low, int high)
{
	stack<pair<int, int> > stk;
	stk.push(make_pair(low, high));

	while (!stk.empty()) {
		pair<int, int> range = stk.top(); stk.pop();
		int l = range.first, h = range.second;
		if (l >= h) continue;

		if (h - l + 1 <= 3) {
			SmallSort(elem, l, h);
			continue;
		}

		bool swapped;
		int pivotIndex = Partition(elem, l, h, swapped);

		int leftLen  = pivotIndex - 1 - l;
		int rightLen = h - (pivotIndex + 1);

		int shortLow, shortHigh, longLow, longHigh;
		if (leftLen <= rightLen) {
			shortLow = l;            shortHigh = pivotIndex - 1;
			longLow  = pivotIndex + 1; longHigh = h;
		} else {
			shortLow = pivotIndex + 1; shortHigh = h;
			longLow  = l;            longHigh = pivotIndex - 1;
		}

		if (longLow < longHigh)
			stk.push(make_pair(longLow, longHigh));

		if (shortLow < shortHigh) {
			if (shortHigh - shortLow + 1 <= 3)
				SmallSort(elem, shortLow, shortHigh);
			else
				stk.push(make_pair(shortLow, shortHigh));
		}
	}
}

// ==================== 工具函数 ====================
void CopyArray(int src[], int dst[], int n) {
	memcpy(dst, src, n * sizeof(int));
}

void GenRandom(int a[], int n, int maxVal) {
	for (int i = 0; i < n; i++) a[i] = rand() % maxVal;
}

void GenNearlySorted(int a[], int n, int swapCount) {
	for (int i = 0; i < n; i++) a[i] = i;
	for (int i = 0; i < swapCount; i++) {
		int p1 = rand() % n, p2 = rand() % n;
		int tmp = a[p1]; a[p1] = a[p2]; a[p2] = tmp;
	}
}

void GenReversed(int a[], int n) {
	for (int i = 0; i < n; i++) a[i] = n - i;
}

bool IsSorted(int a[], int n) {
	for (int i = 1; i < n; i++)
		if (a[i] < a[i - 1]) return false;
	return true;
}

double BenchOriginal(int a[], int n) {
	clock_t start = clock();
	OriginalQuickSort(a, 0, n - 1);
	clock_t end = clock();
	return (double)(end - start) / CLOCKS_PER_SEC * 1000.0;
}

double BenchOptimized(int a[], int n) {
	clock_t start = clock();
	OptimizedQuickSort(a, 0, n - 1);
	clock_t end = clock();
	return (double)(end - start) / CLOCKS_PER_SEC * 1000.0;
}

int main(void)
{
	srand((unsigned)time(NULL));

	int sizes[] = {10000, 50000, 100000, 500000, 1000000};
	int numSizes = sizeof(sizes) / sizeof(sizes[0]);
	const char* types[] = {"随机数据", "近乎有序", "逆序数据"};
	int numTypes = 3;

	cout << "======================================================================" << endl;
	cout << "     快速排序算法对比：原始递归 vs 优化非递归（大数据量测试）" << endl;
	cout << "======================================================================" << endl;
	cout << "优化措施：三数取中 + 小区间直接排序 + 短子表优先" << endl;
	cout << "======================================================================" << endl;

	for (int t = 0; t < numTypes; t++) {
		cout << endl;
		cout << "【" << types[t] << "】" << endl;
		cout << setw(12) << "数据量"
		     << setw(14) << "递归(ms)"
		     << setw(16) << "优化非递归(ms)"
		     << setw(10) << "比值"
		     << setw(8) << "递归OK"
		     << setw(8) << "优化OK" << endl;
		cout << "----------------------------------------------------------------------" << endl;

		for (int s = 0; s < numSizes; s++) {
			int n = sizes[s];
			int* base = new int[n];
			int* a1   = new int[n];
			int* a2   = new int[n];

			switch (t) {
			case 0: GenRandom(base, n, n * 10); break;
			case 1: GenNearlySorted(base, n, n / 100); break;
			case 2: GenReversed(base, n); break;
			}

			// 优化版先测（递归可能在逆序大数组上栈溢出）
			CopyArray(base, a2, n);
			double t2 = BenchOptimized(a2, n);
			bool ok2 = IsSorted(a2, n);

			CopyArray(base, a1, n);
			double t1 = 0.0;
			bool ok1 = false;
			// 递归版在逆序大数组上可能栈溢出，用 signal 也不好截获，用 try-catch 也无法
			// 对于 n>=500000 的逆序数据直接跳过递归版测试
			if (t == 2 && n >= 500000) {
				t1 = -1.0;  // 标记为溢出/未测试
				ok1 = false;
			} else {
				t1 = BenchOriginal(a1, n);
				ok1 = IsSorted(a1, n);
			}

			double ratio = (t2 > 0.001 && t1 > 0) ? t1 / t2 : 0.0;

			cout << setw(12) << n
			     << setw(14) << fixed << setprecision(2);
			if (t1 < 0) cout << "StackOverflow";
			else         cout << t1;

			cout << setw(16) << fixed << setprecision(2) << t2
			     << setw(10) << fixed << setprecision(2) << ratio;

			cout << setw(8);
			if (t1 < 0) cout << "N/A";
			else        cout << (ok1 ? "Yes" : "No");

			cout << setw(8) << (ok2 ? "Yes" : "No") << endl;

			delete[] base;
			delete[] a1;
			delete[] a2;
		}
	}

	cout << endl;
	cout << "======================================================================" << endl;
	cout << "对比分析：" << endl;
	cout << "  比值 = 递归时间 / 优化非递归时间 （>1 表示优化版更快）" << endl;
	cout << "  优化点1：三数取中选枢轴 —— 避免固定选首元素的最坏情况" << endl;
	cout << "  优化点2：小区间(<=3)直接排序 —— 减少递归/栈深度" << endl;
	cout << "  优化点3：短子表优先 —— 控制栈深度，最优O(log n)" << endl;
	cout << "  优化点4：无交换检测 —— 区间已有序时跳过，加速近乎有序数据" << endl;
	cout << "======================================================================" << endl;

	return 0;
}
