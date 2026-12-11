#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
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