

#ifndef GRAFOS_HPP
#define GRAFOS_HPP

#include <algorithm>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <new>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace grafos {

// ---------------------------------------------------------------------------
// Tipos basicos
// ---------------------------------------------------------------------------

typedef long long Peso;

// Valor reservado: significa "no hay arista" / "distancia infinita".
// Por eso ninguna arista puede tener exactamente este peso.
static const Peso INF = std::numeric_limits<Peso>::max();

// Todos los problemas (vertice inexistente, overflow, sin memoria, etc.)
// salen como esta excepcion, para que el usuario atrape un solo tipo.
class GrafoError : public std::runtime_error {
public:
    explicit GrafoError(const std::string& mensaje)
        : std::runtime_error("[grafos] " + mensaje) {}
};

// Suma que avisa en vez de desbordarse en silencio.
inline Peso sumaSegura(Peso a, Peso b) {
    if (b > 0 && a > INF - 1 - b)
        throw GrafoError("desbordamiento al sumar pesos");
    if (b < 0 && a < std::numeric_limits<Peso>::min() - b)
        throw GrafoError("desbordamiento al sumar pesos negativos");
    return a + b;
}

// ---------------------------------------------------------------------------
// Estructuras de resultado
// ---------------------------------------------------------------------------

template <typename T>
struct Arista {
    T origen;
    T destino;
    Peso peso;
};

template <typename T>
struct Camino {
    bool existe;          // false si el destino no se puede alcanzar
    Peso costo;           // suma de pesos (o cantidad de saltos segun el metodo)
    std::vector<T> ruta;  // vertices desde el origen hasta el destino

    Camino() : existe(false), costo(0) {}
};

template <typename T>
struct ArbolExpansion {
    bool conexo;                    // false => es un bosque de expansion
    Peso total;
    std::vector<Arista<T> > aristas;

    ArbolExpansion() : conexo(true), total(0) {}
};

// ---------------------------------------------------------------------------
// Utilidades internas (el usuario no necesita tocarlas)
// ---------------------------------------------------------------------------

namespace detalle {

struct AristaIdx {
    int u;
    int v;
    Peso w;
};

inline bool menorPeso(const AristaIdx& a, const AristaIdx& b) {
    return a.w < b.w;
}

// Union-Find con compresion de caminos y union por rango.
class ConjuntosDisjuntos {
public:
    explicit ConjuntosDisjuntos(size_t n) : padre_(n), rango_(n, 0) {
        for (size_t i = 0; i < n; ++i) padre_[i] = static_cast<int>(i);
    }

    int buscar(int x) {
        while (padre_[x] != x) {
            padre_[x] = padre_[padre_[x]];
            x = padre_[x];
        }
        return x;
    }

    // devuelve false si ya estaban en el mismo conjunto
    bool unir(int a, int b) {
        a = buscar(a);
        b = buscar(b);
        if (a == b) return false;
        if (rango_[a] < rango_[b]) std::swap(a, b);
        padre_[b] = a;
        if (rango_[a] == rango_[b]) rango_[a]++;
        return true;
    }

private:
    std::vector<int> padre_;
    std::vector<int> rango_;
};

}  // namespace detalle

// ---------------------------------------------------------------------------
// Clase base: toda la logica comun
// ---------------------------------------------------------------------------

template <typename T, typename Comp = std::less<T> >
class Grafo {
public:
    virtual ~Grafo() {}

    // ----- informacion general ---------------------------------------------

    bool esDirigido() const { return dirigido_; }
    size_t numVertices() const { return vertices_.size(); }
    bool estaVacio() const { return vertices_.empty(); }
    const std::vector<T>& vertices() const { return vertices_; }

    bool tieneVertice(const T& v) const {
        return indice_.find(v) != indice_.end();
    }

