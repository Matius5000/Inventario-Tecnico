#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <charconv>
#include "httplib.h" // cpp-httplib: librería de servidor web en un solo archivo
#include "../controlador/Controlador.h"

class Api {
private:
    Controlador& ctrl; // la API usa el mismo controlador que el menú
    httplib::Server srv;

    std::string aJson(const Equipo& e) {
        return "{\"id\":" + std::to_string(e.id) + // \" = comilla dentro del texto; to_string pasa el número a texto
               ",\"tipo\":\""   + e.tipo   + "\"" +
               ",\"marca\":\""  + e.marca  + "\"" +
               ",\"serie\":\""  + e.serie  + "\"" +
               ",\"estado\":\"" + e.estado + "\"}";
    }

    // Convierte un Mantenimiento a texto JSON (resuelto sale como true/false)
    std::string aJson(const Mantenimiento& m) {
        return "{\"id\":" + std::to_string(m.id) +
               ",\"equipo_id\":"     + std::to_string(m.equipoId) +
               ",\"fecha\":\""       + m.fecha       + "\"" +
               ",\"descripcion\":\"" + m.descripcion + "\"" +
               ",\"tecnico\":\""     + m.tecnico     + "\"" +
               ",\"resuelto\":"      + (m.resuelto ? "true" : "false") + "}"; // condición ? valor_si : valor_no
    }

    std::string cadenaJson(const std::string& valor) { // pone el texto entre comillas y escapa " \ y caracteres de control
        const char* hex = "0123456789abcdef";
        std::string json = "\"";
        for (unsigned char caracter : valor) {
            if (caracter == '"' || caracter == '\\') {
                json += '\\';
                json += caracter;
            } else if (caracter < 0x20) {
                json += "\\u00";
                json += hex[caracter >> 4];
                json += hex[caracter & 0x0f];
            } else {
                json += caracter;
            }
        }
        return json + "\"";
    }

    std::string aJson(const Ubicacion& ubicacion) {
        return "{\"id\":" + std::to_string(ubicacion.id) +
               ",\"sede_id\":" + std::to_string(ubicacion.sedeId) +
               ",\"codigo\":" + cadenaJson(ubicacion.codigo) +
               ",\"nombre\":" + cadenaJson(ubicacion.nombre) +
               ",\"piso\":" + (ubicacion.piso ? std::to_string(*ubicacion.piso) : "null") + "}"; // piso es opcional: si no tiene valor sale null
    }

    bool leerEntero(const std::string& texto, std::int64_t& valor) {
        const char* fin = texto.data() + texto.size();
        const auto resultado = std::from_chars(texto.data(), fin, valor); // from_chars convierte texto a número sin excepciones
        return resultado.ec == std::errc{} && resultado.ptr == fin; // válido solo si no hubo error y se leyó todo el texto
    }

    bool textoRequerido(const std::string& texto) {
        return texto.find_first_not_of(" \t\r\n") != std::string::npos &&
               texto.find('\0') == std::string::npos;
    }

    std::string mensaje(const std::string& texto) {
        return "{\"mensaje\":\"" + texto + "\"}";
    }

    // Convierte una lista a un arreglo JSON: [ {...}, {...} ]
    // "template" = la misma función sirve para lista de Equipo y de Mantenimiento
    template <typename T> // T se reemplaza por Equipo o por Mantenimiento
    std::string aJsonLista(const std::vector<T>& lista) {
        std::string json = "[";
        for (size_t i = 0; i < lista.size(); i++) { // size_t = entero sin signo (el tipo que devuelve size())
            if (i > 0) json += ","; // pone una coma entre elementos, menos antes del primero
            json += aJson(lista[i]);
        }
        return json + "]";
    }

    // Búsqueda lineal: recorre la lista de equipos hasta encontrar el id.
    // Si lo encuentra lo copia en "encontrado" y devuelve true
    bool buscarEquipo(int id, Equipo& encontrado) {
        for (const Equipo& e : ctrl.listar()) {
            if (e.id == id) {
                encontrado = e;
                return true;
            }
        }
        return false;
    }

    std::string leerArchivo(const std::string& ruta) {
        std::ifstream archivo(ruta);
        std::stringstream contenido;
        contenido << archivo.rdbuf(); // copia todo el archivo
        return contenido.str();
    }

public:
    Api(Controlador& c) : ctrl(c) {}

    void iniciar(int puerto) {

        // GET /openapi.json -> la descripción de todos los endpoints (está en Swagger/openapi.json)
        srv.Get("/openapi.json", [this](const httplib::Request& req, httplib::Response& res) { // lambda: [this] deja usar los métodos de Api; req = la petición, res = la respuesta
            std::string spec = leerArchivo("Swagger/openapi.json"); // ruta desde la raíz, donde está inventario.exe
            if (spec.empty()) {
                res.status = 404;
                res.set_content(mensaje("No se encontro Swagger/openapi.json"), "application/json");
                return;
            }
            res.set_content(spec, "application/json");
        });

        // GET / -> página de Swagger UI (la dirección principal). Swagger se descarga de internet (CDN)
        // y lee /openapi.json para dibujar los botones "Try it out"
        srv.Get("/", [](const httplib::Request& req, httplib::Response& res) {
            std::string html = R"(<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>API Inventario - Swagger</title>
  <link rel="stylesheet" href="https://unpkg.com/swagger-ui-dist@5.17.14/swagger-ui.css">
</head>
<body>
  <div id="swagger-ui"></div>
  <script src="https://unpkg.com/swagger-ui-dist@5.17.14/swagger-ui-bundle.js"></script>
  <script>
    SwaggerUIBundle({ url: "/openapi.json", dom_id: "#swagger-ui" });
  </script>
</body>
</html>)";
            res.set_content(html, "text/html");
        });

