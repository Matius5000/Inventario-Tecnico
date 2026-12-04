#pragma once      // evita que se incluya dos veces
#include <string> // para poder usar std::string

class Equipo { // un equipo del inventario (una fila de la tabla equipos)
public:
    int id;             // id del equipo (llave primaria)
    std::string tipo;   // Laptop, Escritorio, Impresora...
    std::string marca;  // fabricante
    std::string serie;  // número de serie (no se puede repetir)
    std::string estado; // Nuevo, Usado, En reparación...
};
