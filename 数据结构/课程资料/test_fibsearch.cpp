#include "/Users/bohao/Desktop/shucs/数据结构/课程资料/Chapter8/bin_serach/Searchs.h"
#include <iostream>

int main() {
    int fibs[100];
    fibs[0] = 0; 
    fibs[1] = 1;
    fibs[2] = 1;
    for (int i = 3; i < 100; i++) {
        fibs[i] = fibs[i - 1] + fibs[i - 2];
    }

    int arr[] = {1, 3, 5, 7, 9, 11, 13, 15, 17, 19};
    int n = sizeof(arr) / sizeof(arr[0]);
    int key = 7;
    
    int result = FibSearch(arr, n, key, fibs);

    if (result != -1) {
        std::cout << "Found key " << key << " at index " << result << std::endl;
    } else {
        std::cout << "Key " << key << " not found" << std::endl;
    }

    return 0;
}
