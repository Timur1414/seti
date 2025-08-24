// Для определения оптимального маршрута используется алгоритм Дейкстры

const int MAX_NODES = 1024;
const int INF = 100000;
int n;
int dist[MAX_NODES][MAX_NODES];

enum class Label {
    permanent,
    tentative
};

struct State {  // рабочий путь
    int predecessor;  // предыдущий узел
    int length;  // расстояние от источника до этого узла
    Label label;  // метка состояния
};

void shortest_path(int s, int t, int path[]) {
    State states[MAX_NODES];
    for (int i = 0 ; i < MAX_NODES; i++) {
        states[i].predecessor = -1;
        states[i].length = INF;
        states[i].label = Label::tentative;
    }
    states[t].length = 0;
    states[t].label = Label::permanent;
    int k = t;  // k – начальный рабочий узел, алгоритм идёт с конечного узла t о начального s
    do {  // Есть ли лучший путь от k?
        for (int i = 0; i < n; i++) {  // У этого графа n узлов
            if (dist[k][i] != 0 && states[i].label == Label::tentative) {
                if (states[k].length + dist[k][i] < states[i].length) {
                    states[i].predecessor = k;
                    states[i].length = states[k].length + dist[k][i];
                }
            }
        }
        k = 0;
        int min = INF;
        for (int i = 0; i < n; i++) {
            if (states[i].label == Label::tentative && states[i].length < min) {
                min = states[i].length;
                k = i;
            }
        }
        states[k].label = Label::permanent;
    } while (k != s);
    // Копирование пути в выходной массив
    k = s;
    int i = 0;
    do {
        path[i++] = k;
        k = states[k].predecessor;
    } while (k >= 0);
}
