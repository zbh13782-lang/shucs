#include "ClosedHashTable.h"				// 散列表类

int main(void)
{
	ClosedHashTableByOnce<int, int> htOnce(23, 23);
	ClosedHashTableByTwice<int, int> htTwice(23, 23);
	// 强冲突测试数据: 全部 key % 23 == 0，能明显拉开线性探测与二次探测差异
	int elem[] = {23, 46, 69, 92, 115, 138, 161, 184, 207, 230};
	int n = 10;

	for (int i = 0; i < n; i++) {
		htOnce.Insert(elem[i]);
		htTwice.Insert(elem[i]);
	}

	cout << "线性探测散列表(#为空,*为删除):" << endl;
	htOnce.Traverse(Write<int>);
	cout << endl << endl;

	cout << "二次探测散列表(#为空,*为删除):" << endl;
	htTwice.Traverse(Write<int>);
	cout << endl << endl;

	cout << "同一关键字在两种探测中的最终位置对比:" << endl;
	for (int i = 0; i < n; i++) {
		int key = elem[i];
		int posOnce = htOnce.Search(key);
		int posTwice = htTwice.Search(key);
		cout << "key=" << key
			 << "\t线性位置=" << posOnce
			 << "\t二次位置=" << posTwice << endl;
	}

	cout << endl << "说明: 这组数据全部散列到同一初始地址，线性探测会形成连续堆积，二次探测会分散到平方偏移位置。" << endl;
	system("PAUSE");			
	return 0;					
}

