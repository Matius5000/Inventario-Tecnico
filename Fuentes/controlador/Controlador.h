#pragma once
#include <string>
#include <vector>
#include <cstdio> // para usar _popen y fgets (ejecutar comandos y leer su respuesta)
#include "../datos/BaseDatos.h"
#include "../modelo/Equipo.h"
#include "../modelo/Mantenimiento.h"

class Controlador { // decide qué hacer: valida y le pide el trabajo a BaseDatos
private:
    BaseDatos& bd; // referencia a la base de datos (no una copia)

    // Ejecuta un comando de Windows y devuelve lo que escribió en pantalla
    std::string ejecutarComando(const char* comando) {
        std::string resultado;             // aquí se va juntando la respuesta
        char buffer[256];                  // espacio temporal para leer por pedazos
        FILE* tubo = _popen(comando, "r"); // ejecuta el comando y abre un "tubo" para leer su salida
        while (fgets(buffer, sizeof(buffer), tubo)) {
            resultado += buffer;           // lee hasta que se acabe
        }
        _pclose(tubo);                     // cierra el tubo
        while (!resultado.empty() && (resultado.back() == '\n' || resultado.back() == '\r')) {
            resultado.pop_back();          // quita los saltos de línea del final
        }
        return resultado;
    }

public:
    Controlador(BaseDatos& base) : bd(base) {}

    // Lee los datos reales de este PC (con PowerShell) y arma un Equipo
    Equipo leerEquipoDelPC() {
        Equipo e;
        e.tipo   = "Laptop";
        e.marca  = ejecutarComando("powershell -Command \"(Get-CimInstance Win32_ComputerSystem).Manufacturer\""); // fabricante
        e.serie  = ejecutarComando("powershell -Command \"(Get-CimInstance Win32_BIOS).SerialNumber\"");           // número de serie
        e.estado = "Nuevo";
        return e;
    }

    // CREATE con validación
    std::string registrar(const Equipo& e) {
        if (e.marca.empty() || e.serie.empty()) {
            return "Error: la marca y la serie son obligatorias";
        }
        int rc = bd.insertar(e);
        if (rc == SQLITE_DONE)       return "Equipo guardado";
        if (rc == SQLITE_CONSTRAINT) return "Ese equipo ya estaba registrado (serie repetida)";
        return "Error al guardar";
    }

    // READ: todos los equipos
    std::vector<Equipo> listar() {
        return bd.listar();
    }

    // READ: mantenimientos de un equipo
    std::vector<Mantenimiento> listarMantenimientos(int equipoId) {
        return bd.listarMantenimientos(equipoId);
    }

    // UPDATE con validación
    std::string actualizarEstado(int id, const std::string& estado) {
        if (id <= 0)        return "Error: el id debe ser mayor que 0";
        if (estado.empty()) return "Error: el estado no puede estar vacío";
        if (bd.actualizarEstado(id, estado)) return "Equipo actualizado";
        return "No existe un equipo con ese id";
    }

    // DELETE con validación
    std::string eliminar(int id) {
        if (id <= 0) return "Error: el id debe ser mayor que 0";
        if (bd.eliminar(id)) return "Equipo eliminado";
        return "No existe un equipo con ese id";
    }
};
