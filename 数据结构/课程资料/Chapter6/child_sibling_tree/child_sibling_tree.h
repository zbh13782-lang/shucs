#ifndef __CHILD_SIBLING_TREE_H__
#define __CHILD_SIBLING_TREE_H__

#include "lk_queue.h"						// 
#include "child_sibling_tree_node.h"		// ֵܱʾ

// ֵܱʾ
template <class ElemType>
class ChildSiblingTree
{
protected:
//  ݳԱ:
	ChildSiblingTreeNode<ElemType> *root;			// ָ 

//	:
	void Destroy(ChildSiblingTreeNode<ElemType> * &r);		// rΪ
	void PreRootOrder(ChildSiblingTreeNode<ElemType> *r, void (*Visit)(const ElemType &)) const;	
		// ȸrΪ 
	void PostRootOrder(ChildSiblingTreeNode<ElemType> *r, void (*Visit)(const ElemType &)) const;
		// rΪ(油룩 
	int NodeCount(ChildSiblingTreeNode<ElemType> *r) const;	// rΪĽ
	int Height(ChildSiblingTreeNode<ElemType> *r) const;	// rΪĸ(油룩 
	int LeafCount(ChildSiblingTreeNode<ElemType> *r) const;	//  r为的叶子节点数
	int Degree(ChildSiblingTreeNode<ElemType> *r) const;	// rΪĶ
	ChildSiblingTreeNode<ElemType> *Parent(ChildSiblingTreeNode<ElemType> *r, 
		const ChildSiblingTreeNode<ElemType> *cur) const;	//  cur˫
	ChildSiblingTreeNode<ElemType> *CopyTree(ChildSiblingTreeNode<ElemType> *copy);	
		// 
	ChildSiblingTreeNode<ElemType> *CreateTreeGhelp(ElemType items[], int parents[], int r, int n);
		// ԪΪitems[],Ӧ˫Ϊparents[],λΪr,Ϊn ĸ

public:
//  ֵܱʾ෽:
	ChildSiblingTree();									// ޲Ĺ캯
	virtual ~ChildSiblingTree();						// 
	ChildSiblingTreeNode<ElemType> * GetRoot() const;	//  ĸ
	bool IsEmpty() const;								// жǷΪ
	Status GetElem(ChildSiblingTreeNode<ElemType> *cur, ElemType &e) const;
		// e Ԫֵ
	Status SetElem(ChildSiblingTreeNode<ElemType> *cur, const ElemType &e);
		// curֵΪe
	void PreRootOrder(void (*Visit)(const ElemType &)) const;		// ȸ
	void PostRootOrder(void (*Visit)(const ElemType &)) const;		// ĺ
	void LevelOrder(void (*Visit)(const ElemType &)) const;			// Ĳα
	int NodeCount() const;								            // Ľ
	int NodeDegree(ChildSiblingTreeNode<ElemType> *cur) const;	    // curĶ
	int Degree() const;									            // Ķ
	ChildSiblingTreeNode<ElemType> *FirstChild(ChildSiblingTreeNode<ElemType> *cur) const;	
		// curĵһ
	ChildSiblingTreeNode<ElemType> *NextSibling(ChildSiblingTreeNode<ElemType> *cur) const;				
		// curһֵ
	ChildSiblingTreeNode<ElemType> *Parent(ChildSiblingTreeNode<ElemType> *cur) const;
		// cur˫
	Status InsertChild(ChildSiblingTreeNode<ElemType> *cur, int i, const ElemType &e);	
		// ԪeΪcurĵi
	Status DeleteChild(ChildSiblingTreeNode<ElemType> *cur, int i);// ɾcurĵi
	int	Height() const;									//  ĸ
	int LeafCount() const;                                               //  叶子节点数
	int BinaryHeight(ChildSiblingTreeNode<ElemType> *r) const;          //  二叉树高度
	int NumOfSiblings(ChildSiblingTreeNode<ElemType> *cur) const;      //  节点的兄弟数
	ChildSiblingTree(const ElemType &e);				// ԪeΪ
	ChildSiblingTree(const ChildSiblingTree<ElemType> &copy);	// ƹ캯
	ChildSiblingTree(ElemType items[], int parents[], int n);
		// ԪΪitems[],Ӧ˫Ϊparents[],λΪr,Ϊn
	ChildSiblingTree(ChildSiblingTreeNode<ElemType> *r);// rΪ
	ChildSiblingTree<ElemType> &operator=(const ChildSiblingTree<ElemType>& copy);	
		// ظֵ
};

