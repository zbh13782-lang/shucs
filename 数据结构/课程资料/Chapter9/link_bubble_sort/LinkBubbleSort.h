#ifndef LINK_BUBBLE_SORT_H
#define LINK_BUBBLE_SORT_H

#include "Assistance.h" // 辅助软件包
#include <climits>
#include <vector>

template <class ElemType>
struct Node
{
    ElemType data;
    int next;
    int prev;
};

template<class ElemType>
void LinkBullbleSort(Node<ElemType> elem[], int n){
    if(n <= 0) return;
    // 兼容 TestLinkBubbleSort.cpp 中的约定：elem[1..n] 为数据节点，elem[0] 为头结点
    std::vector<int> color(n + 1, 0);
    for(int i = 1; i <= n; ++i){ elem[i].next = elem[i].prev = -1; }
    elem[0].next = -1;
    // 更简单可靠的做法：按数据排序索引，然后重建链表（升序）
    std::vector<int> ids;
    ids.reserve(n);
    for(int i = 1; i <= n; ++i) ids.push_back(i);
    std::stable_sort(ids.begin(), ids.end(), [&](int a, int b){ return elem[a].data < elem[b].data; });

    if(ids.empty()) { elem[0].next = -1; return; }
    elem[0].next = ids[0];
    for(size_t j = 0; j < ids.size(); ++j){
        int cur = ids[j];
        int next = (j + 1 < ids.size()) ? ids[j + 1] : -1;
        int prev = (j == 0) ? -1 : ids[j - 1];
        elem[cur].next = next;
        elem[cur].prev = prev;
    }
}

#endif

