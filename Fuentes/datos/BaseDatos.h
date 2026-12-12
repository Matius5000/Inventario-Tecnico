#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include "sqlite3.h"
#include "../modelo/Equipo.h"
#include "../modelo/Mantenimiento.h"
#include "../modelo/Ubicacion.h"

class BaseDatos {
private:
    sqlite3* db; // conexión, solo la usa esta clase

    // convierte un texto de SQLite a std::string (si viene NULL devuelve "")
    std::string texto(sqlite3_stmt* stmt, int columna) { // stmt = la consulta en curso; las columnas empiezan en 0
        const unsigned char* valor = sqlite3_column_text(stmt, columna);
        if (valor == nullptr) {
            return "";
        }
        return (const char*) valor; // cambia unsigned char* a char* para que std::string lo acepte
    }

    // devuelve el número de versión de la base (PRAGMA user_version). 0 = base nueva
    int version() {
        sqlite3_stmt* stmt; // stmt = orden SQL preparada (statement)
        int v = 0;
        sqlite3_prepare_v2(db, "PRAGMA user_version;", -1, &stmt, nullptr); // -1 = leer el texto hasta el final; &stmt = ahí queda la orden preparada
        if (sqlite3_step(stmt) == SQLITE_ROW) { // SQLITE_ROW = llegó una fila de resultado
            v = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt); // libera la memoria de la orden
        return v;
    }

    // Reconstruye ubicaciones para retirar el CHECK sin cambiar los ID referenciados.
    void migrarPisos() {
        sqlite3_exec(db, "PRAGMA foreign_keys = OFF;", nullptr, nullptr, nullptr);
        char* error = nullptr;
        int rc = sqlite3_exec(db, "BEGIN IMMEDIATE;", nullptr, nullptr, &error);
        if (rc == SQLITE_OK && version() == 1) {
            rc = sqlite3_exec(db, R"SQL(
                CREATE TABLE ubicaciones_nueva (
                    id INTEGER PRIMARY KEY,
                    sede_id INTEGER NOT NULL,
                    codigo TEXT NOT NULL UNIQUE,
                    nombre TEXT NOT NULL,
                    piso INTEGER,
                    FOREIGN KEY (sede_id) REFERENCES sedes(id)
                );
                INSERT INTO ubicaciones_nueva (id, sede_id, codigo, nombre, piso)
                    SELECT id, sede_id, codigo, nombre, piso FROM ubicaciones;
                DROP TABLE ubicaciones;
                ALTER TABLE ubicaciones_nueva RENAME TO ubicaciones;
                PRAGMA user_version = 2;
            )SQL", nullptr, nullptr, &error);
            if (rc == SQLITE_OK) {
                sqlite3_stmt* revision = nullptr;
                rc = sqlite3_prepare_v2(db, "PRAGMA foreign_key_check;", -1, &revision, nullptr);
                if (rc == SQLITE_OK) rc = sqlite3_step(revision);
                sqlite3_finalize(revision);
                if (rc == SQLITE_DONE) rc = SQLITE_OK;
            }
        }
        if (rc == SQLITE_OK) rc = sqlite3_exec(db, "COMMIT;", nullptr, nullptr, &error);
        if (rc != SQLITE_OK) {
            sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
            std::cerr << "Error al migrar los pisos: "
                      << (error ? error : "fallo en la revision de llaves foraneas") << "\n";
        }
        sqlite3_free(error);
        sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
    }

public:
    BaseDatos(const char* archivo) {
        sqlite3_open(archivo, &db); // abre el archivo (si no existe, lo crea)
        sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr); // activa las llaves foráneas en cada conexión

        int versionActual = version();
        if (versionActual == 1) migrarPisos();
        if (versionActual != 0) { // version 0 = base nueva
            return;
        }

