# Fundación Aegis-Meridian Bot

**Bot de Discord escrito 100% en C++**  
Usando **D++ (DPP)** + **SQLite3**

> Este proyecto no tiene nada de Java ni JavaScript. Es C++ puro (C++20).

## Módulos incluidos

- Sistema de **Tickets** (creación de canales + embeds)
- Gestión de **Roles** + Cuarentena automática
- Verificación **Roblox** (con formulario)
- Sistema de **Contratos** (con formulario modal)
- Gestión de **Canales**
- **Organigrama** (rangos y colores)
- **Bienvenida** de nuevos miembros
- Sistema de **Perfil**
- Base de datos **SQLite**

## Comandos disponibles

| Comando | Descripción |
|---------|-------------|
| `/perfil` | Gestionar ficha de miembro |
| `/tickets crear` | Crear un ticket |
| `/contrato crear` | Crear un contrato (abre formulario) |
| `/roblox` | Verificar cuenta de Roblox (abre formulario) |

## Requisitos

- **C++20**
- [DPP / D++](https://dpp.dev/)
- SQLite3
- CMake 3.16+

## Compilación

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

El ejecutable se genera como `aegis_bot`.

## Variables de entorno

Copia `.env.example` a `.env` y completa:

```
DISCORD_TOKEN=
CLIENT_ID=
GUILD_ID=
DATABASE_PATH=./aegis.db
```

## Ejecución

```bash
./aegis_bot
```