        // GET y POST /ubicaciones -> lista y registra ubicaciones (sede, código, nombre y piso)
        srv.Get("/ubicaciones", [this](const httplib::Request&, httplib::Response& res) {
            std::vector<Ubicacion> ubicaciones;
            if (!ctrl.listarUbicaciones(ubicaciones)) {
                res.status = 500;
                res.set_content(mensaje("Error al listar ubicaciones"), "application/json");
                return;
            }
            res.set_content(aJsonLista(ubicaciones), "application/json");
        });

        srv.Post("/ubicaciones", [this](const httplib::Request& req, httplib::Response& res) {
            Ubicacion ubicacion;
            ubicacion.codigo = req.get_param_value("codigo");
            ubicacion.nombre = req.get_param_value("nombre");
            if (!leerEntero(req.get_param_value("sede_id"), ubicacion.sedeId) ||
                ubicacion.sedeId <= 0 || !textoRequerido(ubicacion.codigo) ||
                !textoRequerido(ubicacion.nombre)) {
                res.status = 400;
                res.set_content(mensaje("Se requiere una sede_id positiva, codigo y nombre"), "application/json");
                return;
            }
            const std::string piso = req.get_param_value("piso");
            if (!piso.empty()) {
                std::int64_t valor = 0;
                if (!leerEntero(piso, valor)) {
                    res.status = 400;
                    res.set_content(mensaje("El piso debe ser un numero entero"), "application/json");
                    return;
                }
                ubicacion.piso = valor;
            }
            const int rc = ctrl.registrarUbicacion(ubicacion);
            if (rc == SQLITE_DONE) {
                res.status = 201;
                res.set_content(mensaje("Ubicacion guardada"), "application/json");
            } else if (rc == SQLITE_CONSTRAINT) {
                res.status = 409;
                res.set_content(mensaje("El codigo ya existe o la sede no existe"), "application/json");
            } else {
                res.status = 500;
                res.set_content(mensaje("Error al guardar la ubicacion"), "application/json");
            }
        });

        // GET /equipos -> lista todos (READ)
        srv.Get("/equipos", [this](const httplib::Request& req, httplib::Response& res) {
            res.set_content(aJsonLista(ctrl.listar()), "application/json");
        });

        // GET /equipos/:id -> busca uno con búsqueda lineal (READ)
        srv.Get("/equipos/:id", [this](const httplib::Request& req, httplib::Response& res) {
            int id = std::stoi(req.path_params.at("id"));
            Equipo e;
            if (!buscarEquipo(id, e)) {
                res.status = 404;
                res.set_content(mensaje("No existe un equipo con ese id"), "application/json");
                return;
            }
            res.set_content(aJson(e), "application/json");
        });

        // GET /equipos/:id/mantenimientos -> mantenimientos de un equipo (relación 1 a muchos)
        srv.Get("/equipos/:id/mantenimientos", [this](const httplib::Request& req, httplib::Response& res) { // :id = parte variable de la ruta, por ejemplo /equipos/3/mantenimientos
            int id = std::stoi(req.path_params.at("id")); // path_params.at("id") saca el id de la ruta como texto y stoi lo pasa a int
            Equipo e;
            if (!buscarEquipo(id, e)) {
                res.status = 404;
                res.set_content(mensaje("No existe un equipo con ese id"), "application/json");
                return;
            }
            res.set_content(aJsonLista(ctrl.listarMantenimientos(id)), "application/json");
        });

        // POST /equipos -> registra (CREATE). Sin datos, registra este PC
        srv.Post("/equipos", [this](const httplib::Request& req, httplib::Response& res) {
            Equipo e;
            if (req.has_param("serie")) {
                e.tipo   = req.get_param_value("tipo");
                e.marca  = req.get_param_value("marca");
                e.serie  = req.get_param_value("serie");
                e.estado = req.get_param_value("estado");
            } else {
                e = ctrl.leerEquipoDelPC();
            }
            res.set_content(mensaje(ctrl.registrar(e)), "application/json");
        });

        // Detecta el PC que ejecuta la API, sin datos de formulario.
        srv.Post("/equipos/este-pc", [this](const httplib::Request&, httplib::Response& res) { // la petición no lleva nombre porque no se leen datos de ella
            res.set_content(mensaje(ctrl.registrar(ctrl.leerEquipoDelPC())), "application/json");
        });

        // PUT /equipos/:id -> cambia el estado (UPDATE)
        srv.Put("/equipos/:id", [this](const httplib::Request& req, httplib::Response& res) {
            int id = std::stoi(req.path_params.at("id"));
            std::string estado = req.get_param_value("estado");
            std::string texto = ctrl.actualizarEstado(id, estado);
            if (texto == "No existe un equipo con ese id") res.status = 404;
            res.set_content(mensaje(texto), "application/json");
        });

        // DELETE /equipos/:id -> elimina (DELETE)
        srv.Delete("/equipos/:id", [this](const httplib::Request& req, httplib::Response& res) {
            int id = std::stoi(req.path_params.at("id"));
            std::string texto = ctrl.eliminar(id);
            if (texto == "No existe un equipo con ese id") res.status = 404;
            res.set_content(mensaje(texto), "application/json");
        });

        std::cout << "Api en http://localhost:" << puerto << std::endl;
        srv.listen("0.0.0.0", puerto); // se queda escuchando hasta cerrar el programa
    }
};