    size_t numAristas() const {
        size_t total = 0;
        for (size_t u = 0; u < vertices_.size(); ++u) {
            std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
            for (size_t k = 0; k < ady.size(); ++k)
                if (dirigido_ || static_cast<int>(u) <= ady[k].first) ++total;
        }
        return total;
    }

    // ----- construccion ----------------------------------------------------

    void agregarVertice(const T& v) {
        if (tieneVertice(v)) throw GrafoError("el vertice ya existe");
        if (vertices_.size() >= maxVertices_)
            throw GrafoError("se alcanzo el limite de vertices permitido");

        int n = static_cast<int>(vertices_.size());
        try {
            vertices_.push_back(v);
            try {
                indice_.insert(std::make_pair(v, n));
                try {
                    reservarVertice();
                } catch (...) {
                    indice_.erase(v);
                    throw;
                }
            } catch (...) {
                vertices_.pop_back();
                throw;
            }
        } catch (const std::bad_alloc&) {
            throw GrafoError("no hay memoria suficiente para agregar el vertice");
        }
    }

    // Quita el vertice y todas las aristas que lo tocan.
    void eliminarVertice(const T& v) {
        int k = indiceDe(v);
        descartarVertice(k);
        vertices_.erase(vertices_.begin() + k);
        reconstruirIndice();
    }

    // Agrega (o actualiza) la arista a -> b. En un grafo no dirigido tambien
    // queda b -> a. Los dos vertices deben existir.
    void agregarArista(const T& a, const T& b, Peso peso = 1) {
        int u = indiceDe(a);
        int v = indiceDe(b);
        if (peso == INF) throw GrafoError("ese peso esta reservado para 'sin arista'");

        try {
            Peso previo = leer(u, v);
            colocar(u, v, peso);
            if (!dirigido_ && u != v) {
                try {
                    colocar(v, u, peso);
                } catch (...) {
                    // dejar todo como estaba antes de fallar
                    if (previo == INF) quitar(u, v);
                    else colocar(u, v, previo);
                    throw;
                }
            }
        } catch (const std::bad_alloc&) {
            throw GrafoError("no hay memoria suficiente para agregar la arista");
        }
    }

    // Igual que agregarArista pero crea los vertices que falten.
    void conectar(const T& a, const T& b, Peso peso = 1) {
        if (!tieneVertice(a)) agregarVertice(a);
        if (!tieneVertice(b)) agregarVertice(b);
        agregarArista(a, b, peso);
    }

    // true si la arista existia
    bool eliminarArista(const T& a, const T& b) {
        int u = indiceDe(a);
        int v = indiceDe(b);
        bool existia = quitar(u, v);
        if (!dirigido_ && u != v) quitar(v, u);
        return existia;
    }

    void limpiar() {
        vaciarAlmacen();
        vertices_.clear();
        indice_.clear();
    }

    // ----- consultas -------------------------------------------------------

    bool existeArista(const T& a, const T& b) const {
        return hay(indiceDe(a), indiceDe(b));
    }

    Peso pesoArista(const T& a, const T& b) const {
        Peso p = leer(indiceDe(a), indiceDe(b));
        if (p == INF) throw GrafoError("no existe esa arista");
        return p;
    }

    std::vector<T> vecinos(const T& v) const {
        std::vector<Enlace> ady = adyacentes(indiceDe(v));
        std::vector<T> res;
        for (size_t i = 0; i < ady.size(); ++i) res.push_back(vertices_[ady[i].first]);
        return res;
    }

    size_t gradoSalida(const T& v) const {
        return adyacentes(indiceDe(v)).size();
    }

    size_t gradoEntrada(const T& v) const {
        int destino = indiceDe(v);
        size_t cuenta = 0;
        for (size_t u = 0; u < vertices_.size(); ++u)
            if (hay(static_cast<int>(u), destino)) ++cuenta;
        return cuenta;
    }

    // En no dirigidos es simplemente la cantidad de vecinos.
    size_t grado(const T& v) const {
        if (!dirigido_) return gradoSalida(v);
        return gradoEntrada(v) + gradoSalida(v);
    }

