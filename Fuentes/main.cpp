#include "datos/BaseDatos.h"
#include "controlador/Controlador.h"
#include "vista/Menu.h"

int main() {
    BaseDatos bd("BaseDatos/inventario.db"); // Datos: abre la base (y la llena con inventario.sql si es nueva)
    Controlador ctrl(bd);          // Controlador: usa la base
    Menu menu(ctrl);               // Vista: usa el controlador
    menu.mostrar();                // arranca el menú
    return 0;                      // al salir, el destructor de BaseDatos cierra la base
}
