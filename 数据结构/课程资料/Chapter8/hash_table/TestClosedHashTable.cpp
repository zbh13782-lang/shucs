#include "ClosedHashTable.h"				// 散列表类
#include <cstdlib>
#include <ctime>
#include <iomanip>

void runTest(const int elem[], int n, int tableSize, int divisor, const char *title)
{
	ClosedHashTableByOnce<int, int> htOnce(tableSize, divisor);
	ClosedHashTableByTwice<int, int> htTwice(tableSize, divisor);

	int *insertOnce = new int[n], *insertTwice = new int[n];
	int *searchOnce = new int[n], *searchTwice = new int[n];

	for (int i = 0; i < n; i++) {
		int p1 = 0, p2 = 0;
		htOnce.InsertWithProbe(elem[i], p1);
		htTwice.InsertWithProbe(elem[i], p2);
		insertOnce[i] = p1;
		insertTwice[i] = p2;
	}

	for (int i = 0; i < n; i++) {
		int p1 = 0, p2 = 0;
		htOnce.SearchWithProbe(elem[i], p1);
		htTwice.SearchWithProbe(elem[i], p2);
		searchOnce[i] = p1;
		searchTwice[i] = p2;
	}

	cout << "\n╔══════════════════════════════════════════════════════════╗" << endl;
	cout << "║  " << left << setw(54) << title << "║" << endl;
	cout << "╚══════════════════════════════════════════════════════════╝" << endl;

	cout << "── 插入探测次数 (1000条) ──" << endl;
	cout << left << setw(8) << "key"
		 << setw(10) << "H(key)"
		 << setw(12) << "线性探测"
		 << setw(12) << "二次探测"
		 << "差异" << endl;
	cout << string(52, '-') << endl;

	long long totalIO = 0, totalIT = 0;
	for (int i = 0; i < n; i++) {
		int diff = insertOnce[i] - insertTwice[i];
		cout << left << setw(8) << elem[i]
			 << setw(10) << (elem[i] % divisor)
			 << setw(12) << insertOnce[i]
			 << setw(12) << insertTwice[i];
		if (diff > 0) cout << "线性+" << diff;
		else if (diff < 0) cout << "二次+" << (-diff);
		else cout << "相同";
		cout << endl;
		totalIO += insertOnce[i];
		totalIT += insertTwice[i];
	}
	cout << string(52, '-') << endl;
	cout << "合计:    " << setw(12) << totalIO << setw(12) << totalIT << endl;
	cout << "平均:    " << fixed << setprecision(2)
		 << setw(12) << (double)totalIO / n
		 << setw(12) << (double)totalIT / n << endl;

	cout << endl << "── 查找探测次数 (1000条) ──" << endl;
	cout << left << setw(8) << "key"
		 << setw(10) << "H(key)"
		 << setw(12) << "线性探测"
		 << setw(12) << "二次探测"
		 << "差异" << endl;
	cout << string(52, '-') << endl;

	long long totalSO = 0, totalST = 0;
	int maxSO = 0, maxST = 0;
	for (int i = 0; i < n; i++) {
		int diff = searchOnce[i] - searchTwice[i];
		cout << left << setw(8) << elem[i]
			 << setw(10) << (elem[i] % divisor)
			 << setw(12) << searchOnce[i]
			 << setw(12) << searchTwice[i];
		if (diff > 0) cout << "线性+" << diff;
		else if (diff < 0) cout << "二次+" << (-diff);
		else cout << "相同";
		cout << endl;
		totalSO += searchOnce[i];
		totalST += searchTwice[i];
		if (searchOnce[i] > maxSO) maxSO = searchOnce[i];
		if (searchTwice[i] > maxST) maxST = searchTwice[i];
	}
	cout << string(52, '-') << endl;
	cout << "合计:    " << setw(12) << totalSO << setw(12) << totalST << endl;
	cout << "平均:    " << fixed << setprecision(2)
		 << setw(12) << (double)totalSO / n
		 << setw(12) << (double)totalST / n << endl;
	cout << "最大:    " << setw(12) << maxSO << setw(12) << maxST << endl;

	cout << endl << "表大小=" << tableSize << ", 除数=" << divisor
		 << ", 元素数=" << n << ", 装填因子="
		 << fixed << setprecision(2) << (double)n / tableSize << endl;

	delete[] insertOnce; delete[] insertTwice;
	delete[] searchOnce; delete[] searchTwice;
}

int main(void)
{
	srand((unsigned)time(NULL));

	const int N = 1000;
	const int TABLE_SIZE = 2003;
	const int DIVISOR = 2003;

	int *elem = new int[N];
	bool *used = new bool[1000001];
	for (int i = 0; i <= 1000000; i++) used[i] = false;

	for (int i = 0; i < N; ) {
		int v = rand() % 1000000 + 1;
		if (!used[v]) {
			used[v] = true;
			elem[i++] = v;
		}
	}

	runTest(elem, N, TABLE_SIZE, DIVISOR, "单次测试: 随机数据1000个");

	delete[] used;
	delete[] elem;
	return 0;
}