template <class ElemType>
void DisplayTWithConcaveShape(const ChildSiblingTree<ElemType> &t, ChildSiblingTreeNode<ElemType> *r, int level);
	// ʾʾlevelΪĲΪ1
template <class ElemType>
void DisplayTWithConcaveShape(const ChildSiblingTree<ElemType> &t);
	// ʾʾ

// ֵܱʾʵֲ

template <class ElemType>
ChildSiblingTree<ElemType>::ChildSiblingTree()
// һ
{
	root = NULL;					// ʾΪ
}

template <class ElemType>
void ChildSiblingTree<ElemType>::Destroy(ChildSiblingTreeNode<ElemType> * &r)
// rΪ
{
    ChildSiblingTreeNode<ElemType> *p;
	if (r != NULL)	{
		for (p = FirstChild(r); p != NULL; p = NextSibling(p))
			Destroy(p);		// 
		delete r;				// ٸ
		r = NULL;
	}
}

template <class ElemType>
ChildSiblingTree<ElemType>::~ChildSiblingTree()
// --캯
{
	Destroy(root);
}

template <class ElemType>
ChildSiblingTreeNode<ElemType> *ChildSiblingTree<ElemType>::GetRoot() const
//  ĸ
{
	return root;
}

template <class ElemType>
bool ChildSiblingTree<ElemType>::IsEmpty() const
// жǷΪ
{
	return root == NULL;
}

template <class ElemType>
Status ChildSiblingTree<ElemType>::GetElem(ChildSiblingTreeNode<ElemType> *cur, ElemType &e) const
// e curԪֵ,ڽcur, NOT_PRESENT, ENTRY_FOUND
{
	if (cur == NULL)
		return NOT_PRESENT;	
	else	{
		e = cur->data;			// e Ԫֵ
		return ENTRY_FOUND;		//  ENTRY_FOUND
	}
}

template <class ElemType>
Status ChildSiblingTree<ElemType>::SetElem(ChildSiblingTreeNode<ElemType> *cur, const ElemType &e)
// ڽcur, FAIL, SUCCESS,curֵΪe
{
	if (cur == NULL)	
		return FAIL;
	else	{
		cur->data = e;			// curֵΪe
		return SUCCESS;			//  SUCCESS
	}
}

template <class ElemType>
void ChildSiblingTree<ElemType>::PreRootOrder(ChildSiblingTreeNode<ElemType> *r, 
	void (*Visit)(const ElemType &)) const
// ȸζrΪÿԪصú(*visit) 
{
    ChildSiblingTreeNode<ElemType> *p;
	if (r != NULL)	{	
		(*Visit)(r->data);			// ʸ
		for (p = FirstChild(r); p != NULL;	p = NextSibling(p))
			PreRootOrder(p, Visit);// ȸÿ
	}
}

template <class ElemType>
void ChildSiblingTree<ElemType>::PreRootOrder(void (*Visit)(const ElemType &)) const
// ȸζÿԪصú(*visit) 
{
	PreRootOrder(GetRoot(), Visit);
}



template <class ElemType>
void ChildSiblingTree<ElemType>::LevelOrder(void (*Visit)(const ElemType &)) const
// α
{
	LinkQueue<ChildSiblingTreeNode<ElemType> *> q;	// ж 
	ChildSiblingTreeNode<ElemType> *cur, *p;
	
	if (root != NULL) q.EnQueue(root);			   // ǿ,ָ
	while (!q.Empty())	{
		q.DelQueue(cur);						   //  ͷΪǰcur 
		(*Visit)(cur->data);					   // ʵǰcur
		for (p = FirstChild(cur); p != NULL;  p = NextSibling(p))
			q.EnQueue(p);					       // νcurĺӽָ
	}
}

template <class ElemType>
int ChildSiblingTree<ElemType>::NodeCount(ChildSiblingTreeNode<ElemType> *r) const
//  rΪĽ
{
    ChildSiblingTreeNode<ElemType> *p;
	if (r == NULL) return 0;			// Ϊ0
	else	{
		int subTreeNodeCountSum = 0;
		for (p = FirstChild(r); p != NULL;  p = NextSibling(p))
			subTreeNodeCountSum += NodeCount(p);// ۼ
		return 1 + subTreeNodeCountSum;	   // ǿΪĽ֮ټ1
	}
}

