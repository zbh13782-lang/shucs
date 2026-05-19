#ifndef __BIN_SERACH_H__
#define __BIN_SERACH_H__
#include "Assistance.h"					// 辅助软件包

template <class ElemType>
int BinSerach(ElemType elem[], int n, ElemType key)
// 操作结果: 迭代算法，在有序表中查找其关键字的值等于key的元素,如查找成功,则返回此元素的序号,否则返回-1
{
	long long compareCount = 0;
	return BinSerach(elem, n, key, compareCount);
}

template <class ElemType>
int BinSerach(ElemType elem[], int n, ElemType key, long long &compareCount)
// 操作结果: 迭代算法，在有序表中查找其关键字的值等于key的元素,如查找成功,则返回此元素的序号,否则返回-1
{
	int low = 0, high = n -1;		// 设置查找区间的左右边界
	int mid;
	compareCount = 0;
	
	while (low <= high)	{
		mid = (low + high) / 2;	    // 计算区间中间位置
		compareCount++;

		cout << "跟元素" << elem[mid] << "比较" << endl;   // 为跟踪查找过程 
		
		if (key == elem[mid])	
			return mid;             // 查找成功
		else if (key < elem[mid])	
			high = mid - 1;         // 继续在左半区间进行查找
		else	
			low = mid + 1;          // 继续在右半区间进行查找
	}

	return -1;	                    // 查找失败
}

template <class ElemType>
int BinSerach(ElemType elem[], int low, int high, ElemType key)
// 操作结果: 递归算法，在有序表中查找其关键字的值等于key的元素,如查找成功,则返回此元素的序号,否则返回-1
{
	long long compareCount = 0;
	return BinSerach(elem, low, high, key, compareCount);
}

template <class ElemType>
int BinSerach(ElemType elem[], int low, int high, ElemType key, long long &compareCount)
// 操作结果: 递归算法，在有序表中查找其关键字的值等于key的元素,如查找成功,则返回此元素的序号,否则返回-1
{
	int mid;

	if (low > high)
		return -1; // 查找失败

	mid = (low + high) / 2; // 计算区间中间位置
	compareCount++;

	

	if (key < elem[mid])
		return BinSerach(elem, low, mid - 1, key, compareCount); // 继续在左半区间进行查找
	else if (key > elem[mid])
		return BinSerach(elem, mid + 1, high, key, compareCount);// 继续在右半区间进行查找

	return mid;
}

template<class ElemType>
int SeqSearch(ElemType elem[], int n, ElemType key){
	long long compareCount = 0;
	return SeqSearch(elem, n, key, compareCount);
}

template<class ElemType>
int SeqSearch(ElemType elem[], int n, ElemType key, long long &compareCount){
	//顺序查找，找到返回下标，找不到返回-1
	compareCount = 0;
	for(int i = 0;i < n;i++){
		compareCount++;
		if(elem[i] == key) return i;
		else if (elem[i] > key) return -1;
	}
	return -1;
}

template<class ElemType>
int FibSearch(ElemType elem[], int n, ElemType key, int fibs[]){
	long long compareCount = 0;
	return FibSearch(elem, n, key, fibs, compareCount);
}

template<class ElemType>
int FibSearch(ElemType elem[], int n, ElemType key, int fibs[], long long &compareCount){
	compareCount = 0;
	if (n <= 0)
		return -1;

	if (n == 1) {
		compareCount++;
		return elem[0] == key ? 0 : -1;
	}

	int k = 1;
	while (fibs[k] < n)
		k++;

	int low = 0, high = n - 1;

	while (low <= high && k > 1) {
		int mid = low + fibs[k - 1] - 1;
		int probe = mid <= high ? mid : high;
		compareCount++;

		

		if (key == elem[probe])
			return probe;
		else if (key < elem[probe]) {
			high = probe - 1;
			k--;
		}
		else {
			low = probe + 1;
			k -= 2;
		}
	}

	if (low <= high && elem[low] == key)
		return low;

	return -1;
}

#endif