    std::vector<Arista<T> > aristas() const {
        std::vector<Arista<T> > res;
        for (size_t u = 0; u < vertices_.size(); ++u) {
            std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
            for (size_t k = 0; k < ady.size(); ++k) {
                if (!dirigido_ && static_cast<int>(u) > ady[k].first) continue;
                Arista<T> a;
                a.origen = vertices_[u];
                a.destino = vertices_[ady[k].first];
                a.peso = ady[k].second;
                res.push_back(a);
            }
        }
        return res;
    }

    bool hayPesosNegativos() const {
        for (size_t u = 0; u < vertices_.size(); ++u) {
            std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
            for (size_t k = 0; k < ady.size(); ++k)
                if (ady[k].second < 0) return true;
        }
        return false;
    }

    // ----- recorridos ------------------------------------------------------

    // Recorrido en anchura. Solo visita lo alcanzable desde "inicio".
    std::vector<T> bfs(const T& inicio) const {
        int s = indiceDe(inicio);
        std::vector<char> visto(vertices_.size(), 0);
        std::queue<int> cola;
        std::vector<T> orden;

        visto[s] = 1;
        cola.push(s);
        while (!cola.empty()) {
            int u = cola.front();
            cola.pop();
            orden.push_back(vertices_[u]);
            std::vector<Enlace> ady = adyacentes(u);
            for (size_t k = 0; k < ady.size(); ++k) {
                int v = ady[k].first;
                if (!visto[v]) {
                    visto[v] = 1;
                    cola.push(v);
                }
            }
        }
        return orden;
    }

    // Recorrido en profundidad. Es iterativo (pila propia), asi que un grafo
    // muy largo no puede provocar stack overflow como pasaria con recursion.
    std::vector<T> dfs(const T& inicio) const {
        int s = indiceDe(inicio);
        std::vector<char> visto(vertices_.size(), 0);
        std::vector<int> pila;
        std::vector<T> orden;

        pila.push_back(s);
        while (!pila.empty()) {
            int u = pila.back();
            pila.pop_back();
            if (visto[u]) continue;
            visto[u] = 1;
            orden.push_back(vertices_[u]);
            std::vector<Enlace> ady = adyacentes(u);
            // al reves, para que el vecino de menor indice salga primero
            for (size_t k = ady.size(); k > 0; --k)
                if (!visto[ady[k - 1].first]) pila.push_back(ady[k - 1].first);
        }
        return orden;
    }

    bool existeCamino(const T& a, const T& b) const {
        int t = indiceDe(b);
        std::vector<T> alcanzables = bfs(a);
        return std::find_if(alcanzables.begin(), alcanzables.end(),
                            Igual(this, t)) != alcanzables.end();
    }

    // - caminos minimos -

    
    Camino<T> caminoMinimoSaltos(const T& a, const T& b) const {
        int s = indiceDe(a);
        int t = indiceDe(b);
        std::vector<Peso> dist(vertices_.size(), INF);
        std::vector<int> padre(vertices_.size(), -1);
        std::queue<int> cola;

        dist[s] = 0;
        cola.push(s);
        while (!cola.empty()) {
            int u = cola.front();
            cola.pop();
            std::vector<Enlace> ady = adyacentes(u);
            for (size_t k = 0; k < ady.size(); ++k) {
                int v = ady[k].first;
                if (dist[v] == INF) {
                    dist[v] = dist[u] + 1;
                    padre[v] = u;
                    cola.push(v);
                }
            }
        }
        return armarCamino(t, dist, padre);
    }

    // Pesos >= 0.
    Camino<T> dijkstra(const T& a, const T& b) const {
        int s = indiceDe(a);
        int t = indiceDe(b);
        if (hayPesosNegativos())
            throw GrafoError("Dijkstra no admite pesos negativos, usa bellmanFord");
        std::vector<Peso> dist;
        std::vector<int> padre;
        dijkstraDesde(s, dist, padre);
        return armarCamino(t, dist, padre);
    }

