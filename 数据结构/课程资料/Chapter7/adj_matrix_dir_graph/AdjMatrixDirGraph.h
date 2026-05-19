#ifndef __ADJ_MATRIX_DIR_GRAPH_H__
#define __ADJ_MATRIX_DIR_GRAPH_H__
#include "Assistance.h"					// 辅助函数

// 有向图的邻接矩阵类
template <class ElemType>
class AdjMatrixDirGraph
{
protected:
// 邻接矩阵的数据成员:
	int vexNum, vexMaxNum, arcNum;			// 顶点数目、允许的顶点最大数目和边数
	int **arcs;							    // 存储边信息邻接矩阵
	ElemType *vertexes;						// 存储顶点信息数组
	mutable Status *tag;					// 标志数组
	int *indegree, *outdegree;
	void RecalculateDegrees();				// 重新计算入度和出度

public:
// 邻接矩阵类型的方法成员:
	AdjMatrixDirGraph(ElemType es[], int vertexNum, int vertexMaxNum = DEFAULT_SIZE);
		// 构造顶点数据为es[]，顶点数为vertexNum，允许的顶点最大数目为vertexMaxNum，边数为0的有向图
	AdjMatrixDirGraph(int vertexMaxNum = DEFAULT_SIZE);
		// 构造允许的顶点最大数目为vertexMaxNum，边数为0的空有向图
	~AdjMatrixDirGraph();					// 析构函数

	void Clear();			              // 清空图
	bool IsEmpty();                 // 判断有向图是否为空
	int GetOrder(ElemType &d) const;// 求顶点的序号
	Status GetElem(int v, ElemType &d) const;// 求顶点的元素值
	Status SetElem(int v, const ElemType &d);// 设置顶点的元素值
	int GetVexNum() const;					// 返回顶点个数
	int GetArcNum() const;					// 返回边数
	int FirstAdjVex(int v) const;		// 返回顶点v的第一个邻接点
	int NextAdjVex(int v1, int v2) const;		 // 返回顶点v1相对于v2的下一个邻接点
	void InsertVex(const ElemType &d);			 // 插入元素值为d的顶点
	void InsertArc(int v1, int v2, int w=1);		// 插入从v1到v2的弧
	void DeleteVex(const ElemType &d);			 // 删除元素值为d的顶点
	void DeleteArc(int v1, int v2);				     // 删除从v1到v2的弧
	Status GetTag(int v) const;			         // 返回顶点v的标志
	void SetTag(int v, Status val) const;	   // 设置顶点v的标志为val
	AdjMatrixDirGraph(const AdjMatrixDirGraph<ElemType> &g);	// 拷贝构造函数
	AdjMatrixDirGraph<ElemType> &operator =(const AdjMatrixDirGraph<ElemType> &g);// 赋值运算符

	int GetInDegree(int v) const;			// 返回顶点v的入度
	int GetOutDegree(int v) const;			// 返回顶点v的出度
	void Display();	                         // 显示邻接矩阵有向图
	void ShortestPathByDijkstra(int u, int *dist,int *path);	//Dijkstra单源最短路径
	void ShortestPathByFloyd(int **dist, int **path);			//Floyd全源最短路径
	vector<int> TopoSort();										//拓扑排序
};

