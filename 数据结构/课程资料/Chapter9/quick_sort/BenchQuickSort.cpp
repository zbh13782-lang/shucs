#include <ctime>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <stack>
#include <utility>
#include <vector>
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
// 3 及以下，直接排序。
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
// 用栈实现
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
			shortLow = l;               shortHigh = pivotIndex - 1;
			longLow  = pivotIndex + 1;  longHigh = h;
		} else {
			shortLow = pivotIndex + 1;  shortHigh = h;
			longLow  = l;               longHigh = pivotIndex - 1;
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

// ==================== 计数排序 ====================
// 关键字范围为 [u, w]
void CountingSort(int elem[], int n, int u, int w)
{
	int range = w - u + 1;
	vector<int> number(range, 0);

	// number[i] 统计关键字等于 u+i 的元素个数
	for (int i = 0; i < n; i++) {
		number[elem[i] - u]++;
	}

	// 按 number[] 重排
	int k = 0;
	for (int i = 0; i < range; i++) {
		while (number[i] > 0) {
			elem[k++] = u + i;
			number[i]--;
		}
	}
}

// ==================== 工具函数 ====================
void CopyArray(int src[], int dst[], int n) {
	memcpy(dst, src, n * sizeof(int));
}

bool IsSorted(int a[], int n) {
	for (int i = 1; i < n; i++)
		if (a[i] < a[i - 1]) return false;
	return true;
}

// 高重复测试集：数据集中在小范围内
void GenHighDuplicate(int a[], int n, int u, int w) {
	for (int i = 0; i < n; i++)
		a[i] = u + rand() % (w - u + 1);
}

// 低重复测试集：数据范围明显大于 n，重复较少
void GenLowDuplicate(int a[], int n, int u, int w) {
	for (int i = 0; i < n; i++)
		a[i] = u + rand() % (w - u + 1);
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

double BenchCounting(int a[], int n, int u, int w) {
	clock_t start = clock();
	CountingSort(a, n, u, w);
	clock_t end = clock();
	return (double)(end - start) / CLOCKS_PER_SEC * 1000.0;
}

int main(void)
{
	srand((unsigned)time(NULL));

	const int n = 100000;
	int* base = new int[n];
	int* a1   = new int[n];
	int* a2   = new int[n];
	int* a3   = new int[n];

	cout << "==============================================================" << endl;
	cout << "       100000规模：快速排序 vs 优化快速排序 vs 计数排序" << endl;
	cout << "==============================================================" << endl;
	cout << setw(14) << "测试集"
	     << setw(14) << "递归快排(ms)"
	     << setw(16) << "优化快排(ms)"
	     << setw(14) << "计数排序(ms)"
	     << setw(9) << "递归OK"
	     << setw(9) << "优化OK"
	     << setw(9) << "计数OK" << endl;
	cout << "--------------------------------------------------------------" << endl;

	// ==================== 测试集1：高重复 ====================
	// 范围 [0,99]，10000个元素，重复很多
	int u1 = 0, w1 = 99;
	GenHighDuplicate(base, n, u1, w1);

	CopyArray(base, a1, n);
	double t1 = BenchOriginal(a1, n);
	bool ok1 = IsSorted(a1, n);

	CopyArray(base, a2, n);
	double t2 = BenchOptimized(a2, n);
	bool ok2 = IsSorted(a2, n);

	CopyArray(base, a3, n);
	double t3 = BenchCounting(a3, n, u1, w1);
	bool ok3 = IsSorted(a3, n);

	cout << setw(14) << "高重复"
	     << setw(14) << fixed << setprecision(3) << t1
	     << setw(16) << fixed << setprecision(3) << t2
	     << setw(14) << fixed << setprecision(3) << t3
	     << setw(9) << (ok1 ? "Yes" : "No")
	     << setw(9) << (ok2 ? "Yes" : "No")
	     << setw(9) << (ok3 ? "Yes" : "No") << endl;

	// ==================== 测试集2：低重复 ====================
	// 范围 [0,19999]，10000个元素，重复很少
	int u2 = 0, w2 = 19999;
	GenLowDuplicate(base, n, u2, w2);

	CopyArray(base, a1, n);
	t1 = BenchOriginal(a1, n);
	ok1 = IsSorted(a1, n);

	CopyArray(base, a2, n);
	t2 = BenchOptimized(a2, n);
	ok2 = IsSorted(a2, n);

	CopyArray(base, a3, n);
	t3 = BenchCounting(a3, n, u2, w2);
	ok3 = IsSorted(a3, n);

	cout << setw(14) << "低重复"
	     << setw(14) << fixed << setprecision(3) << t1
	     << setw(16) << fixed << setprecision(3) << t2
	     << setw(14) << fixed << setprecision(3) << t3
	     << setw(9) << (ok1 ? "Yes" : "No")
	     << setw(9) << (ok2 ? "Yes" : "No")
	     << setw(9) << (ok3 ? "Yes" : "No") << endl;

	cout << "==============================================================" << endl;
	cout << "说明：计数排序适合整数且范围不大、重复较多的场景。" << endl;
	cout << "==============================================================" << endl;

	delete[] base;
	delete[] a1;
	delete[] a2;
	delete[] a3;

	return 0;
}