    // Admite pesos negativos; avisa si hay un ciclo negativo.
    Camino<T> bellmanFord(const T& a, const T& b) const {
        int s = indiceDe(a);
        int t = indiceDe(b);
        std::vector<Peso> dist;
        std::vector<int> padre;
        bellmanFordDesde(s, dist, padre);
        return armarCamino(t, dist, padre);
    }

    // Elige solo el algoritmo adecuado segun los pesos del grafo.
    Camino<T> caminoMasCorto(const T& a, const T& b) const {
        return hayPesosNegativos() ? bellmanFord(a, b) : dijkstra(a, b);
    }

    // Distancia desde "origen" a todos los vertices alcanzables.
    std::map<T, Peso, Comp> distanciasDesde(const T& origen) const {
        int s = indiceDe(origen);
        std::vector<Peso> dist;
        std::vector<int> padre;
        if (hayPesosNegativos()) bellmanFordDesde(s, dist, padre);
        else dijkstraDesde(s, dist, padre);

        std::map<T, Peso, Comp> res;
        for (size_t i = 0; i < vertices_.size(); ++i)
            if (dist[i] != INF) res.insert(std::make_pair(vertices_[i], dist[i]));
        return res;
    }

    // Distancias entre todos los pares. La fila/columna i corresponde a
    // vertices()[i]. Un INF significa "no hay camino".
    std::vector<std::vector<Peso> > floydWarshall() const {
        size_t n = vertices_.size();
        try {
            std::vector<std::vector<Peso> > d(n, std::vector<Peso>(n, INF));
            for (size_t i = 0; i < n; ++i) d[i][i] = 0;

            for (size_t u = 0; u < n; ++u) {
                std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
                for (size_t k = 0; k < ady.size(); ++k)
                    if (ady[k].second < d[u][ady[k].first])
                        d[u][ady[k].first] = ady[k].second;
            }

            for (size_t k = 0; k < n; ++k)
                for (size_t i = 0; i < n; ++i) {
                    if (d[i][k] == INF) continue;
                    for (size_t j = 0; j < n; ++j) {
                        if (d[k][j] == INF) continue;
                        Peso nuevo = sumaSegura(d[i][k], d[k][j]);
                        if (nuevo < d[i][j]) d[i][j] = nuevo;
                    }
                }

            for (size_t i = 0; i < n; ++i)
                if (d[i][i] < 0) throw GrafoError("el grafo tiene un ciclo negativo");
            return d;
        } catch (const std::bad_alloc&) {
            throw GrafoError("no hay memoria suficiente para Floyd-Warshall");
        }
    }

    // ----- estructura del grafo -------------------------------------------

    // Para dirigidos cuenta componentes "debilmente" conexas.
    std::vector<std::vector<T> > componentesConexas() const {
        size_t n = vertices_.size();
        detalle::ConjuntosDisjuntos cd(n);
        for (size_t u = 0; u < n; ++u) {
            std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
            for (size_t k = 0; k < ady.size(); ++k)
                cd.unir(static_cast<int>(u), ady[k].first);
        }

        std::map<int, size_t> posicion;
        std::vector<std::vector<T> > res;
        for (size_t i = 0; i < n; ++i) {
            int raiz = cd.buscar(static_cast<int>(i));
            std::map<int, size_t>::iterator it = posicion.find(raiz);
            if (it == posicion.end()) {
                it = posicion.insert(std::make_pair(raiz, res.size())).first;
                res.push_back(std::vector<T>());
            }
            res[it->second].push_back(vertices_[i]);
        }
        return res;
    }

    bool esConexo() const { return componentesConexas().size() <= 1; }

