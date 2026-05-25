#ifndef __QUICK_SORT_H__
#define __QUICK_SORT_H__

#include "Assistance.h"
#include <stack>
#include <utility>
using namespace std;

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
		while (i < j && elem[j] >= e)
			j--;
		if (i < j) {
			elem[i++] = elem[j];
			swapped = true;
		}
		while (i < j && elem[i] <= e)
			i++;
		if (i < j) {
			elem[j--] = elem[i];
			swapped = true;
		}
	}
	elem[i] = e;
	return i;
}

template <class ElemType>
void QuickSortRec(ElemType elem[], int low, int high, int n)
// 递归快速排序
{
	ElemType e = elem[low];
	int i = low, j = high;
	while (i < j) {
		while (i < j && elem[j] >= e)
			j--;
		if (i < j)
			elem[i++] = elem[j];
		while (i < j && elem[i] <= e)
			i++;
		if (i < j)
			elem[j--] = elem[i];
	}
	elem[i] = e;
	
	
	
	if (low < i - 1)  QuickSortRec(elem, low, i - 1, n);
	if (i + 1 < high) QuickSortRec(elem, i + 1, high, n);
}

template <class ElemType>
void QuickSort(ElemType elem[], int low, int high, int n)
// 非递归快速排序
{
	stack<pair<int, int> > stk;
	stk.push(make_pair(low, high));

	while (!stk.empty()) {
		pair<int, int> range = stk.top(); stk.pop();
		int l = range.first, h = range.second;

		if (l >= h) continue;

		// 长度<=3，直接排序
		if (h - l + 1 <= 3) {
			SmallSort(elem, l, h);
	
			Display(elem, n);
			cout << endl;
			continue;
		}

		bool swapped;
		int pivotIndex = Partition(elem, l, h, swapped);




		int leftLen  = pivotIndex - 1 - l;
		int rightLen = h - (pivotIndex + 1);

		// 短子表优先：先处理短的子区间，长的压栈
		int shortLow, shortHigh, longLow, longHigh;
		if (leftLen <= rightLen) {
			shortLow = l;            shortHigh = pivotIndex - 1;
			longLow  = pivotIndex + 1; longHigh = h;
		} else {
			shortLow = pivotIndex + 1; shortHigh = h;
			longLow  = l;            longHigh = pivotIndex - 1;
		}

		// 较长子区间压栈（后处理）
		if (longLow < longHigh) {
			stk.push(make_pair(longLow, longHigh));
		}

		// 较短子区间：长度<=3直接排序，否则压栈
		if (shortLow < shortHigh) {
			if (shortHigh - shortLow + 1 <= 3) {
				SmallSort(elem, shortLow, shortHigh);

		
			} else {
				stk.push(make_pair(shortLow, shortHigh));
			}
		}
	}
}

#endif
