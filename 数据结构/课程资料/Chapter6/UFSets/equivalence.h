#ifndef __ELEM_NODE_H__
#define __ELEM_NODE_H__


// 并查集元素结点类
template <class ElemType>
struct ElemNode 
{
// 数据成员:
	ElemType data;				// 数据域
	int parent;	                // 双亲域 
};

#endif


#ifndef __SIMPLE_EQUIVALENCE_H__				// 如果没有定义__SIMPLE_EQUIVALENCE_H__
#define __SIMPLE_EQUIVALENCE_H__				// 那么定义__SIMPLE_EQUIVALENCE_H__

// 并查集
template <class ElemType>
class Equivalence
{
protected:
// 并查集的数据成员:
	ElemNode<ElemType> *set;					// 存储结点的双亲
	int size;									// 结点个数

// 辅助函数
    int Find(ElemType e);

public:
// 抽象数据类型方法声明及重载编译系统默认方法声明:
	Equivalence(ElemType es[], int sz);					// 构造sz个单结点树(等价类)
	virtual ~Equivalence();				// 析构函数
	ElemType GetElem(int p)const;
	int GetOrder(ElemType e)const;
	void Union(ElemType a, ElemType b);					// 合并a与b所在的等价类
	bool Differ(ElemType a, ElemType b);					// 如果a与b不在同一棵树上，返回true，否则返回false
	Equivalence(const Equivalence &copy);				// 复制构造函数
	Equivalence &operator =(const Equivalence &copy);	// 赋值运算符
};

                                                                                                                                       
// 并查集的实现部分
template <class ElemType>
Equivalence<ElemType>::Equivalence(ElemType es[], int sz)
// 操作结果：构造sz个单结点树(等价类)
{
	size = sz;									// 容量
	set = new ElemNode<ElemType>[size];						// 分配空间
	for (int i = 0; i < size; i++) {
        set[i].data = es[i];
		set[i].parent = -1;							// 每个结点构成单结点树形成的等价类
    }
}

template <class ElemType>
int Equivalence<ElemType>::Find(ElemType e)
// 查找结点e所在树的根，路径长度大于2时进行折叠
{
    int p = 0;
    while (p < size && set[p].data != e)
        p++;
	if (p == size)
		throw Error("元素不存在!");					// 抛出异常

	int root = p;
	int len = 0;
	while (set[root].parent > -1) {
		root = set[root].parent;
		len++;
	}

	if (len <= 2)//不用压缩
		return root;

	int current = p;
	while (current != root) {//一路压缩，把路上的节点的parent都指向root
		int parent = set[current].parent;
		set[current].parent = root;
		current = parent;
	}

	return root;
}

template <class ElemType>
Equivalence<ElemType>::~Equivalence()
// 操作结果：释放对象占用的空间——析构函数
{
	delete []set;							// 释放数组parent
}

template <class ElemType>
ElemType Equivalence<ElemType>::GetElem(int p) const
// 操作结果：查找结点p所在树的根
{
	if (p < 0 || p >= size)
		throw Error("元素不存在!");					// 抛出异常
	return set[p].data;									// 返回根
}

template <class ElemType>
int Equivalence<ElemType>::GetOrder(ElemType e) const
// 操作结果：查找结点p所在树的根
{
    int p = 0;
    while (p < size && set[p].data != e)
        p++;
	if (p == size)
		throw Error("元素不存在!");					// 抛出异常
	return p;									// 返回根
}

template <class ElemType>
void Equivalence<ElemType>::Union(ElemType a, ElemType b)
// 操作结果：合并a与b所在的等价类
{
	int root1 = Find(a);						// 查找a所在树(等价类)的根		
	int root2 = Find(b);						// 查找b所在树(等价类)的根		
	if (root1 != root2) {
		int temp = set[root1].parent + set[root2].parent;
       if (set[root1].parent <= set[root2].parent) {
			set[root1].parent = temp;
       		set[root2].parent = root1;
       }else {
			set[root2].parent = temp;
       		set[root1].parent = root2;
       }
    }
}

template <class ElemType>
bool Equivalence<ElemType>::Differ(ElemType a, ElemType b)
// 操作结果：如果a与b不在同一棵树上，返回true，否则返回false
{
	int root1 = Find(a);						// 查找a所在树(等价类)的根		
	int root2 = Find(b);						// 查找b所在树(等价类)的根		
	return root1 != root2;						// 比较树(等价类)的根
}

template <class ElemType>
Equivalence<ElemType>::Equivalence(const Equivalence &copy)
// 操作结果：由copy构造新对象——复制构造函数
{
	size = copy.size;							// 容量
	set = new ElemNode<ElemType>[size];						// 分配空间
	for (int i = 0; i < size; i++) {
		set[i].parent = copy.set[i].parent;				// 复制parent的每个元素
		set[i].data = copy.set[i].data;				// 复制parent的每个元素
    }
}

template <class ElemType>
Equivalence<ElemType> &Equivalence<ElemType>::operator=(const Equivalence<ElemType> &copy)
// 操作结果：将copy赋值给当前对象——赋值运算符
{
	if (&copy != this)	{
		size = copy.size;						// 容量
		delete []set;						// 释放空间
	    set = new ElemNode<ElemType>[size];						// 分配空间
	    for (int i = 0; i < size; i++) {
		    set[i].parent = copy.set[i].parent;				// 复制parent的每个元素
		    set[i].data = copy.set[i].data;				// 复制parent的每个元素
         }
	}
	return *this;
}

#endif