    bool tieneCiclo() const {
        if (dirigido_) {
            std::vector<int> orden;
            return !ordenKahn(orden);
        }
        detalle::ConjuntosDisjuntos cd(vertices_.size());
        for (size_t u = 0; u < vertices_.size(); ++u) {
            std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
            for (size_t k = 0; k < ady.size(); ++k) {
                int v = ady[k].first;
                if (static_cast<int>(u) > v) continue;   // cada arista una vez
                if (static_cast<int>(u) == v) return true;
                if (!cd.unir(static_cast<int>(u), v)) return true;
            }
        }
        return false;
    }

    // Solo para dirigidos sin ciclos.
    std::vector<T> ordenTopologico() const {
        if (!dirigido_)
            throw GrafoError("el orden topologico solo aplica a grafos dirigidos");
        std::vector<int> orden;
        if (!ordenKahn(orden))
            throw GrafoError("el grafo tiene un ciclo, no existe orden topologico");
        std::vector<T> res;
        for (size_t i = 0; i < orden.size(); ++i) res.push_back(vertices_[orden[i]]);
        return res;
    }

    // Arbol de expansion minima (solo no dirigidos). Si el grafo no es
    // conexo devuelve el bosque de expansion y conexo = false.
    ArbolExpansion<T> kruskal() const {
        if (dirigido_) throw GrafoError("Kruskal solo aplica a grafos no dirigidos");
        try {
            std::vector<detalle::AristaIdx> lista;
            for (size_t u = 0; u < vertices_.size(); ++u) {
                std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
                for (size_t k = 0; k < ady.size(); ++k) {
                    if (static_cast<int>(u) >= ady[k].first) continue;
                    detalle::AristaIdx e;
                    e.u = static_cast<int>(u);
                    e.v = ady[k].first;
                    e.w = ady[k].second;
                    lista.push_back(e);
                }
            }
            std::stable_sort(lista.begin(), lista.end(), detalle::menorPeso);

            ArbolExpansion<T> res;
            detalle::ConjuntosDisjuntos cd(vertices_.size());
            for (size_t i = 0; i < lista.size(); ++i) {
                if (!cd.unir(lista[i].u, lista[i].v)) continue;
                res.total = sumaSegura(res.total, lista[i].w);
                Arista<T> a;
                a.origen = vertices_[lista[i].u];
                a.destino = vertices_[lista[i].v];
                a.peso = lista[i].w;
                res.aristas.push_back(a);
            }
            res.conexo = vertices_.empty() || res.aristas.size() + 1 == vertices_.size();
            return res;
        } catch (const std::bad_alloc&) {
            throw GrafoError("no hay memoria suficiente para Kruskal");
        }
    }

    // ----- conversion y salida --------------------------------------------

    // Copia este grafo a la otra implementacion:
    //   auto m = g.template convertirA< GrafoMatriz<std::string> >();
    template <typename Destino>
    Destino convertirA() const {
        Destino copia(dirigido_);
        for (size_t i = 0; i < vertices_.size(); ++i) copia.agregarVertice(vertices_[i]);
        std::vector<Arista<T> > todas = aristas();
        for (size_t i = 0; i < todas.size(); ++i)
            copia.agregarArista(todas[i].origen, todas[i].destino, todas[i].peso);
        return copia;
    }

    // Requiere operator<< para T.
    void imprimir(std::ostream& os = std::cout) const {
        for (size_t u = 0; u < vertices_.size(); ++u) {
            os << vertices_[u] << " -> ";
            std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
            if (ady.empty()) os << "(sin salidas)";
            for (size_t k = 0; k < ady.size(); ++k) {
                if (k > 0) os << ", ";
                os << vertices_[ady[k].first] << "(" << ady[k].second << ")";
            }
            os << "\n";
        }
    }

