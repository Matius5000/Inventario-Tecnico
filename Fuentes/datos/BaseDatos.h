#pragma once                         // evita que se incluya dos veces
#include <vector>                    // para usar std::vector (la lista de equipos)
#include <string>                    // para usar std::string
#include <fstream>                   // para leer archivos (ifstream)
#include <sstream>                   // para pasar el archivo a texto (stringstream)
#include <iostream>                  // para mostrar avisos (std::cout)
#include "sqlite3.h"                 // librería de SQLite
#include "../modelo/Equipo.h"        // la clase Equipo
#include "../modelo/Mantenimiento.h" // la clase Mantenimiento

class BaseDatos { // clase que se encarga de todo lo de la base de datos
private:
    sqlite3* db; // conexión, solo la usa esta clase

    // convierte un texto de SQLite a std::string (si viene NULL devuelve "")
    std::string texto(sqlite3_stmt* stmt, int columna) {
        const unsigned char* valor = sqlite3_column_text(stmt, columna);
        if (valor == nullptr) {
            return ""; // la columna estaba vacía (NULL)
        }
        return (const char*) valor;
    }

    // devuelve el número de versión de la base (PRAGMA user_version). 0 = base nueva
    int version() {
        sqlite3_stmt* stmt;
        int v = 0;
        sqlite3_prepare_v2(db, "PRAGMA user_version;", -1, &stmt, nullptr);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            v = sqlite3_column_int(stmt, 0); // la única columna es el número
        }
        sqlite3_finalize(stmt);
        return v;
    }

public:
    // Constructor: se ejecuta solo al crear el objeto. Abre la BD y carga el script SQL.
    BaseDatos(const char* archivo) {
        sqlite3_open(archivo, &db); // abre el archivo (si no existe, lo crea)
        sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr); // activa las llaves foráneas (hay que hacerlo cada vez que se abre)

        if (version() != 0) { // version 0 = base nueva. Si no es 0, ya tiene tablas y datos
            return;           // entonces no se vuelve a ejecutar el script
        }

        std::ifstream script("BaseDatos/inventario.sql"); // abre el script (el programa corre desde la raíz)
        if (!script.is_open()) {
            std::cout << "Aviso: no se pudo abrir BaseDatos/inventario.sql\n"; // no se crearon las tablas
            return;
        }
        std::stringstream contenido;       // aquí se guarda todo el texto del archivo
        contenido << script.rdbuf();       // copia el archivo completo al stringstream
        std::string sql = contenido.str(); // lo convierte a std::string
        char* errorSql = nullptr;          // aquí SQLite deja el mensaje si algo falla
        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errorSql) != SQLITE_OK) { // ejecuta todo el script
            std::cout << "Error en inventario.sql: " << errorSql << "\n"; // muestra la causa
            sqlite3_free(errorSql);  // libera el mensaje
        }
    }

    // Destructor: se ejecuta solo al final. Cierra la conexión.
    ~BaseDatos() {
        sqlite3_close(db);
    }

    // CREATE: devuelve el código de SQLite (DONE = guardado, CONSTRAINT = repetido)
    int insertar(const Equipo& e) {
        sqlite3_stmt* stmt;
        const char* sql = "INSERT INTO equipos (tipo, marca, serie, estado) VALUES (?, ?, ?, ?);";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr); // prepara la orden con huecos (?)
        sqlite3_bind_text(stmt, 1, e.tipo.c_str(),   -1, SQLITE_TRANSIENT); // llena cada hueco
        sqlite3_bind_text(stmt, 2, e.marca.c_str(),  -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, e.serie.c_str(),  -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, e.estado.c_str(), -1, SQLITE_TRANSIENT);
        int rc = sqlite3_step(stmt); // ejecuta la orden
        sqlite3_finalize(stmt);      // libera la orden preparada
        return rc;
    }

    // READ: devuelve todos los equipos en una lista
    std::vector<Equipo> listar() {
        std::vector<Equipo> lista; // lista dinámica de objetos Equipo
        sqlite3_stmt* stmt;
        const char* sql = "SELECT id, tipo, marca, serie, estado FROM equipos;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        while (sqlite3_step(stmt) == SQLITE_ROW) { // recorre fila por fila
            Equipo eq;
            eq.id     = sqlite3_column_int(stmt, 0);
            eq.tipo   = texto(stmt, 1);
            eq.marca  = texto(stmt, 2);
            eq.serie  = texto(stmt, 3);
            eq.estado = texto(stmt, 4);
            lista.push_back(eq); // agrega el equipo al final de la lista
        }
        sqlite3_finalize(stmt);
        return lista;
    }

    // UPDATE: cambia el estado de un equipo. true = se actualizó, false = ese id no existe
    bool actualizarEstado(int id, const std::string& estado) {
        sqlite3_stmt* stmt;
        const char* sql = "UPDATE equipos SET estado = ? WHERE id = ?;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, estado.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, id); // id del equipo a modificar
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        return sqlite3_changes(db) > 0; // cuántas filas cambiaron
    }

    // DELETE: elimina un equipo. true = se eliminó, false = ese id no existe
    bool eliminar(int id) {
        sqlite3_stmt* stmt;
        const char* sql = "DELETE FROM equipos WHERE id = ?;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, id); // id del equipo a eliminar
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        return sqlite3_changes(db) > 0; // cuántas filas se borraron
    }

    // READ: devuelve los mantenimientos de un equipo en una lista
    std::vector<Mantenimiento> listarMantenimientos(int equipoId) {
        std::vector<Mantenimiento> lista; // lista dinámica de objetos Mantenimiento
        sqlite3_stmt* stmt;
        const char* sql = "SELECT id, equipo_id, fecha, descripcion, tecnico, resuelto "
                          "FROM mantenimientos WHERE equipo_id = ? ORDER BY fecha;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, equipoId); // solo los de este equipo
        while (sqlite3_step(stmt) == SQLITE_ROW) { // recorre fila por fila
            Mantenimiento m;
            m.id          = sqlite3_column_int(stmt, 0);
            m.equipoId    = sqlite3_column_int(stmt, 1);
            m.fecha       = texto(stmt, 2);
            m.descripcion = texto(stmt, 3);
            m.tecnico     = texto(stmt, 4);
            m.resuelto    = sqlite3_column_int(stmt, 5) == 1; // 1 = true, 0 = false
            lista.push_back(m);
        }
        sqlite3_finalize(stmt);
        return lista;
    }
};
