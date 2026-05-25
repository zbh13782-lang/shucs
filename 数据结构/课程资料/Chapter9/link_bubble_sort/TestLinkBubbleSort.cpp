#include "LinkBubbleSort.h"		// 静态链表上的选择排序算法

int main(void)
{
	int a[] = {55, 63, 38, 21, 63, 92, 16, 46, 87, 72};
	int n = 10, p;
	Node<int> *table;              	// 静态链�?

	table = new Node<int>[n + 1];
	for (p = 1; p <= n; p++){		// 根据数组a�?的元素构造初始静态链�?
		table[p].data = a[p - 1];
		table[p - 1].next = p;
	}
	table[n].next = -1;


	cout << "排序�?:";
	for (p = table[0].next; p != -1; p = table[p].next)
		cout << table[p].data << "   ";
	cout << endl;

	LinkBullbleSort(table, n);		// 静态链表上的选择排序

	cout << "排序�?:";
	for (p = table[0].next; p != -1; p = table[p].next)
		cout << table[p].data << "   ";
	cout << endl;
	return 0;
}