    // Formato Graphviz: pegalo en https://dreampuf.github.io/GraphvizOnline
    // para ver el dibujo. Requiere operator<< para T.
    void exportarDot(std::ostream& os, const std::string& nombre = "G") const {
        os << (dirigido_ ? "digraph " : "graph ") << nombre << " {\n";
        for (size_t i = 0; i < vertices_.size(); ++i)
            os << "    \"" << vertices_[i] << "\";\n";
        std::vector<Arista<T> > todas = aristas();
        for (size_t i = 0; i < todas.size(); ++i)
            os << "    \"" << todas[i].origen << "\" " << (dirigido_ ? "->" : "--")
               << " \"" << todas[i].destino << "\" [label=" << todas[i].peso << "];\n";
        os << "}\n";
    }

protected:
    typedef std::pair<int, Peso> Enlace;   // (indice del destino, peso)

    Grafo(bool dirigido, size_t maxVertices)
        : dirigido_(dirigido),
          maxVertices_(std::min(maxVertices,
                                static_cast<size_t>(std::numeric_limits<int>::max()))) {}

    // Se deja protegido para evitar copiar "a trozos" desde un puntero a la base.
    Grafo(const Grafo&) = default;
    Grafo& operator=(const Grafo&) = default;

    // Lo unico que cada implementacion debe saber hacer ---------------------
    virtual void reservarVertice() = 0;              // hace espacio para un vertice nuevo (todo o nada)
    virtual void descartarVertice(int k) = 0;        // borra el vertice k y renumera los demas
    virtual void colocar(int u, int v, Peso w) = 0;  // arista dirigida u -> v
    virtual bool quitar(int u, int v) = 0;           // true si existia
    virtual bool hay(int u, int v) const = 0;
    virtual Peso leer(int u, int v) const = 0;       // INF si no existe
    virtual std::vector<Enlace> adyacentes(int u) const = 0;   // ordenados por indice
    virtual void vaciarAlmacen() = 0;

    std::vector<T> vertices_;
    std::map<T, int, Comp> indice_;
    bool dirigido_;
    size_t maxVertices_;

    int indiceDe(const T& v) const {
        typename std::map<T, int, Comp>::const_iterator it = indice_.find(v);
        if (it == indice_.end()) throw GrafoError("el vertice no existe en el grafo");
        return it->second;
    }

private:
    // Para find_if en existeCamino
    struct Igual {
        const Grafo* g;
        int objetivo;
        Igual(const Grafo* grafo, int t) : g(grafo), objetivo(t) {}
        bool operator()(const T& v) const {
            return !Comp()(v, g->vertices_[objetivo]) && !Comp()(g->vertices_[objetivo], v);
        }
    };

    void reconstruirIndice() {
        indice_.clear();
        for (size_t i = 0; i < vertices_.size(); ++i)
            indice_.insert(std::make_pair(vertices_[i], static_cast<int>(i)));
    }

    Camino<T> armarCamino(int t, const std::vector<Peso>& dist,
                          const std::vector<int>& padre) const {
        Camino<T> c;
        if (dist[t] == INF) return c;
        c.existe = true;
        c.costo = dist[t];
        for (int x = t; x != -1; x = padre[x]) c.ruta.push_back(vertices_[x]);
        std::reverse(c.ruta.begin(), c.ruta.end());
        return c;
    }

    void dijkstraDesde(int s, std::vector<Peso>& dist, std::vector<int>& padre) const {
        typedef std::pair<Peso, int> Par;
        std::priority_queue<Par, std::vector<Par>, std::greater<Par> > cola;

        dist.assign(vertices_.size(), INF);
        padre.assign(vertices_.size(), -1);
        dist[s] = 0;
        cola.push(Par(0, s));

        while (!cola.empty()) {
            Par tope = cola.top();
            cola.pop();
            int u = tope.second;
            if (tope.first > dist[u]) continue;   // entrada vieja
            std::vector<Enlace> ady = adyacentes(u);
            for (size_t k = 0; k < ady.size(); ++k) {
                int v = ady[k].first;
                Peso nuevo = sumaSegura(dist[u], ady[k].second);
                if (nuevo < dist[v]) {
                    dist[v] = nuevo;
                    padre[v] = u;
                    cola.push(Par(nuevo, v));
                }
            }
        }
    }