        std::ifstream script("BaseDatos/inventario.sql"); // abre el script (el programa corre desde la raíz)
        if (!script.is_open()) {
            std::cout << "Aviso: no se pudo abrir BaseDatos/inventario.sql\n";
            return;
        }
        std::stringstream contenido;
        contenido << script.rdbuf(); // copia el archivo completo al stringstream
        std::string sql = contenido.str();
        char* errorSql = nullptr; // aquí SQLite deja el mensaje si algo falla
        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errorSql) != SQLITE_OK) {
            std::cout << "Error en inventario.sql: " << errorSql << "\n";
            sqlite3_free(errorSql);
        }
    }

    ~BaseDatos() {
        sqlite3_close(db);
    }

    int insertarUbicacion(const Ubicacion& ubicacion) {
        sqlite3_stmt* stmt = nullptr;
        const char* sql = "INSERT INTO ubicaciones (sede_id, codigo, nombre, piso) VALUES (?, ?, ?, ?);";
        int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        if (rc != SQLITE_OK) return rc;
        rc = sqlite3_bind_int64(stmt, 1, ubicacion.sedeId);
        if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 2, ubicacion.codigo.c_str(), -1, SQLITE_TRANSIENT);
        if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 3, ubicacion.nombre.c_str(), -1, SQLITE_TRANSIENT);
        if (rc == SQLITE_OK && ubicacion.piso) rc = sqlite3_bind_int64(stmt, 4, *ubicacion.piso);
        if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        return rc;
    }

    bool listarUbicaciones(std::vector<Ubicacion>& ubicaciones) {
        sqlite3_stmt* stmt = nullptr;
        const char* sql = "SELECT id, sede_id, codigo, nombre, piso FROM ubicaciones ORDER BY id;";
        int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        if (rc != SQLITE_OK) return false;
        while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
            Ubicacion ubicacion;
            ubicacion.id = sqlite3_column_int64(stmt, 0);
            ubicacion.sedeId = sqlite3_column_int64(stmt, 1);
            ubicacion.codigo = texto(stmt, 2);
            ubicacion.nombre = texto(stmt, 3);
            if (sqlite3_column_type(stmt, 4) != SQLITE_NULL) {
                ubicacion.piso = sqlite3_column_int64(stmt, 4);
            }
            ubicaciones.push_back(ubicacion);
        }
        sqlite3_finalize(stmt);
        return rc == SQLITE_DONE;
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
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        return rc;
    }

    std::vector<Equipo> listar() {
        std::vector<Equipo> lista; // lista dinámica de objetos Equipo
        sqlite3_stmt* stmt;
        const char* sql = "SELECT id, tipo, marca, serie, estado FROM equipos;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Equipo eq;
            eq.id     = sqlite3_column_int(stmt, 0);
            eq.tipo   = texto(stmt, 1);
            eq.marca  = texto(stmt, 2);
            eq.serie  = texto(stmt, 3);
            eq.estado = texto(stmt, 4);
            lista.push_back(eq);
        }
        sqlite3_finalize(stmt);
        return lista;
    }

    // UPDATE: cambia el estado de un equipo. true = se actualizó, false = ese id no existe
    bool actualizarEstado(int id, const std::string& estado) {
        sqlite3_stmt* stmt;
        const char* sql = "UPDATE equipos SET estado = ? WHERE id = ?;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, estado.c_str(), -1, SQLITE_TRANSIENT); // 1 = primer ?; SQLITE_TRANSIENT = SQLite guarda su propia copia del texto
        sqlite3_bind_int(stmt, 2, id);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        return sqlite3_changes(db) > 0; // cuántas filas cambiaron
    }

    // DELETE: elimina un equipo. true = se eliminó, false = ese id no existe
    bool eliminar(int id) {
        sqlite3_stmt* stmt;
        const char* sql = "DELETE FROM equipos WHERE id = ?;";
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, id);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        return sqlite3_changes(db) > 0; // cuántas filas se borraron
    }

    std::vector<Mantenimiento> listarMantenimientos(int equipoId) {
        std::vector<Mantenimiento> lista;
        sqlite3_stmt* stmt;
        const char* sql = "SELECT id, equipo_id, fecha, descripcion, tecnico, resuelto "
                          "FROM mantenimientos WHERE equipo_id = ? ORDER BY fecha;"; // dos textos seguidos se unen en uno solo
        sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        sqlite3_bind_int(stmt, 1, equipoId);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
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
