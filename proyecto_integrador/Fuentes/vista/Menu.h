#pragma once
#include <iostream>
#include <string>
#include "../controlador/Controlador.h"
#include "../api/Api.h"

class Menu { // la vista: lo que ve el usuario y lo que escribe
private:
    Controlador& ctrl; // referencia al controlador (no una copia)

    // Lee un número. Si el usuario escribe letras, se lo vuelve a pedir (validación)
    int leerNumero() {
        int n;
        while (!(std::cin >> n)) {       // falla si lo escrito no es un número
            std::cin.clear();            // limpia el error de cin
            std::cin.ignore(1000, '\n'); // descarta lo que escribió mal
            std::cout << "Escribe un numero: ";
        }
        std::cin.ignore(1000, '\n');     // descarta el Enter que quedó
        return n;
    }

public:
    // Constructor: recibe el controlador con el que va a trabajar
    Menu(Controlador& c) : ctrl(c) {}

    void mostrar() {
        int opcion = -1;
        while (opcion != 0) { // se repite hasta que el usuario elija 0
            std::cout << "\n=== INVENTARIO TECNICO ===" << std::endl;
            std::cout << "1. Registrar este PC" << std::endl;
            std::cout << "2. Listar equipos" << std::endl;
            std::cout << "3. Actualizar estado" << std::endl;
            std::cout << "4. Eliminar equipo" << std::endl;
            std::cout << "5. Iniciar API" << std::endl;
            std::cout << "0. Salir" << std::endl;
            std::cout << "Opcion: ";
            opcion = leerNumero();

            if (opcion == 1) {          // CREATE
                Equipo e = ctrl.leerEquipoDelPC();
                std::cout << ctrl.registrar(e) << std::endl;
            } else if (opcion == 2) {   // READ
                for (const Equipo& x : ctrl.listar()) {
                    std::cout << x.id << " | " << x.tipo << " | " << x.marca
                              << " | " << x.serie << " | " << x.estado << std::endl;
                }
            } else if (opcion == 3) {   // UPDATE
                std::cout << "Id del equipo: ";
                int id = leerNumero();
                std::cout << "Nuevo estado: ";
                std::string estado;
                std::getline(std::cin, estado); // lee la línea completa (permite espacios)
                std::cout << ctrl.actualizarEstado(id, estado) << std::endl;
            } else if (opcion == 4) {   // DELETE
                std::cout << "Id del equipo a eliminar: ";
                int id = leerNumero();
                std::cout << ctrl.eliminar(id) << std::endl;
            } else if (opcion == 5) {   // API REST
                Api api(ctrl);           // la API usa el mismo controlador
                api.iniciar(8080);       // se queda escuchando (Ctrl+C para cerrar)
            } else if (opcion != 0) {
                std::cout << "Opcion no valida" << std::endl;
            }
        }
    }
};