    void bellmanFordDesde(int s, std::vector<Peso>& dist, std::vector<int>& padre) const {
        int n = static_cast<int>(vertices_.size());
        std::vector<detalle::AristaIdx> lista;
        for (int u = 0; u < n; ++u) {
            std::vector<Enlace> ady = adyacentes(u);
            for (size_t k = 0; k < ady.size(); ++k) {
                detalle::AristaIdx e;
                e.u = u;
                e.v = ady[k].first;
                e.w = ady[k].second;
                lista.push_back(e);
            }
        }

        dist.assign(n, INF);
        padre.assign(n, -1);
        dist[s] = 0;

        // n-1 pasadas normales; si en la n-esima aun mejora algo, hay ciclo negativo
        for (int pasada = 0; pasada < n; ++pasada) {
            bool cambio = false;
            for (size_t i = 0; i < lista.size(); ++i) {
                if (dist[lista[i].u] == INF) continue;
                Peso nuevo = sumaSegura(dist[lista[i].u], lista[i].w);
                if (nuevo < dist[lista[i].v]) {
                    if (pasada == n - 1)
                        throw GrafoError("hay un ciclo negativo alcanzable desde el origen");
                    dist[lista[i].v] = nuevo;
                    padre[lista[i].v] = lista[i].u;
                    cambio = true;
                }
            }
            if (!cambio) return;
        }
    }

    // Algoritmo de Kahn. Devuelve false si quedaron vertices sin procesar (ciclo).
    bool ordenKahn(std::vector<int>& orden) const {
        size_t n = vertices_.size();
        std::vector<int> entrada(n, 0);
        for (size_t u = 0; u < n; ++u) {
            std::vector<Enlace> ady = adyacentes(static_cast<int>(u));
            for (size_t k = 0; k < ady.size(); ++k) entrada[ady[k].first]++;
        }

        std::queue<int> cola;
        for (size_t i = 0; i < n; ++i)
            if (entrada[i] == 0) cola.push(static_cast<int>(i));

        orden.clear();
        while (!cola.empty()) {
            int u = cola.front();
            cola.pop();
            orden.push_back(u);
            std::vector<Enlace> ady = adyacentes(u);
            for (size_t k = 0; k < ady.size(); ++k)
                if (--entrada[ady[k].first] == 0) cola.push(ady[k].first);
        }
        return orden.size() == n;
    }
};

// ---------------------------------------------------------------------------
// Implementacion 1: lista de adyacencia
// Buena para grafos con pocas aristas (dispersos). Memoria O(V + E).
// ---------------------------------------------------------------------------

template <typename T, typename Comp = std::less<T> >
class GrafoLista : public Grafo<T, Comp> {
public:
    explicit GrafoLista(bool dirigido = false, size_t maxVertices = 1000000)
        : Grafo<T, Comp>(dirigido, maxVertices) {}

private:
    typedef typename Grafo<T, Comp>::Enlace Enlace;

    std::vector<std::vector<Enlace> > ady_;

    static bool antes(const Enlace& e, int destino) { return e.first < destino; }

    void reservarVertice() { ady_.push_back(std::vector<Enlace>()); }

    void descartarVertice(int k) {
        ady_.erase(ady_.begin() + k);
        for (size_t i = 0; i < ady_.size(); ++i) {
            std::vector<Enlace>& lista = ady_[i];
            size_t escritos = 0;
            for (size_t r = 0; r < lista.size(); ++r) {
                if (lista[r].first == k) continue;       // apuntaba al borrado
                if (lista[r].first > k) lista[r].first--; // renumerar
                lista[escritos++] = lista[r];
            }
            lista.erase(lista.begin() + escritos, lista.end());
        }
    }