template <class ElemType>
int ChildSiblingTree<ElemType>::NodeCount() const
//  Ľ
{
	return NodeCount(root);	
}

template <class ElemType>
int ChildSiblingTree<ElemType>::NodeDegree(ChildSiblingTreeNode<ElemType> *cur) const
//  curĶ
{
    ChildSiblingTreeNode<ElemType> *p;
	int count = 0;
	for (p = FirstChild(cur); p != NULL;    p = NextSibling(p))
		count++;					// ԺӸм
	return count;
}

template <class ElemType>
int ChildSiblingTree<ElemType>::Degree(ChildSiblingTreeNode<ElemType> *r) const
//  rΪĶ
{
    ChildSiblingTreeNode<ElemType> *p;
	int d = 0;
	int maxSubTreeDegree = 0;	// ȵ 
	for (p = FirstChild(r); p != NULL;  p = NextSibling(p))	{	
		d++;					// ԺӸм
		int subTreeDegree = Degree(p);	//  pΪ
		maxSubTreeDegree = (maxSubTreeDegree < subTreeDegree) ? subTreeDegree : maxSubTreeDegree;
			// ֵ
	}
	return (d < maxSubTreeDegree) ? maxSubTreeDegree : d;
}

template <class ElemType>
int ChildSiblingTree<ElemType>::Degree() const
//  Ķ
{
	return Degree(root);
}

template <class ElemType>
ChildSiblingTreeNode<ElemType> *ChildSiblingTree<ElemType>::FirstChild(ChildSiblingTreeNode<ElemType> *cur) const
// cur޺,򷵻NULL,򷵻curĵһ,
{
	if (cur == NULL)
		return NULL;				// ս޺		
	else
		return cur->firstChild;		// firstChildΪһ
}

template <class ElemType>
ChildSiblingTreeNode<ElemType> *ChildSiblingTree<ElemType>::NextSibling(ChildSiblingTreeNode<ElemType> *cur) const
// curΪջûһֵ,򷵻NULL,򷵻curһֵ
{
	if (cur == NULL)
		return NULL;				// սֵ
	else
		return cur->nextSibling;	// nextSiblingΪһֵ
}

template <class ElemType>
ChildSiblingTreeNode<ElemType> *ChildSiblingTree<ElemType>::Parent(ChildSiblingTreeNode<ElemType> *r, 
	const ChildSiblingTreeNode<ElemType> *cur) const
// rΪ, cur˫
{
	if (r == NULL) return NULL;				// ն
	
	ChildSiblingTreeNode<ElemType> *p;		//  
	for (p = FirstChild(r); p != NULL;	p = NextSibling(p))
		if (p == cur) return r;				// currĺ
	
	for (p = FirstChild(r); p != NULL;	p = NextSibling(p))	{
		ChildSiblingTreeNode<ElemType> *q;
		q = Parent(p, cur);			        // cur˫	
		if (q != NULL) return q;			// ˫
	}
	
	return NULL;							// δҵ˫
}



template <class ElemType>
ChildSiblingTreeNode<ElemType> *ChildSiblingTree<ElemType>::Parent(ChildSiblingTreeNode<ElemType> *cur) const
// cur˫
{
	return Parent(root, cur);
}

template <class ElemType>
Status ChildSiblingTree<ElemType>::InsertChild(ChildSiblingTreeNode<ElemType> *cur, int i, const ElemType &e)
// ԪزΪcurĵi,ɹ,򷵻SUCCESS,򷵻FAIL
{
	if (cur == NULL) return FAIL;
	if (i < 1 || i > NodeDegree(cur) + 1) return FAIL;

	ChildSiblingTreeNode<ElemType> *newNode = new ChildSiblingTreeNode<ElemType>(e);
 	    // ½ռ 
	if (i == 1)	{
        newNode->nextSibling = cur->firstChild; 
		cur->firstChild = newNode;				// newNodeΪcurĵһ 
	}	
	else {
	    ChildSiblingTreeNode<ElemType> *p = FirstChild(cur);// ȡcurĺ 
		for (int k = 1; k < i - 1; k++)
		  p = NextSibling(p);       // λõǰһֵp 
        newNode->nextSibling = p->nextSibling; 
	    p->nextSibling = newNode;
	}    
	return SUCCESS;
}

