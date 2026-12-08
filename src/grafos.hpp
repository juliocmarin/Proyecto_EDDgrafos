#ifndef GRAFOS_HPP
#define GRAFOS_HPP

#include <algorithm>
#include <funtional>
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

    // tipos basicos 

    typedef long long Peso;

    static const Peso INF = std::numeric_limits<Peso>::max();

    // todos los problemas (como vertice inexistente, sin memoria o otros)
    // salen como esta excepcion para que el ususario atrape un solo tipo

    class GrafoError : public std::runtime_error {
        public:
          explicit GrafoError(const std::string& mensaje)
          : std::runtime_error("[grafos]" + mensaje) {}
    };

    inline Peso sumaSegura(Peso a, Peso b){
        if(b > 0 && a > INF - 1 - b)
        throw GrafoError("desbordamiiento al sumar pesos");
        if(b < 0 && a < std::numeric_limits<Peso>::min() - b)
        throw GrafoError("desbordamiento al sumar pesos negativos");
        
        return a + b;

    }

    // Estructuras de resultado 

    template <typename T>
    struct Artista {
        T origen;
        T destino;
        Peso Peso;

    };

    template <typename T>
    struct Camino {
        bool existe; // falso si en este caso el destino no se puede alcanzar
        Peso costo; 
        std::vector<T> ruta; // vertices desde el origen hasta el destino

        Camino() : existe(false), costo(0) {}


    };

    template <typename T>
    struct ArbolExpansion {
        bool conexo;
        Peso total;
        std::vector<Artista<T> > aristas;

        ArbolExpansion() : conexo(true), total(0) {}
    };


    // utilidades internas 

    namespace detalle {
       struct Artistadx {
        int u;
        int v;
        Peso w;
    };

    inline bool menorPeso(const Artistadx a, const Artistadx& b){
        return a.w < b.w;
    }

    class ConjuntosDisjuntos {
        public:
           explicit ConjuntosDisjuntos(size_t n) : padre_(n), rango_(n, 0){
            for (size_t i = 0; i < n; ++i) padre_[i] = static_cast<int>(i);
           }

        int buscar(int x){
            while (padre_[x] != x){
                padre_[x] = padre_[padre_[x]];
                x = padre_[x];
            }

            return x;
        }

        bool unir(int a, int b){
            a = buscar(a);
            b = buscar(b);
            if(a == b){
                return false;
            }
            if(rango_[a] < rango_[b]) std::swap(a, b);
            padre_[b] = a;
            if(rango_[a] == rango_[b]) rango_[a]++;
            return true
        }

    private:
        std::vector<int> padre_;
        std::vector<int> rango_;
        


      };

    } // n detalles

    
//  toda la logica comun


template <typename T, typename Comp = std::less<T> >
class Grafo {
public:
    virtual ~Grafo() {}

    //  informacion general 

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

    //  construccion 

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


    void eliminarVertice(const T& v) {
        int k = indiceDe(v);
        descartarVertice(k);
        vertices_.erase(vertices_.begin() + k);
        reconstruirIndice();
    }

    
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
}

  // ----- consultas 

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

    // ----- recorridos 

    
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

    // ----- caminos minimos

    // Menor cantidad de saltos (ignora los pesos).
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

    
    Camino<T> bellmanFord(const T& a, const T& b) const {
        int s = indiceDe(a);
        int t = indiceDe(b);
        std::vector<Peso> dist;
        std::vector<int> padre;
        bellmanFordDesde(s, dist, padre);
        return armarCamino(t, dist, padre);
    }

    
    Camino<T> caminoMasCorto(const T& a, const T& b) const {
        return hayPesosNegativos() ? bellmanFord(a, b) : dijkstra(a, b);
    }

    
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






} // n grafos 