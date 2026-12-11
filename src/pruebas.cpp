
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "grafos.hpp"

using namespace std;
using namespace grafos;

static int total = 0;
static int fallos = 0;

#define VERIFICAR(cond) do { ++total; if (!(cond)) { ++fallos; \
    cout << "  FALLA (linea " << __LINE__ << "): " #cond "\n"; } } while (0)

#define ESPERAR_ERROR(expr) do { ++total; bool lanzo = false; \
    try { expr; } catch (const GrafoError&) { lanzo = true; } \
    if (!lanzo) { ++fallos; cout << "  FALLA (linea " << __LINE__ \
    << "): no lanzo GrafoError: " #expr "\n"; } } while (0)

void pruebaConstruccion() {
    cout << "construccion y errores basicos\n";
    GrafoLista<string> g;
    g.agregarVertice("a");
    g.agregarVertice("b");
    ESPERAR_ERROR(g.agregarVertice("a"));
    ESPERAR_ERROR(g.agregarArista("a", "zzz"));
    ESPERAR_ERROR(g.agregarArista("zzz", "a"));
    ESPERAR_ERROR(g.agregarArista("a", "b", INF));
    ESPERAR_ERROR(g.bfs("zzz"));
    ESPERAR_ERROR(g.pesoArista("a", "b"));      
    g.agregarArista("a", "b", 4);
    VERIFICAR(g.existeArista("a", "b") && g.existeArista("b", "a"));
    VERIFICAR(g.pesoArista("b", "a") == 4);
    g.agregarArista("a", "b", 9);               
    VERIFICAR(g.pesoArista("a", "b") == 9 && g.numAristas() == 1);
    VERIFICAR(g.eliminarArista("a", "b"));
    VERIFICAR(!g.eliminarArista("a", "b"));
    VERIFICAR(g.numAristas() == 0);

    GrafoLista<int> vacio;
    VERIFICAR(vacio.estaVacio() && vacio.numAristas() == 0);
    VERIFICAR(vacio.esConexo() && !vacio.tieneCiclo());
    VERIFICAR(vacio.floydWarshall().empty());
    VERIFICAR(vacio.kruskal().conexo);
}

void pruebaLimites() {
    cout << "limites, overflow y ciclos negativos\n";
    GrafoMatriz<int> m(false, 3);
    m.agregarVertice(1); m.agregarVertice(2); m.agregarVertice(3);
    ESPERAR_ERROR(m.agregarVertice(4));
    VERIFICAR(m.numVertices() == 3);            

    GrafoLista<int> g(true);
    g.conectar(0, 1, INF - 1);
    g.conectar(1, 2, 5);
    ESPERAR_ERROR(g.dijkstra(0, 2));
    ESPERAR_ERROR(g.bellmanFord(0, 2));
    ESPERAR_ERROR(g.floydWarshall());

    GrafoLista<int> justo(true);               
    justo.conectar(0, 1, INF - 1);
    VERIFICAR(justo.dijkstra(0, 1).costo == INF - 1);

    GrafoLista<int> neg(true);
    neg.conectar(1, 2, 3);
    neg.conectar(2, 3, -5);
    VERIFICAR(neg.caminoMasCorto(1, 3).costo == -2);
    ESPERAR_ERROR(neg.dijkstra(1, 3));
    neg.conectar(3, 1, 1);                      
    ESPERAR_ERROR(neg.bellmanFord(1, 3));
    ESPERAR_ERROR(neg.floydWarshall());

    GrafoLista<int> sinDir(false);              
    sinDir.conectar(1, 2, -1);
    ESPERAR_ERROR(sinDir.caminoMasCorto(1, 2));
}

void pruebaEstructura() {
    cout << "ciclos, topologico, componentes, kruskal\n";
    GrafoLista<int> d(true);
    d.conectar(1, 2); d.conectar(2, 3); d.conectar(1, 3);
    VERIFICAR(!d.tieneCiclo());
    VERIFICAR(d.ordenTopologico().size() == 3);
    d.conectar(3, 1);
    VERIFICAR(d.tieneCiclo());
    ESPERAR_ERROR(d.ordenTopologico());
    ESPERAR_ERROR(d.kruskal());

    GrafoLista<int> u(false);
    u.conectar(1, 2); u.conectar(2, 3);
    VERIFICAR(!u.tieneCiclo());
    u.conectar(3, 1);
    VERIFICAR(u.tieneCiclo());
    ESPERAR_ERROR(u.ordenTopologico());

    GrafoLista<int> lazo(false);
    lazo.conectar(1, 1);
    VERIFICAR(lazo.tieneCiclo() && lazo.numAristas() == 1);

    GrafoMatriz<int> k(false);
    k.conectar(1, 2, 1); k.conectar(2, 3, 2); k.conectar(1, 3, 10); k.conectar(8, 9, 1);
    ArbolExpansion<int> mst = k.kruskal();
    VERIFICAR(!mst.conexo && mst.total == 4 && mst.aristas.size() == 3);
    VERIFICAR(k.componentesConexas().size() == 2);
}

void pruebaEliminar() {
    cout << "eliminar vertices (lista y matriz deben quedar iguales)\n";
    GrafoLista<int> l(true);
    GrafoMatriz<int> m(true);
    for (int i = 0; i < 6; ++i) { l.agregarVertice(i); m.agregarVertice(i); }
    int pares[][3] = { {0,1,2}, {1,2,3}, {2,3,4}, {3,4,5}, {4,5,6}, {0,3,1}, {5,0,7}, {2,2,1} };
    for (int i = 0; i < 8; ++i) {
        l.agregarArista(pares[i][0], pares[i][1], pares[i][2]);
        m.agregarArista(pares[i][0], pares[i][1], pares[i][2]);
    }
    l.eliminarVertice(2);
    m.eliminarVertice(2);
    ESPERAR_ERROR(l.bfs(2));
    VERIFICAR(l.numVertices() == 5 && m.numVertices() == 5);
    VERIFICAR(l.numAristas() == m.numAristas());
    VERIFICAR(l.bfs(0) == m.bfs(0));
    VERIFICAR(l.dfs(0) == m.dfs(0));
    VERIFICAR(l.pesoArista(0, 3) == 1);
    l.agregarVertice(2);                        
    VERIFICAR(l.numVertices() == 6 && l.gradoSalida(2) == 0);
}



void pruebaAleatoria() {
    cout << "grafos aleatorios: Dijkstra = Bellman-Ford = Floyd, lista = matriz\n";
    srand(12345);
    for (int ronda = 0; ronda < 300; ++ronda) {
        int n = 1 + rand() % 9;
        bool dirigido = rand() % 2 == 0;
        GrafoLista<int> l(dirigido);
        GrafoMatriz<int> m(dirigido);
        for (int i = 0; i < n; ++i) { l.agregarVertice(i); m.agregarVertice(i); }
        int cuantas = rand() % (n * 3);
        for (int k = 0; k < cuantas; ++k) {
            int a = rand() % n, b = rand() % n, w = 1 + rand() % 20;
            l.agregarArista(a, b, w);
            m.agregarArista(a, b, w);
        }
        VERIFICAR(l.numAristas() == m.numAristas());
        vector<vector<Peso> > f = l.floydWarshall();
        for (int a = 0; a < n; ++a) {
            VERIFICAR(l.bfs(a) == m.bfs(a));
            VERIFICAR(l.dfs(a) == m.dfs(a));
            for (int b = 0; b < n; ++b) {
                Camino<int> c1 = l.dijkstra(a, b);
                Camino<int> c2 = m.bellmanFord(a, b);
                Camino<int> c3 = m.dijkstra(a, b);
                VERIFICAR(c1.existe == (f[a][b] != INF));
                VERIFICAR(c1.existe == c2.existe && c1.existe == c3.existe);
                if (c1.existe) {
                    VERIFICAR(c1.costo == f[a][b] && c2.costo == f[a][b] && c3.costo == f[a][b]);
                    VERIFICAR(c1.ruta.front() == a && c1.ruta.back() == b);
                }
                VERIFICAR(l.existeCamino(a, b) == c1.existe);
            }
        }
    }
}

void pruebaGrande() {
    cout << "grafo largo (camino de 200000 vertices, sin recursion)\n";
    GrafoLista<int> g(false);
    const int N = 200000;
    for (int i = 0; i < N; ++i) g.agregarVertice(i);
    for (int i = 0; i + 1 < N; ++i) g.agregarArista(i, i + 1, 1);
    VERIFICAR(g.dfs(0).size() == static_cast<size_t>(N));
    VERIFICAR(g.dijkstra(0, N - 1).costo == N - 1);
    VERIFICAR(g.esConexo());
}

int main() {
    pruebaConstruccion();
    pruebaLimites();
    pruebaEstructura();
    pruebaEliminar();
    pruebaAleatoria();
    pruebaGrande();
    cout << "\n" << (total - fallos) << " / " << total << " verificaciones correctas\n";
    return fallos == 0 ? 0 : 1;
}