template <class ElemType>
Status ChildSiblingTree<ElemType>::DeleteChild(ChildSiblingTreeNode<ElemType> *cur, int i)
// ɾcurĵi,ɾɹ, SUCCESS, FAIL
{
    ChildSiblingTreeNode<ElemType> *p, *q;

	if (i < 0 && i > NodeDegree(cur)) return FAIL;	// λòȷʧ
	
	if (i == 1)	{
		p = cur->firstChild;
		cur->firstChild = p->nextSibling;		// ɾcurĵ1
	}
	else	{
		q = FirstChild(cur);
		for (int n = 1; n < i - 1; n++)
            q = NextSibling(q);			// curĵi - 1
		p = q->nextSibling;	
		q->nextSibling = p->nextSibling;		// ɾi
	}
	Destroy(p);							        // ٵi
	return SUCCESS;								// زɹ
}

template <class ElemType>
ChildSiblingTree<ElemType>::ChildSiblingTree(const ElemType &e)
// ԪeΪ
{
	root = new ChildSiblingTreeNode<ElemType>(e);	// ɸ
}

template <class ElemType>
ChildSiblingTreeNode<ElemType> *ChildSiblingTree<ElemType>::CopyTree(ChildSiblingTreeNode<ElemType> *troot)
// trootΪƳµ, ĸ
{
	if (troot == NULL)
		return NULL;					// նΪ	
	else	{	// Ʒǿն
		ChildSiblingTreeNode<ElemType> *r = new ChildSiblingTreeNode<ElemType>(troot->data);	// Ƹ
		ChildSiblingTreeNode<ElemType> *subTreeRoot, *cur, *p;
		for (p = FirstChild(troot); p != NULL;	p = NextSibling(p)){	// 
			subTreeRoot = CopyTree(p);	// 
			if (r->firstChild == NULL)		{
				r->firstChild = subTreeRoot;	// subTreeRootΪ׺	
				cur = subTreeRoot;				// cur¸Ƶĸ
			}
			else	{
				cur->nextSibling = subTreeRoot;// subTreeRootΪһֵ
				cur = subTreeRoot;				// cur¸Ƶĸ
			}
		}
		return r;
	}
}

template <class ElemType>
ChildSiblingTree<ElemType>::ChildSiblingTree(const ChildSiblingTree<ElemType> &t)
// ֪ƹ캯
{
	root = CopyTree(t.GetRoot());
}
  
template <class ElemType>
ChildSiblingTreeNode<ElemType> *ChildSiblingTree<ElemType>::CreateTreeGhelp(ElemType elems[], int parents[], int r, int n)
// ԪΪitems[],Ӧ˫Ϊparents[],λΪr,Ϊnĸ
{
	if (r >= 0 && r < n){
		ChildSiblingTreeNode<ElemType> *rt = new ChildSiblingTreeNode<ElemType>(elems[r]);	// Ƹ
		ChildSiblingTreeNode<ElemType> *subTreeRoot, *cur;
		for (int i = 0; i < n; i++)	{	// rĺ
			if (parents[i] == r)	{	// posΪ
				subTreeRoot = CreateTreeGhelp(elems, parents, i, n);
				if (rt->firstChild == NULL)	{	// subTreeRootΪrtһĸ
					rt->firstChild = subTreeRoot;	
					cur = subTreeRoot;	        // cur¸Ƶĸ
				}
				else{	               // subTreeRootΪcurһֵ
					cur->nextSibling = subTreeRoot;
					cur = subTreeRoot;
				}
			}
		}
		return rt;
	}
	else return NULL;									// rǷ
}


template <class ElemType>
ChildSiblingTree<ElemType>::ChildSiblingTree(ElemType elems[], int parents[], int n)
// ԪΪitems[],Ӧ˫Ϊparents[],λΪ0,Ϊn
{
	root = CreateTreeGhelp(elems, parents, 0, n);	// ø
}

template <class ElemType>
ChildSiblingTree<ElemType>::ChildSiblingTree(ChildSiblingTreeNode<ElemType> *r)
// rΪ
{
	root = r;
}


