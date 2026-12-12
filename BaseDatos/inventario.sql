CREATE TABLE sedes (
    id INTEGER PRIMARY KEY,
    nombre TEXT NOT NULL UNIQUE,   -- no se puede repetir
    ciudad TEXT NOT NULL,
    direccion TEXT
);

-- 2. Salas u oficinas de cada sede
CREATE TABLE ubicaciones (
    id INTEGER PRIMARY KEY,
    sede_id INTEGER NOT NULL,      -- a que sede pertenece
    codigo TEXT NOT NULL UNIQUE,   -- ej: NOR-101
    nombre TEXT NOT NULL,
    piso INTEGER,                  -- los pisos negativos representan sotanos
    FOREIGN KEY (sede_id) REFERENCES sedes(id)
);

-- 3. Tipos de equipo
CREATE TABLE categorias (
    id INTEGER PRIMARY KEY,
    nombre TEXT NOT NULL UNIQUE,
    descripcion TEXT
);

-- 4. Personas que usan el sistema
CREATE TABLE usuarios (
    id INTEGER PRIMARY KEY,
    nombre TEXT NOT NULL,
    correo TEXT NOT NULL UNIQUE,
    rol TEXT NOT NULL CHECK (rol IN ('Administrador', 'Tecnico', 'Consulta')) -- solo esos 3 roles
);

-- 5. Equipos (la tabla del CRUD y de la API)
CREATE TABLE equipos (
    id INTEGER PRIMARY KEY,
    tipo TEXT,
    marca TEXT,
    serie TEXT NOT NULL UNIQUE,    -- obligatoria y no se puede repetir
    estado TEXT,                   -- Bueno, Regular o Malo
    categoria_id INTEGER,          -- puede ir vacio (NULL)
    ubicacion_id INTEGER,          -- puede ir vacio (NULL)
    FOREIGN KEY (categoria_id) REFERENCES categorias(id),
    FOREIGN KEY (ubicacion_id) REFERENCES ubicaciones(id)
);

-- 6. Mantenimientos de cada equipo
CREATE TABLE mantenimientos (
    id INTEGER PRIMARY KEY,
    equipo_id INTEGER NOT NULL,
    fecha TEXT NOT NULL,           -- AAAA-MM-DD
    descripcion TEXT,
    tecnico TEXT,
    resuelto INTEGER NOT NULL DEFAULT 0 CHECK (resuelto IN (0, 1)), -- 0 = pendiente, 1 = resuelto
    FOREIGN KEY (equipo_id) REFERENCES equipos(id) ON DELETE CASCADE -- si se borra el equipo, se borran sus mantenimientos
);

-- 7. Historial de traslados de los equipos
CREATE TABLE movimientos (
    id INTEGER PRIMARY KEY,
    equipo_id INTEGER NOT NULL,    -- que equipo se movio
    origen_id INTEGER,             -- de donde salio (NULL = equipo nuevo)
    destino_id INTEGER NOT NULL,   -- a donde llego
    usuario_id INTEGER NOT NULL,   -- quien lo movio
    fecha TEXT NOT NULL,
    motivo TEXT,
    FOREIGN KEY (equipo_id) REFERENCES equipos(id) ON DELETE CASCADE, -- si se borra el equipo, se borran sus movimientos
    FOREIGN KEY (origen_id) REFERENCES ubicaciones(id),
    FOREIGN KEY (destino_id) REFERENCES ubicaciones(id),
    FOREIGN KEY (usuario_id) REFERENCES usuarios(id)
);

-- ===================== DATOS DE PRUEBA =====================

INSERT INTO sedes (id, nombre, ciudad, direccion) VALUES
(1, 'Sede Norte', 'Bogota', 'Calle 170 # 15-20'),
(2, 'Sede Sur', 'Bogota', 'Autopista Sur # 60-10'),
(3, 'Sede Centro', 'Bogota', 'Carrera 7 # 12-45'),
(4, 'Sede Medellin', 'Medellin', 'Calle 50 # 45-30'),
(5, 'Sede Cali', 'Cali', 'Avenida 6N # 23-50');

-- sede_id: 1 = Norte, 2 = Sur, 3 = Centro, 4 = Medellin, 5 = Cali
INSERT INTO ubicaciones (id, sede_id, codigo, nombre, piso) VALUES
(1, 1, 'NOR-000', 'Bodega de equipos', 0),
(2, 1, 'NOR-101', 'Sala de sistemas 1', 1),
(3, 1, 'NOR-201', 'Oficina administrativa', 2),
(4, 2, 'SUR-101', 'Laboratorio de redes', 1),
(5, 2, 'SUR-102', 'Biblioteca', 1),
(6, 3, 'CEN-301', 'Sala de profesores', 3),
(7, 4, 'MED-101', 'Recepcion', 1),
(8, 5, 'CAL-101', 'Sala de juntas', 1);

INSERT INTO categorias (id, nombre, descripcion) VALUES
(1, 'Portatil', 'Computador portatil'),
(2, 'Escritorio', 'Computador de escritorio'),
(3, 'Todo en uno', 'La torre va dentro del monitor'),
(4, 'Impresora', 'Impresoras y multifuncionales'),
(5, 'Servidor', 'Equipos que dan servicios en la red');

