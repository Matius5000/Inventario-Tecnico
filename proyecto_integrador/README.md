# Inventario Técnico

Proyecto Integrador en C++: inventario de equipos con MVC, SQLite y API REST (Swagger).

## Ejecutar en cualquier PC con Windows (sin instalar nada)

1. Descargar el repositorio: botón verde **Code** → **Download ZIP**, y descomprimirlo.
2. Entrar a la carpeta `Fuentes` y abrir `inventario.exe` con doble clic.
3. En el menú, la opción **5** inicia la API. Abrir http://localhost:8080 en el navegador para ver Swagger (necesita internet).

La primera vez se crea la base `Fuentes/inventario.db` con los datos de prueba de `sql/inventario.sql`.
Si Windows muestra "Windows protegió su PC", dar clic en **Más información** → **Ejecutar de todas formas**.

## Compilar (opcional, con MSYS2 UCRT64)

Desde la carpeta `Fuentes`:

```
gcc -c ../Librerias/sqlite3.c
g++ main.cpp sqlite3.o -I../Librerias -o inventario -lws2_32 -static
```
