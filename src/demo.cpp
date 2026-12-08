
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "grafos.hpp"

using namespace std;
using namespace grafos;


vector<vector<string> > leerCsv(const string& ruta) {
    vector<vector<string> > filas;
    ifstream archivo(ruta.c_str());
    if (!archivo.is_open()) throw GrafoError("no se pudo abrir " + ruta);

    string linea;
    getline(archivo, linea);                 
    while (getline(archivo, linea)) {
        if (!linea.empty() && linea[linea.size() - 1] == '\r') linea.erase(linea.size() - 1);
        if (linea.empty()) continue;
        vector<string> campos;
        stringstream ss(linea);
        string campo;
        while (getline(ss, campo, ',')) campos.push_back(campo);
        filas.push_back(campos);
    }
    return filas;
}

void titulo(const string& texto) {
    cout << "\n==== " << texto << " ====\n";
}

template <typename T>
void mostrarLista(const string& etiqueta, const vector<T>& v) {
    cout << etiqueta;
    for (size_t i = 0; i < v.size(); ++i) cout << (i ? " -> " : "") << v[i];
    cout << "\n";
}

template <typename T>
void mostrarCamino(const string& etiqueta, const Camino<T>& c) {
    if (!c.existe) {
        cout << etiqueta << ": no hay camino\n";
        return;
    }
    cout << etiqueta << " (costo " << c.costo << "): ";
    for (size_t i = 0; i < c.ruta.size(); ++i) cout << (i ? " -> " : "") << c.ruta[i];
    cout << "\n";
}


struct Punto {
    int x, y;
    Punto(int px = 0, int py = 0) : x(px), y(py) {}
    bool operator<(const Punto& o) const { return x != o.x ? x < o.x : y < o.y; }
};
ostream& operator<<(ostream& os, const Punto& p) {
    return os << "(" << p.x << "," << p.y << ")";
}

int main() {
    try {
        
        titulo("1. Red de rutas (lista de adyacencia, no dirigido)");
        GrafoLista<string> rutas;
        vector<vector<string> > filas = leerCsv("data/rutas.csv");
        for (size_t i = 0; i < filas.size(); ++i) {
            if (filas[i].size() < 3) continue;
            rutas.conectar(filas[i][0], filas[i][1], atoll(filas[i][2].c_str()));
        }
        rutas.imprimir();
        cout << rutas.numVertices() << " vertices, " << rutas.numAristas() << " aristas\n";

        titulo("2. Recorridos desde Alba");
        mostrarLista("BFS: ", rutas.bfs("Alba"));
        mostrarLista("DFS: ", rutas.dfs("Alba"));
        cout << "Conexo? " << (rutas.esConexo() ? "si" : "no") << "\n";
        vector<vector<string> > comps = rutas.componentesConexas();
        cout << "Componentes: " << comps.size() << "\n";
        for (size_t i = 0; i < comps.size(); ++i) mostrarLista("  - ", comps[i]);

        titulo("3. Caminos minimos Alba -> Eden");
        mostrarCamino("Por saltos   ", rutas.caminoMinimoSaltos("Alba", "Eden"));
        mostrarCamino("Dijkstra     ", rutas.dijkstra("Alba", "Eden"));
        mostrarCamino("Bellman-Ford ", rutas.bellmanFord("Alba", "Eden"));
        mostrarCamino("Alba -> Huerto", rutas.caminoMasCorto("Alba", "Huerto"));

        titulo("4. Misma red, pero con matriz de adyacencia");
        GrafoMatriz<string> matriz = rutas.convertirA<GrafoMatriz<string> >();
        matriz.imprimirMatriz();
        mostrarCamino("Dijkstra     ", matriz.dijkstra("Alba", "Eden"));
        mostrarLista("BFS: ", matriz.bfs("Alba"));

        titulo("5. Distancias desde Alba y arbol de expansion minima");
        map<string, Peso> dist = rutas.distanciasDesde("Alba");
        for (map<string, Peso>::iterator it = dist.begin(); it != dist.end(); ++it)
            cout << "  " << it->first << ": " << it->second << "\n";
        ArbolExpansion<string> mst = rutas.kruskal();
        cout << "MST (peso " << mst.total << (mst.conexo ? "" : ", es un bosque") << "):\n";
        for (size_t i = 0; i < mst.aristas.size(); ++i)
            cout << "  " << mst.aristas[i].origen << " - " << mst.aristas[i].destino
                 << " (" << mst.aristas[i].peso << ")\n";

        ofstream dot("data/rutas.dot");
        if (dot.is_open()) {
            rutas.exportarDot(dot, "Rutas");
            cout << "Dibujo exportado a data/rutas.dot\n";
        }

        
        titulo("6. Malla curricular: orden topologico");
        GrafoLista<string> malla(true);
        filas = leerCsv("data/malla.csv");
        for (size_t i = 0; i < filas.size(); ++i)
            if (filas[i].size() >= 2) malla.conectar(filas[i][0], filas[i][1]);
        mostrarLista("Orden sugerido: ", malla.ordenTopologico());
        cout << "Tiene ciclos? " << (malla.tieneCiclo() ? "si" : "no") << "\n";
        cout << "Se agrega 'Grafos' como requisito de 'Programacion I'...\n";
        malla.agregarArista("Grafos", "Programacion I");
        cout << "Tiene ciclos? " << (malla.tieneCiclo() ? "si" : "no") << "\n";

        // 3. Tipo propio -----------------------------------------------------
        titulo("7. Vertices de un tipo propio (struct Punto)");
        GrafoMatriz<Punto> mapa(false);
        mapa.conectar(Punto(0, 0), Punto(1, 0), 1);
        mapa.conectar(Punto(1, 0), Punto(1, 1), 1);
        mapa.conectar(Punto(0, 0), Punto(1, 1), 5);
        mostrarCamino("(0,0) -> (1,1)", mapa.dijkstra(Punto(0, 0), Punto(1, 1)));

        // 4. Errores ---------------------------------------------------------
        titulo("8. Manejo de errores (nada se cae)");
        try { rutas.dijkstra("Alba", "Narnia"); }
        catch (const GrafoError& e) { cout << e.what() << "\n"; }

        try { rutas.agregarArista("Alba", "Eden", INF); }
        catch (const GrafoError& e) { cout << e.what() << "\n"; }

        try { rutas.agregarVertice("Alba"); }
        catch (const GrafoError& e) { cout << e.what() << "\n"; }

        GrafoMatriz<int> chica(false, 2);
        chica.agregarVertice(1);
        chica.agregarVertice(2);
        try { chica.agregarVertice(3); }
        catch (const GrafoError& e) { cout << e.what() << "\n"; }

        GrafoLista<int> enorme(true);
        enorme.conectar(1, 2, INF - 10);
        enorme.conectar(2, 3, 100);
        try { enorme.dijkstra(1, 3); }
        catch (const GrafoError& e) { cout << e.what() << "\n"; }

        GrafoLista<int> negativo(true);
        negativo.conectar(1, 2, 3);
        negativo.conectar(2, 3, -5);
        negativo.conectar(3, 1, 1);
        try { negativo.caminoMasCorto(1, 3); }
        catch (const GrafoError& e) { cout << e.what() << "\n"; }

    } catch (const GrafoError& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