template <class ElemType>
ChildSiblingTree<ElemType> &ChildSiblingTree<ElemType>::operator=(const ChildSiblingTree<ElemType> &copy)
// ֪copyƵǰ--ֵ
{
	if (&copy != this)	{
		Destroy(root);						// 
		root = CopyTree(copy.GetRoot());
	}
	return *this;
}

template <class ElemType>
void DisplayTWithConcaveShape(const ChildSiblingTree<ElemType> &t, 
	ChildSiblingTreeNode<ElemType> *r, int level)
// ʾʾlevelΪĲΪ1
{
    ChildSiblingTreeNode<ElemType> *p;
	if (r != NULL)	{
		cout<<endl;									//ʾ	
		for(int i = 0; i < level - 1; i++)
			cout<<"   ";								//ȷڵlevelʾ
		ElemType e;
		t.GetElem(r, e);							// ȡrԪֵ
		cout << e;									// ʾԪֵ
		for (p = t.FirstChild(r); p != NULL;	p = t.NextSibling(p))
			DisplayTWithConcaveShape(t, p, level + 1);// ʾ
	}
}

template <class ElemType>
void DisplayTWithConcaveShape(const ChildSiblingTree<ElemType> &t)
// ʾʾ
{
	DisplayTWithConcaveShape(t, t.GetRoot(), 1);// øʵְʾʾ
	cout << endl;									// 
}

template <class ElemType>
void ChildSiblingTree<ElemType>::PostRootOrder(ChildSiblingTreeNode<ElemType> *r,
    void (*Visit)(const ElemType &)) const
{
	ChildSiblingTreeNode<ElemType> *p;
	if (r != NULL) {
		for (p = FirstChild(r); p != NULL;	p = NextSibling(p))
			PostRootOrder(p, Visit);
		(*Visit)(r->data);
	}
}

template <class ElemType>
void ChildSiblingTree<ElemType>::PostRootOrder(void (*Visit)(const ElemType &)) const
// ζÿԪصú(*visit)
{
	PostRootOrder(GetRoot(), Visit);
}

template <class ElemType>
int ChildSiblingTree<ElemType>::Height(ChildSiblingTreeNode<ElemType> *r) const
{
	ChildSiblingTreeNode<ElemType> *p;
	if (r == nullptr) {
		return 0;
	}
	int res = 0;
	for (p = FirstChild(r); p != NULL;	p = NextSibling(p)) {
		res = max(res,Height(p));
	}
	return res + 1;
}

template <class ElemType>
int ChildSiblingTree<ElemType>::Height() const
//  ĸ
{
	return Height(root);
}

template <class ElemType>
int ChildSiblingTree<ElemType>::LeafCount(ChildSiblingTreeNode<ElemType> *r) const
//  r为的叶子节点数
{
	if (r == NULL) {
		return 0;
	}
	if (r->firstChild == NULL) {
		return 1;
	}
	int count = 0;
	for (ChildSiblingTreeNode<ElemType> *p = r->firstChild; p != NULL; p = p->nextSibling) {
		count += LeafCount(p);
	}
	return count;
}

template <class ElemType>
int ChildSiblingTree<ElemType>::LeafCount() const
//  叶子节点数
{
	return LeafCount(root);
}

template <class ElemType>
int ChildSiblingTree<ElemType>::BinaryHeight(ChildSiblingTreeNode<ElemType> *r) const
//  二叉树高度
{
	if (r == NULL) {
		return 0;
	}
	int leftHeight = BinaryHeight(r->firstChild);
	int rightHeight = BinaryHeight(r->nextSibling);
	return 1 + max(leftHeight, rightHeight);
}

template <class ElemType>
int ChildSiblingTree<ElemType>::NumOfSiblings(ChildSiblingTreeNode<ElemType> *cur) const
//  节点的兄弟数
{
	if (cur == NULL || root == NULL) {
		return 0;
	}

	ChildSiblingTreeNode<ElemType> *par = Parent(cur);
	if (par == NULL) {
		return 0;
	}

	int count = 0;
	for (ChildSiblingTreeNode<ElemType> *p = FirstChild(par); p != NULL; p = NextSibling(p)) {
		if (p != cur) {
			count++;
		}
	}
	return count;
}

#endif
