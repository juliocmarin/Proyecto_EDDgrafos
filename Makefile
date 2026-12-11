# Uso (Windows con MinGW):  mingw32-make        -> compila demo y pruebas
#                           mingw32-make run    -> corre la demo
#                           mingw32-make test   -> corre las pruebas

CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2 -Isrc

all: demo pruebas

demo: src/demo.cpp src/grafos.hpp
	$(CXX) $(CXXFLAGS) src/demo.cpp -o demo

pruebas: src/pruebas.cpp src/grafos.hpp
	$(CXX) $(CXXFLAGS) src/pruebas.cpp -o pruebas

run: demo
	./demo

test: pruebas
	./pruebas

.PHONY: all run test
