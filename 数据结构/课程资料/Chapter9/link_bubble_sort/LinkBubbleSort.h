#ifndef LINK_BUBBLE_SORT_H
#define LINK_BUBBLE_SORT_H

#include "Assistance.h" // 辅助软件包

template <class ElemType>
struct Node
{
    ElemType data;
    int next;
    int prev;
};

// 交换相邻结点（只改指针，不搬数据）
// a 在前，b = elem[a].next 在后
template <class ElemType>
void SwapAdjacent(Node<ElemType> elem[], int a)
{
    int b = elem[a].next;
    if (b == -1) return;

    int preA = elem[a].prev;
    int nxtB = elem[b].next;

    if (preA == -1) elem[0].next = b;
    else elem[preA].next = b;

    elem[b].prev = preA;
    elem[b].next = a;

    elem[a].prev = b;
    elem[a].next = nxtB;

    if (nxtB != -1) elem[nxtB].prev = a;
}

// 冒泡排序1：每轮把最大值放到最后
template<class ElemType>
void LinkBubbleSortMaxToEnd(Node<ElemType> elem[], int n)
{
    if (n <= 1) {
        if (n == 0) elem[0].next = -1;
        return;
    }

    int rightBound = -1; // 已就位后缀的前边界（右侧为有序）

    while (true) {
        bool swapped = false;
        int p = elem[0].next;

        if (p == -1 || elem[p].next == rightBound) break;

        while (elem[p].next != rightBound) {
            int q = elem[p].next;
            if (elem[p].data > elem[q].data) {
                SwapAdjacent(elem, p);
                swapped = true;
                // p 下标对应的结点被换到后面，继续和后继比较
            }
            else {
                p = q;
            }
        }

        // 本轮最后一个参与比较的位置已经是当前最大值
        rightBound = p;
        if (!swapped) break;
    }
}

// 冒泡排序2：双向冒泡（每轮最大放最后、最小放最前）
template<class ElemType>
void LinkBubbleSortMinMax(Node<ElemType> elem[], int n)
{
    if (n <= 1) {
        if (n == 0) elem[0].next = -1;
        return;
    }

    int leftBound = -1;   // 已就位前缀的后边界（左侧为有序）
    int rightBound = -1;  // 已就位后缀的前边界（右侧为有序）

    while (true) {
        // 正向一趟：最大值冒到右端
        bool swappedForward = false;
        int p = (leftBound == -1) ? elem[0].next : elem[leftBound].next;

        if (p == -1 || elem[p].next == rightBound) break;

        while (elem[p].next != rightBound) {
            int q = elem[p].next;
            if (elem[p].data > elem[q].data) {
                SwapAdjacent(elem, p);
                swappedForward = true;
            }
            else {
                p = q;
            }
        }
        rightBound = p;

        if (!swappedForward) break;

        // 反向一趟：最小值冒到左端
        bool swappedBackward = false;
        p = elem[rightBound].prev;

        while (p != -1 && p != leftBound) {
            int q = elem[p].next;
            if (elem[p].data > elem[q].data) {
                int preP = elem[p].prev;
                SwapAdjacent(elem, p);
                swappedBackward = true;
                p = preP;
            }
            else {
                p = elem[p].prev;
            }
        }

        int firstUnsorted = (leftBound == -1) ? elem[0].next : elem[leftBound].next;
        leftBound = firstUnsorted;

        if (!swappedBackward) break;
        if (leftBound == rightBound) break;
    }
}

// 兼容旧函数名：默认使用算法1
template<class ElemType>
void LinkBullbleSort(Node<ElemType> elem[], int n)
{
    LinkBubbleSortMaxToEnd(elem, n);
}

#endif

