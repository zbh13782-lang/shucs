#include "BinarySortTree.h"            // 二叉排序树

void PrintElem(const int &e)
{
	cout << e << " ";
}

void BuildTree(BinarySortTree<int> &bt)
{
	int data[] = {50, 30, 70, 20, 40, 60, 80, 35, 45, 65};
	int n = sizeof(data) / sizeof(data[0]);
	for (int i = 0; i < n; i++)
		bt.Insert(data[i]);
}

typedef bool (BinarySortTree<int>::*DeleteMethod)(const int &key);

void RunCase(const char *name, DeleteMethod method, const int keys[], int keyCount)
{
	BinarySortTree<int> bt;
	BuildTree(bt);

	clock_t start = clock();
	for (int i = 0; i < keyCount; i++)
		(bt.*method)(keys[i]);
	clock_t finish = clock();

	cout << name << endl;
	cout << "删除后结点个数: " << bt.NodeCount() << endl;
	cout << "删除后树高: " << bt.Height() << endl;
	if (bt.GetRoot() != NULL)
		cout << "删除后根结点: " << bt.GetRoot()->data << endl;
	else
		cout << "删除后根结点: (空树)" << endl;
	cout << "删除后中序序列: ";
	bt.InOrder(PrintElem);
	cout << endl;
	cout << "总耗时(s): " << (double)(finish - start) / CLOCKS_PER_SEC << endl;
	cout << endl;
}

int main(void)
{
	int deleteKeys[] = {50, 40, 70};
	int keyCount = sizeof(deleteKeys) / sizeof(deleteKeys[0]);

	cout << "使用相同初始数据和相同删除序列进行比较" << endl;
	cout << "初始数据: 50,30,70,20,40,60,80,35,45,65" << endl;
	cout << "删除序列: ";
	for (int i = 0; i < keyCount; i++)
		cout << deleteKeys[i] << " ";
	cout << endl << endl;

	cout << "================ 方法1 vs 方法2 ================" << endl;
	RunCase("方法1: 左子树找最大前驱替换", &BinarySortTree<int>::DeleteByPredecessorReplace, deleteKeys, keyCount);
	RunCase("方法2: 右子树找最小后继替换", &BinarySortTree<int>::DeleteBySuccessorReplace, deleteKeys, keyCount);

	cout << "================ 方法3 vs 方法4 ================" << endl;
	RunCase("方法3: 右子树挂到左子树最大值结点的右子树", &BinarySortTree<int>::DeleteByAttachRightToPredecessor, deleteKeys, keyCount);
	RunCase("方法4: 左子树挂到右子树最小值结点的左子树", &BinarySortTree<int>::DeleteByAttachLeftToSuccessor, deleteKeys, keyCount);

	return 0;
}