template <class ElemType>
vector<int> AdjMatrixDirGraph<ElemType>::TopoSort() {
	vector<int> ans;
	queue<int>q;
	for(int i = 0;i < vexNum;i++) {
		if (indegree[i] == 0) {
			q.push(i);
		}
	}

	while(!q.empty()) {
		//每次找到入度为0的点来处理，加入结果数组
		int u = q.front();
		q.pop();
		ans.push_back(u);
		for(int i = 0;i < vexNum;i++) {
			if (arcs[u][i] > 0) {
				indegree[i]--;
				if (indegree[i] == 0) {
					q.push(i);
				}
			}
		}
	}
	if (ans.size() != vexNum) {
		cout <<"有环！" << endl;
	}
	RecalculateDegrees();
	return ans;
}
// Dijkstra单源最短路径（堆优化）
template <class ElemType>
void AdjMatrixDirGraph<ElemType>::ShortestPathByDijkstra(int u, int *dist, int* path)  {
	if (u < 0 || u >= vexNum)
		throw Error("u不合法!");

	// 小顶堆：(距离, 节点编号)
	priority_queue<pair<int,int>, vector<pair<int,int>>, greater<pair<int,int>>> q;

	// 初始化所有距离为无穷大
	for(int i = 0; i < vexNum; i++){
		dist[i] = DEFAULT_INFINITY;
		path[i] = -1;
		tag[i] = UNVISITED;
	}

	// 源点距离为0
	dist[u] = 0;
	q.push(make_pair(0, u));

	while (!q.empty()) {
		auto cur = q.top();
		q.pop();
		int d = cur.first;      // 当前距离
		int node = cur.second;  // 当前节点

		// 如果已经访问过，跳过
		if (tag[node] == VISITED) continue;
		tag[node] = VISITED;

		// 松弛
		for (int i = 0; i < vexNum; i++) {
			if (arcs[node][i] > 0 && tag[i] == UNVISITED) {
				if (dist[node] + arcs[node][i] < dist[i]) {
					dist[i] = dist[node] + arcs[node][i];
					path[i] = node;
					q.push(make_pair(dist[i], i));
				}
			}
		}
	}

	// 原版（O(n^2)）实现
	// for(int k = 0; k < vexNum - 1; k++){
	// 	int minpath = DEFAULT_INFINITY;
	// 	int cur = -1;
	// 	for(int j = 0; j < vexNum; j++){
	// 		if (tag[j] == UNVISITED && dist[j] < minpath){
	// 			cur = j;
	// 			minpath = dist[j];
	// 		}
	// 	}
	// 	if (cur == -1) break;
	// 	tag[cur] = VISITED;
	// 	for(int i = 0; i < vexNum; i++){
	// 		if(tag[i] == UNVISITED && arcs[cur][i] > 0 && dist[cur] + arcs[cur][i] < dist[i]){
	// 			path[i] = cur;
	// 			dist[i] = dist[cur] + arcs[cur][i];
	// 		}
	// 	}
	// }
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::ShortestPathByFloyd(int **dist, int **path) {
	for (int u = 0; u < vexNum; u++) {
		for (int v = 0; v < vexNum; v++) {
			if (arcs[u][v] > 0) {
				dist[u][v] = arcs[u][v];
			}else dist[u][v] = DEFAULT_INFINITY;
			if (u != v && dist[u][v] != 0) {
				path[u][v] = u;
			}else path[u][v] = -1;
		}
	}
	for (int k = 0;k < vexNum; k++) {
		for (int i = 0; i < vexNum; i++) {
			for (int j = 0; j < vexNum; j++) {
				if (dist[i][k] != DEFAULT_INFINITY && dist[k][j] != DEFAULT_INFINITY && dist[i][k] + dist[k][j] < dist[i][j]) {
					dist[i][j] = dist[i][k] + dist[k][j];
					path[i][j] = path[k][j];
				}
			}
		}
	}
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::RecalculateDegrees()
// 操作结果：重新计算当前有向图中各个顶点的入度和出度
{
	for (int v = 0; v < vexNum; v++) {
		indegree[v] = 0;
		outdegree[v] = 0;
	}

	for (int v = 0; v < vexNum; v++)
		for (int u = 0; u < vexNum; u++)
			if (arcs[v][u] != 0) {
				outdegree[v]++;
				indegree[u]++;
			}
}

// 有向图邻接矩阵类的实现部分
template <class ElemType>
AdjMatrixDirGraph<ElemType>::AdjMatrixDirGraph(ElemType es[], int vertexNum, int vertexMaxNum)
// 操作结果：构造顶点数据为es[]，顶点数为vertexNum，允许的顶点最大数目为vertexMaxNum，边数为0的有向图
{
	if (vertexMaxNum < 0)
    	throw Error("允许的顶点最大数目不能为负!");        // 鎶涘嚭寮傚父

	if (vertexMaxNum < vertexNum)
    	throw Error("顶点数目不能大于允许的顶点最大数目!");// 鎶涘嚭寮傚父

	vexNum = vertexNum;
	vexMaxNum = vertexMaxNum;
	arcNum = 0;

	vertexes = new ElemType[vexMaxNum];      // 生成存放顶点信息的数组
	tag = new Status[vexMaxNum];		       // 生成标志数组
	indegree = new int[vexMaxNum];
	outdegree = new int[vexMaxNum];
	arcs = (int **)new int *[vexMaxNum];    // 生成邻接矩阵
	for (int v = 0; v < vexMaxNum; v++)
		arcs[v] = new int[vexMaxNum];
	for (int v = 0; v < vexMaxNum; v++) {
		vertexes[v] = es[v];                // 复制顶点数据
		indegree[v] = 0;
		outdegree[v] = 0;
		tag[v] = UNVISITED;
		for (int u = 0; u < vexMaxNum; u++)
			arcs[v][u] = 0;                  // 初始化邻接矩阵
	}
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::Clear()
// 操作结果：将有向图的顶点数和边数置为0
{
    vexNum = 0;
	arcNum = 0;
	for (int v = 0; v < vexMaxNum; v++) {
		indegree[v] = 0;
		outdegree[v] = 0;
		tag[v] = UNVISITED;
	}
}

template <class ElemType>
bool AdjMatrixDirGraph<ElemType>::IsEmpty()
// 操作结果：如果有向图为空返回true，否则返回false
{
	return vexNum == 0;
}

template <class ElemType>
AdjMatrixDirGraph<ElemType>::~AdjMatrixDirGraph()
// 操作结果：释放对象所占用的空间
{
	delete []vertexes;					// 释放顶点数组
	delete []tag;						    // 释放标志
	delete []indegree;
	delete []outdegree;

	for (int v = 0; v < vexMaxNum; v++)	// 释放邻接矩阵数组
		delete []arcs[v];
	delete []arcs;					    // 释放邻接矩阵
}

template <class ElemType>
int AdjMatrixDirGraph<ElemType>::GetOrder(ElemType &d) const
// 操作结果：求顶点d的序号。序号从0开始，图中不存在顶点d时返回-1
{
    for (int v = 0; v < vexNum; v++)
        if (vertexes[v] == d)
		   return v;	    // 找到d存在，返回其序号
	return -1;	        // 找不到d不存在，返回-1
}

template <class ElemType>
Status AdjMatrixDirGraph<ElemType>::GetElem(int v, ElemType &d) const
// 操作结果：求序号为v的顶点值，v的取值范围为0 ≤ v < vexNum，v合法时通过d取得顶点值，函数返回ENTRY_FOUND，否则函数返回NOT_PRESENT
// 通过d取得顶点值，函数返回ENTRY_FOUND，否则函数返回NOT_PRESENT
{
	if (v < 0 || v >= vexNum)
		return NOT_PRESENT;	// v范围错，顶点元素不存在
	else	{
		d = vertexes[v];	  // 将序号v的元素值赋给d
		return ENTRY_FOUND;	// 返回元素存在
	}
}

template <class ElemType>
Status AdjMatrixDirGraph<ElemType>::SetElem(int v, const ElemType &d)
// 操作结果：设置顶点的元素值，v的取值范围为0 ≤ v < vexNum，v合法时函数返回SUCCESS，否则函数返回RANGE_ERROR
// SUCCESS，否则函数返回RANGE_ERROR
{
	if (v < 0 || v >= vexNum)
		return RANGE_ERROR;	// v范围错，顶点位置错
	else	{
		vertexes[v] = d;		// 将序号元素的值设为d
		return SUCCESS;		  // 返回修改成功
	}
}

template <class ElemType>
int AdjMatrixDirGraph<ElemType>::GetVexNum() const
// 操作结果：返回顶点个数
{
	return vexNum;
}

template <class ElemType>
int AdjMatrixDirGraph<ElemType>::GetArcNum() const
// 操作结果：返回边数
{
	return arcNum;
}

template <class ElemType>
int AdjMatrixDirGraph<ElemType>::FirstAdjVex(int v) const
// 操作结果：返回顶点v的第1个邻接点的序号
{
	if (v < 0 || v >= vexNum)
       throw Error("v不合法!");// 抛出异常

	for (int u = 0; u < vexNum; u++)
		if (arcs[v][u] != 0)
       return u;

	return -1;					// 返回-1表示无邻接点
}

template <class ElemType>
int AdjMatrixDirGraph<ElemType>::NextAdjVex(int v1, int v2) const
// 操作结果：返回顶点v1相对于v2的下一个邻接点
{
	if (v1 < 0 || v1 >= vexNum)
       throw Error("v1不合法!");	// 抛出异常
	if (v2 < 0 || v2 >= vexNum)
       throw Error("v2不合法!");	// 抛出异常
	if (v1 == v2) throw
       Error("v1不能等于v2!");		// 抛出异常

	for (int u = v2 + 1; u < vexNum; u++)
		if (arcs[v1][u] != 0)
       return u;

	return -1;						// 返回-1表示无下一个邻接点
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::InsertVex(const ElemType &d)
// 操作结果：插入顶点d
{
	if (vexNum == vexMaxNum)
    throw Error("图的顶点数目不能超过允许的最大数目!");	// 抛出异常

	vertexes[vexNum] = d;
	tag[vexNum] = UNVISITED;
	indegree[vexNum] = 0;
	outdegree[vexNum] = 0;
	for (int v = 0; v <= vexNum; v++) {
		arcs[vexNum][v] = 0;
		arcs[v][vexNum] = 0;
  }
  vexNum++;
	RecalculateDegrees();
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::InsertArc(int v1, int v2, int w)
// 操作结果：插入从v1到v2的弧
{
	if (v1 < 0 || v1 >= vexNum)
    throw Error("v1不合法!");	// 抛出异常
	if (v2 < 0 || v2 >= vexNum)
    throw Error("v2不合法!");	// 抛出异常
	if (v1 == v2)
    throw Error("v1不能等于v2!");// 抛出异常

	if (arcs[v1][v2] == 0) {
	   arcNum++;
	   arcs[v1][v2] = w;
    }
	RecalculateDegrees();
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::DeleteVex(const ElemType &d)
// 操作结果：删除元素为d的顶点
{
   int v;
   for (v = 0; v < vexNum; v++)
     if	(vertexes[v] == d)
        break;
   if (v == vexNum)
      throw Error("图中不存在要删除的顶点!");	// 抛出异常

	for (int u = 0; u < vexNum; u++)             // 删除与顶点d相关的出弧
	  if (arcs[v][u] != 0) {
		arcNum--;
	    arcs[v][u] = 0;
	  }
	for (int u = 0; u < vexNum; u++)             // 删除终点指向顶点d的入弧
	  if (u != v && arcs[u][v] != 0) {
		arcNum--;
		arcs[u][v] = 0;
	  }

   vexNum--;
   if (v < vexNum) {
      vertexes[v] = vertexes[vexNum];
	  tag[v] = tag[vexNum];
	  for (int u = 0; u < vexNum; u++)
		 arcs[v][u] = arcs[vexNum][u];
	  for (int u = 0; u < vexNum; u++)
         arcs[u][v] = arcs[u][vexNum];
	  arcs[v][v] = 0;
   }
	RecalculateDegrees();
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::DeleteArc(int v1, int v2)
// 操作结果：删除从v1到v2的弧
{
	if (v1 < 0 || v1 >= vexNum)
    throw Error("v1不合法!");	// 抛出异常
	if (v2 < 0 || v2 >= vexNum)
    throw Error("v2不合法!");	// 抛出异常
	if (v1 == v2)
    throw Error("v1不能等于v2!");// 抛出异常

	if (arcs[v1][v2] != 0) {	// 原图存在弧(v1, v2)
		arcNum--;
	    arcs[v1][v2] = 0;
    }
	RecalculateDegrees();
}

template <class ElemType>
int AdjMatrixDirGraph<ElemType>::GetInDegree(int v) const
// 操作结果：返回顶点v的入度
{
	if (v < 0 || v >= vexNum)
		throw Error("v不合法!");	// 抛出异常

	return indegree[v];
}

template <class ElemType>
int AdjMatrixDirGraph<ElemType>::GetOutDegree(int v) const
// 操作结果：返回顶点v的出度
{
	if (v < 0 || v >= vexNum)
		throw Error("v不合法!");	// 抛出异常

	return outdegree[v];
}

template <class ElemType>
Status AdjMatrixDirGraph<ElemType>::GetTag(int v) const
// 操作结果：返回顶点v的标志
{
	if (v < 0 || v >= vexNum)
    throw Error("v不合法!");	// 抛出异常

	return tag[v];
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::SetTag(int v, Status val) const
// 操作结果：设置顶点v的标志为val
{
	if (v < 0 || v >= vexNum)
    throw Error("v不合法!");	// 抛出异常

	tag[v] = val;
}

template <class ElemType>
AdjMatrixDirGraph<ElemType>::AdjMatrixDirGraph(const AdjMatrixDirGraph<ElemType> &g)
// 操作结果：由有向图的邻接矩阵g构造有向图的邻接矩阵——拷贝构造函数
{
	vexNum = g.vexNum;
	vexMaxNum = g.vexMaxNum;
	arcNum = g.arcNum;

	vertexes = new ElemType[vexMaxNum];		// 生成顶点信息数组
	tag = new Status[vexMaxNum];			// 生成标志数组
	indegree = new int[vexMaxNum];
	outdegree = new int[vexMaxNum];
	arcs = (int **)new int *[vexMaxNum];	// 生成邻接矩阵
	for (int v = 0; v < vexMaxNum; v++)
		arcs[v] = new int[vexMaxNum];

	for (int v = 0; v < vexNum; v++)	{	// 复制顶点信息数组
		vertexes[v] = g.vertexes[v];
		tag[v] = g.tag[v];
		indegree[v] = 0;
		outdegree[v] = 0;
		for (int u = 0; u < vexNum; u++)
			arcs[v][u] = g.arcs[v][u];
	}
	RecalculateDegrees();
}

template <class ElemType>
AdjMatrixDirGraph<ElemType> &AdjMatrixDirGraph<ElemType>::operator =(const AdjMatrixDirGraph<ElemType> &g)
// 操作结果：将有向图的邻接矩阵g赋值给当前有向图的邻接矩阵——赋值运算符
{
	if (&g != this)	{
	  delete []vertexes;				// 释放顶点数组
	  delete []tag;						  // 释放标志
	  delete []indegree;
	  delete []outdegree;

	  for (int v = 0; v < vexMaxNum; v++)	// 释放邻接矩阵数组
       delete []arcs[v];
    delete []arcs;					  // 释放邻接矩阵
	  vexNum = g.vexNum;
    vexMaxNum = g.vexMaxNum;
	  arcNum = g.arcNum;

	  vertexes = new ElemType[vexMaxNum];	 // 生成顶点信息数组
	  tag = new Status[vexMaxNum];			   // 生成标志数组
	  indegree = new int[vexMaxNum];
	  outdegree = new int[vexMaxNum];
	  arcs = (int **)new int *[vexMaxNum]; // 生成邻接矩阵
	  for (int v = 0; v < vexMaxNum; v++)
		  arcs[v] = new int[vexMaxNum];

	  for (int v = 0; v < vexNum; v++)	{	 // 复制顶点信息数组
		  vertexes[v] = g.vertexes[v];
		  tag[v] = g.tag[v];
		  indegree[v] = 0;
		  outdegree[v] = 0;
		  for (int u = 0; u < vexNum; u++)
		    arcs[v][u] = g.arcs[v][u];
	  }
	  RecalculateDegrees();
	}
	return *this;
}

template <class ElemType>
void AdjMatrixDirGraph<ElemType>::Display()
// 操作结果：显示邻接矩阵有向图
{

	for (int v = 0; v < vexNum; v++)
 		cout << "\t" << vertexes[v];
	cout << endl;

	for (int v = 0; v < vexNum; v++)	{
		cout << vertexes[v];
		for (int u = 0; u < vexNum; u++)
 			cout << "\t" << arcs[v][u];
		cout << endl;
	}
}

#endif