INSERT INTO usuarios (id, nombre, correo, rol) VALUES
(1, 'Marta Lopez', 'marta.lopez@inventario.edu.co', 'Administrador'),
(2, 'Carlos Ruiz', 'carlos.ruiz@inventario.edu.co', 'Tecnico'),
(3, 'Ana Gomez', 'ana.gomez@inventario.edu.co', 'Tecnico'),
(4, 'Luis Perez', 'luis.perez@inventario.edu.co', 'Tecnico'),
(5, 'Jorge Diaz', 'jorge.diaz@inventario.edu.co', 'Consulta');

-- categoria_id: 1 = Portatil, 2 = Escritorio, 3 = Todo en uno
-- ubicacion_id: el id de la tabla ubicaciones (1 = Bodega)
INSERT INTO equipos (id, tipo, marca, serie, estado, categoria_id, ubicacion_id) VALUES
(1, 'Portatil', 'Lenovo', 'LNV-001', 'Bueno', 1, 2),
(2, 'Escritorio', 'HP', 'HP-002', 'Regular', 2, 2),
(3, 'Portatil', 'Dell', 'DL-003', 'Malo', 1, 1),
(4, 'Portatil', 'Asus', 'ASU-004', 'Bueno', 1, 3),
(5, 'Escritorio', 'Lenovo', 'LNV-005', 'Bueno', 2, 4),
(6, 'Todo en uno', 'HP', 'HP-006', 'Regular', 3, 5),
(7, 'Portatil', 'Acer', 'ACR-007', 'Malo', 1, 1),
(8, 'Escritorio', 'Dell', 'DL-008', 'Bueno', 2, 4),
(9, 'Portatil', 'HP', 'HP-009', 'Bueno', 1, 6),
(10, 'Todo en uno', 'Lenovo', 'LNV-010', 'Regular', 3, 6),
(11, 'Escritorio', 'Asus', 'ASU-011', 'Malo', 2, 1),
(12, 'Portatil', 'Dell', 'DL-012', 'Regular', 1, 7),
(13, 'Escritorio', 'Acer', 'ACR-013', 'Bueno', 2, 7),
(14, 'Portatil', 'Lenovo', 'LNV-014', 'Malo', 1, 1),
(15, 'Todo en uno', 'Dell', 'DL-015', 'Bueno', 3, 8),
(16, 'Escritorio', 'HP', 'HP-016', 'Bueno', 2, 8),
(17, 'Portatil', 'Asus', 'ASU-017', 'Regular', 1, 3),
(18, 'Escritorio', 'Lenovo', 'LNV-018', 'Regular', 2, 4),
(19, 'Portatil', 'Acer', 'ACR-019', 'Bueno', 1, 6),
(20, 'Todo en uno', 'HP', 'HP-020', 'Malo', 3, 1);

INSERT INTO mantenimientos (id, equipo_id, fecha, descripcion, tecnico, resuelto) VALUES
(1, 1, '2026-01-15', 'Limpieza interna y cambio de pasta termica', 'Carlos Ruiz', 1),
(2, 1, '2026-06-10', 'Actualizacion de Windows', 'Ana Gomez', 1),
(3, 2, '2026-02-03', 'No enciende la pantalla', 'Carlos Ruiz', 0),
(4, 3, '2026-02-20', 'Cambio de disco duro por SSD', 'Luis Perez', 1),
(5, 3, '2026-07-08', 'Teclado con teclas danadas', 'Ana Gomez', 0),
(6, 5, '2026-03-12', 'Instalacion de Office', 'Luis Perez', 1),
(7, 7, '2026-03-25', 'Bateria no carga', 'Carlos Ruiz', 0),
(8, 8, '2026-04-02', 'Ampliacion de RAM a 8GB', 'Ana Gomez', 1),
(9, 11, '2026-04-18', 'Fuente de poder quemada', 'Luis Perez', 0),
(10, 12, '2026-05-05', 'Limpieza de virus', 'Carlos Ruiz', 1),
(11, 14, '2026-05-22', 'Pantalla rota', 'Ana Gomez', 0),
(12, 16, '2026-08-14', 'Mantenimiento preventivo', 'Luis Perez', 1),
(13, 20, '2026-09-01', 'Se reinicia solo', 'Carlos Ruiz', 0);

-- origen_id y destino_id son ids de ubicaciones; usuario_id es el que lo movio
INSERT INTO movimientos (id, equipo_id, origen_id, destino_id, usuario_id, fecha, motivo) VALUES
(1, 1, NULL, 2, 1, '2026-01-10', 'Ingreso al inventario'),
(2, 7, 5, 1, 2, '2026-03-25', 'Bateria no carga, va a bodega'),
(3, 11, 4, 1, 4, '2026-04-18', 'Fuente quemada, va a bodega'),
(4, 12, 1, 7, 2, '2026-05-06', 'Reparado, enviado a Medellin'),
(5, 14, 6, 1, 3, '2026-05-22', 'Pantalla rota, va a bodega'),
(6, 9, 3, 6, 1, '2026-06-15', 'Cambio de oficina'),
(7, 3, 2, 1, 3, '2026-07-08', 'Teclado danado, va a bodega'),
(8, 16, 1, 8, 4, '2026-08-15', 'Reparado, enviado a Cali'),
(9, 20, 7, 1, 2, '2026-09-01', 'Se reinicia solo, va a bodega');

PRAGMA user_version = 2;
