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







} // n grafos 