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


}