    // Se mantiene cada lista ordenada por destino: asi los recorridos dan el
    // mismo orden que la version con matriz.
    void colocar(int u, int v, Peso w) {
        std::vector<Enlace>& lista = ady_[u];
        typename std::vector<Enlace>::iterator it =
            std::lower_bound(lista.begin(), lista.end(), v, antes);
        if (it != lista.end() && it->first == v) it->second = w;
        else lista.insert(it, Enlace(v, w));
    }

    bool quitar(int u, int v) {
        std::vector<Enlace>& lista = ady_[u];
        typename std::vector<Enlace>::iterator it =
            std::lower_bound(lista.begin(), lista.end(), v, antes);
        if (it == lista.end() || it->first != v) return false;
        lista.erase(it);
        return true;
    }

    bool hay(int u, int v) const { return leer(u, v) != INF; }

    Peso leer(int u, int v) const {
        const std::vector<Enlace>& lista = ady_[u];
        typename std::vector<Enlace>::const_iterator it =
            std::lower_bound(lista.begin(), lista.end(), v, antes);
        if (it == lista.end() || it->first != v) return INF;
        return it->second;
    }

    std::vector<Enlace> adyacentes(int u) const { return ady_[u]; }

    void vaciarAlmacen() { ady_.clear(); }
};

// ---------------------------------------------------------------------------
// Implementacion 2: matriz de adyacencia
// Consulta de una arista en O(1). Memoria O(V^2), por eso el limite de
// vertices es mucho menor por defecto.
// ---------------------------------------------------------------------------

template <typename T, typename Comp = std::less<T> >
class GrafoMatriz : public Grafo<T, Comp> {
public:
    explicit GrafoMatriz(bool dirigido = false, size_t maxVertices = 3000)
        : Grafo<T, Comp>(dirigido, maxVertices) {}

    // Dibuja la matriz (INF se muestra como '.'). Requiere operator<< para T.
    void imprimirMatriz(std::ostream& os = std::cout) const {
        const std::vector<T>& vs = this->vertices();
        os << "     ";
        for (size_t j = 0; j < vs.size(); ++j) os << vs[j] << "\t";
        os << "\n";
        for (size_t i = 0; i < m_.size(); ++i) {
            os << vs[i] << "  ";
            for (size_t j = 0; j < m_[i].size(); ++j) {
                if (m_[i][j] == INF) os << ".";
                else os << m_[i][j];
                os << "\t";
            }
            os << "\n";
        }
    }

private:
    typedef typename Grafo<T, Comp>::Enlace Enlace;

    std::vector<std::vector<Peso> > m_;

    // Agrega una fila y una columna. Si algo falla a medias, se deshace.
    void reservarVertice() {
        size_t n = m_.size();
        try {
            for (size_t i = 0; i < n; ++i) m_[i].push_back(INF);
            m_.push_back(std::vector<Peso>(n + 1, INF));
        } catch (...) {
            while (m_.size() > n) m_.pop_back();
            for (size_t i = 0; i < n; ++i)
                while (m_[i].size() > n) m_[i].pop_back();
            throw;
        }
    }

    void descartarVertice(int k) {
        m_.erase(m_.begin() + k);
        for (size_t i = 0; i < m_.size(); ++i) m_[i].erase(m_[i].begin() + k);
    }

    void colocar(int u, int v, Peso w) { m_[u][v] = w; }

    bool quitar(int u, int v) {
        bool existia = m_[u][v] != INF;
        m_[u][v] = INF;
        return existia;
    }

    bool hay(int u, int v) const { return m_[u][v] != INF; }

    Peso leer(int u, int v) const { return m_[u][v]; }

    std::vector<Enlace> adyacentes(int u) const {
        std::vector<Enlace> res;
        for (size_t v = 0; v < m_[u].size(); ++v)
            if (m_[u][v] != INF) res.push_back(Enlace(static_cast<int>(v), m_[u][v]));
        return res;
    }

    void vaciarAlmacen() { m_.clear(); }
};

}  // namespace grafos

#endif  // GRAFOS_HPP
