#include "AdjMatrixDirGraph.h"
#include <iostream>
using namespace std;

int main() {
    char vexs[] = {'A', 'B', 'C', 'D', 'E'};
    int m[5][5] = {
        {0, 10, 0, 30, 100},
        {0, 0, 50, 0, 0},
        {0, 0, 0, 0, 10},
        {0, 0, 20, 0, 60},
        {0, 0, 0, 0, 0},
    };
    int n = 5;

    AdjMatrixDirGraph<char> g(vexs, n, 7);

    for (int u = 0; u < n; u++)
        for (int v = 0; v < n; v++)
            if (m[u][v] > 0) g.InsertArc(u, v, m[u][v]);

    // Display
    cout << "=== Display Graph ===" << endl;
    g.Display();

    // In/Out Degree
    cout << "\n=== In/Out Degree ===" << endl;
    for (int i = 0; i < g.GetVexNum(); i++) {
        char e;
        g.GetElem(i, e);
        cout << "Vertex " << e << ": In=" << g.GetInDegree(i) << ", Out=" << g.GetOutDegree(i) << endl;
    }

    // Dijkstra
    cout << "\n=== Dijkstra from A(0) ===" << endl;
    int *dist = new int[g.GetVexNum()];
    int *path = new int[g.GetVexNum()];
    g.ShortestPathByDijkstra(0, dist, path);
    for (int i = 0; i < g.GetVexNum(); i++) {
        char e;
        g.GetElem(i, e);
        if (dist[i] < DEFAULT_INFINITY)
            cout << "  To " << e << ": dist=" << dist[i] << endl;
        else
            cout << "  To " << e << ": unreachable" << endl;
    }
    delete[] dist;
    delete[] path;

    //Floyd
    cout << "\n=== Floyd ===" << endl;
    int **dist2 = new int*[g.GetVexNum()];
    int **path2 = new int*[g.GetVexNum()];
    for (int i = 0; i < g.GetVexNum(); i++) {
        dist2[i] = new int[g.GetVexNum()];
        path2[i] = new int[g.GetVexNum()];
    }
    g.ShortestPathByFloyd(dist2, path2);
    for (int i = 0; i < g.GetVexNum(); i++) {
        for (int j = 0; j < g.GetVexNum(); j++) {
            if (i != j && dist2[i][j] < DEFAULT_INFINITY) {
                char e1, e2;
                g.GetElem(i, e1);
                g.GetElem(j, e2);
                cout << "  " << e1 << "->" << e2 << ": " << dist2[i][j] << endl;
            }
        }
    }

    // TopoSort
    cout << "\n=== TopoSort ===" << endl;
    vector<int> result = g.TopoSort();
    cout << "Result: ";
    for (size_t i = 0; i < result.size(); i++) {
        char e;
        g.GetElem(result[i], e);
        cout << e << " ";
    }
    cout << endl;

    return 0;
}
