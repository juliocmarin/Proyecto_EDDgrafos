# 📊 Librería y Demostración de Grafos en C++

Proyecto de la materia **Estructura Dinámica de Datos**, desarrollado por **Julio Marín** y **Ender Morales**.

Implementación genérica (`template`) en C++ de estructuras de datos de grafos, soportando tanto **Listas de Adyacencia** como **Matrices de Adyacencia**, junto con algoritmos clásicos de recorrido, caminos mínimos, árboles de expansión y ordenamiento topológico.

---

## 📁 Estructura del Proyecto

```text
Proyecto_EDDgrafos/
├── data/
│   ├── rutas.csv       # Dataset de ejemplo para red de rutas (no dirigido)
│   ├── malla.csv       # Dataset de ejemplo para malla curricular (dirigido/DAG)
│   └── rutas.dot       # Archivo generado para visualización con Graphviz
├── src/
│   ├── grafos.hpp      # Librería principal con la implementación de grafos y algoritmos
│   ├── demo.cpp        # Programa principal con ejemplos prácticos de uso
│   └── pruebas.cpp     # Batería de pruebas unitarias y manejo de excepciones
├── Makefile            # Automatización de compilación y ejecución
└── README.md           # Documentación del proyecto
```

---

## ✨ Funcionalidades Principales (`grafos.hpp`)

* **Representaciones flexibles y genéricas:**
  * `GrafoLista<T>`: Implementación basada en listas de adyacencia (ideal para grafos dispersos).
  * `GrafoMatriz<T>`: Implementación basada en matriz de adyacencia (con soporte para capacidad máxima).
  * Conversión directa entre representaciones mediante `convertirA<TipoGrafo>()`.
  * Soporte para grafos **dirigidos y no dirigidos**, ponderados y con tipos de datos personalizados (como `struct Punto`).

* **Recorridos y Conectividad:**
  * Búsqueda en Anchura (**BFS**) y Búsqueda en Profundidad (**DFS**).
  * Verificación de conectividad (`esConexo()`) y detección de componentes conexas (`componentesConexas()`).

* **Caminos Mínimos:**
  * Camino mínimo por cantidad de saltos (`caminoMinimoSaltos()`).
  * Algoritmo de **Dijkstra** (pesos no negativos).
  * Algoritmo de **Bellman-Ford** (soporte para pesos negativos).
  * Selección automática mediante `caminoMasCorto()`.

* **Árboles y Ordenamiento:**
  * Árbol de Expansión Mínima (**MST**) mediante el algoritmo de **Kruskal**.
  * Detección de ciclos (`tieneCiclo()`) y **Ordenamiento Topológico** (`ordenTopologico()`) para grafos acíclicos dirigidos (DAG).

* **Utilidades y Seguridad:**
  * Exportación a formato **DOT** (`exportarDot()`) para generar diagramas visuales con Graphviz.
  * Manejo robusto de errores mediante excepciones personalizadas (`GrafoError`) ante vértices inexistentes, desbordamientos o ciclos negativos.

---

## ⚙️ Requisitos y Compilación

### Requisitos previos
* Compilador de C++ compatible con C++11 o superior (`g++`, `clang++`).
* Herramienta `make` (opcional, recomendada).

### Opción 1: Usando `Makefile` (Recomendado)
Desde la carpeta raíz del proyecto, ejecuta:

```bash
make
```

### Opción 2: Compilación manual con `g++`
Para compilar y ejecutar el programa de demostración:

```bash
g++ -std=c++11 -Wall src/demo.cpp -o demo
./demo
```

Para compilar y ejecutar las pruebas unitarias:

```bash
g++ -std=c++11 -Wall src/pruebas.cpp -o pruebas
./pruebas
```

> **⚠️ Importante:** Ejecuta los binarios desde la **carpeta raíz** del proyecto para que el programa encuentre correctamente los archivos `data/rutas.csv` y `data/malla.csv`.

