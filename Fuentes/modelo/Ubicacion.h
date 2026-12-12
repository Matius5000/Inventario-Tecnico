#pragma once
#include <cstdint>
#include <optional>
#include <string>

struct Ubicacion {
    std::int64_t id = 0;
    std::int64_t sedeId = 0;
    std::string codigo;
    std::string nombre;
    std::optional<std::int64_t> piso; // optional = puede no tener valor (piso vacío = NULL)
};
