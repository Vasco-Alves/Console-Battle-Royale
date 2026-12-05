# Console Battle Royale

**Console Battle Royale** es un simulador de batalla táctica por turnos que implementa mecánicas de supervivencia, loot y combate en la terminal, desarrollado aplicando principios de Programación Orientada a Objetos y C++ Moderno.

---

## 1. Introducción y Descripción

El objetivo del proyecto es simular una experiencia Battle Royale completa en modo texto. Entre 2 y 4 jugadores compiten en un mapa generado proceduralmente donde la estrategia y el equipamiento determinan al vencedor. Los jugadores se turnan en el mismo teclado (multijugador local).

### Mecánicas Principales

* **Supervivencia:** los jugadores aparecen sin equipo y deben buscar armas y armaduras (loot).
* **La Tormenta:** a partir de la ronda 20, la zona segura se reduce cada 5 rondas; quien quede fuera recibe daño directo en cada turno.
* **Suministros aéreos:** cada 5 rondas cae loot nuevo dentro de la zona segura.
* **Sistema de Clases:** Guerrero, Asesino y Arquero, cada uno con estadísticas y habilidades únicas.
* **Combate Táctico:** sistema de rangos, cooldowns y efectos de estado (veneno, buffs, aturdimiento).

---

## 2. Tecnologías y Herramientas

El proyecto ha sido construido utilizando estándares de **C++17** para garantizar eficiencia y seguridad de memoria.

* **Gestión de Memoria:** se ha preferido el uso de punteros inteligentes (`std::unique_ptr`) para evitar fugas de memoria.
* **Aleatoriedad:** un único generador `std::mt19937` con semilla, de modo que una misma semilla reproduce la misma partida.
* **Interfaz:** [FTXUI](https://github.com/ArthurSonzogni/FTXUI), una biblioteca de interfaces de terminal (ventanas, colores, barras de vida) que funciona en Windows, Linux y macOS. CMake la descarga automáticamente.
* **Compilación:** CMake con presets, compatible con MSVC, GCC y Clang.

---

## 3. Game Loop

La lógica del juego (`Game`) es una máquina de estados sin entrada ni salida por consola. La interfaz traduce cada tecla en una `PlayerAction`, se la envía a `Game` y vuelve a dibujar el estado resultante. El juego tiene tres fases: `CHOOSE_ACTION`, `CHOOSE_TARGET` y `GAME_OVER`.

1. **Inicialización:** generación del mapa, creación de jugadores y distribución inicial de loot.
2. **Inicio de Turno:** comprobación de victoria, daño de la tormenta, efectos de estado (veneno, aturdimiento) y reducción de cooldowns.
3. **Acción del Jugador:** moverse, atacar, usar una habilidad o un consumible, o pasar. Una acción no válida se rechaza con un aviso y el jugador conserva su turno. Si hay varios objetivos posibles, la partida pasa a `CHOOSE_TARGET` hasta que el jugador elige uno.
4. **Fin de Turno:** recogida de loot y paso al siguiente jugador. Al cerrar una ronda, la zona segura se actualiza y pueden caer suministros.
5. **Renderizado:** la interfaz redibuja la pantalla tras cada tecla.

---

## 4. Arquitectura del Software

El código se compila en dos objetivos de CMake:

* `battle_royale_core` (biblioteca estática): toda la lógica del juego, sin dependencias de la terminal. Se puede probar y reutilizar sin interfaz.
* `BattleRoyale` (ejecutable): la interfaz FTXUI, que solo lee el estado de `Game` y le envía acciones.

```
src/
├── core/       Game (máquina de estados), GameConfig, tipos y zona segura
├── entities/   Character, las clases (Warrior, Assassin, Ranger) y PlayerFactory
├── items/      armas, armaduras, consumibles, habilidades y sus factorías
├── map/        mapa, generación procedural y loot
├── ui/         pantallas de configuración y partida (TerminalUI, GameView)
└── main.cpp
tests/          pruebas unitarias de battle_royale_core (doctest)
```

Todos los valores ajustables (estadísticas de las clases, tormenta, densidad del mapa, tamaño del mapa, probabilidades de loot) están en `src/core/GameConfig.hpp`.

### 4.1. Jerarquía de Entidades

La base del juego es el polimorfismo. Todas las entidades heredan de una clase común.

* `GameObject`: clase base. Contiene posición `(x,y)` y sprite.
  * `Character` (abstracta): añade HP, Ataque, Defensa, Inventario y gestión de *Status Effects*.
    * `Warrior`: tanque. Alta defensa. Habilidades: *Heavy Strike*, *Battle Cry*.
    * `Assassin`: DPS. Alto daño. Habilidades: *Viper Strike* (veneno), *Armor Piercer*.
    * `Ranger`: rango. Ataque a distancia. Habilidades: *Double Shot*, *Headshot*.

Cada clase se identifica con el enum `PlayerClass`.

### 4.2. Sistema de Habilidades

Las habilidades son objetos que heredan de `Ability`. `TryUse` comprueba el cooldown y llama a `Execute`, que cada habilidad implementa:

```cpp
class Ability {
public:
    std::string TryUse(Character& user, Character* target);
    virtual int GetRangeBonus() const;
    virtual bool RequiresTarget() const;
    // ...
protected:
    virtual std::string Execute(Character& user, Character* target) = 0;
};
```

| Habilidad (clase)             | Efecto                                                   | Cooldown |
|-------------------------------|----------------------------------------------------------|----------|
| *Heavy Strike* (`HeavyStrike`)  | 150% del ataque.                                         | 4        |
| *Battle Cry* (`BattleCry`)      | +3 de ataque y +3 de defensa durante 3 turnos. Sin objetivo. | 5    |
| *Viper Strike* (`ViperStrike`)  | Golpe normal + veneno (5 de daño por turno durante 3 turnos). | 4   |
| *Armor Piercer* (`ArmorPiercer`) | 15 de daño que ignora la defensa.                       | 4        |
| *Headshot* (`Snipe`)            | 150% del ataque, con +3 de alcance.                      | 7        |
| *Double Shot* (`MultiShot`)     | Dos disparos al 70% del ataque cada uno.                 | 3        |

### 4.3. Factory para Creación de Personajes

Se utiliza el patrón Factory para instanciar personajes, armas, armadura y consumibles:

* `PlayerFactory`: crea instancias de `Warrior`, `Assassin` y `Ranger` a partir de un `PlayerClass`.
* `ArmorFactory`: crea armaduras con diferentes niveles de defensa.
* `WeaponFactory`: crea armas con distintos valores de ataque.
* `ConsumableFactory`: crea pociones de salud y pergaminos de teletransporte.

---

## 5. Algoritmos Clave

### 5.1. Gestión de Zona Segura

La clase `SafeZoneManager` gestiona la reducción periódica de la zona segura. Controla un rectángulo (`minX, maxX, minY, maxY`) que, a partir de la ronda 20, se reduce cada 5 rondas. Un jugador que empieza su turno fuera de la zona segura recibe 5 de daño directo (ignora la armadura).

### 5.2. Generación Procedural del Mapa

El mapa es único en cada partida y su tamaño depende del número de jugadores (25×20 con 2, 35×25 con 3 y 45×35 con 4). Se utiliza una distribución uniforme para colocar muros (10% de densidad) y loot (1% de densidad).

* **Algoritmo**:
  1. Inicializar una cuadrícula vacía.
  2. Iterar sobre cada celda y asignar muros.
  3. Distribuir loot aleatoriamente en celdas vacías.
  4. Colocar a los jugadores en posiciones aleatorias libres.

### 5.3. Cálculo de Distancia (Chebyshev)

Para el sistema de rangos en una cuadrícula, se utiliza la **Distancia de Chebyshev**:

`Distancia = max(|x2 - x1|, |y2 - y1|)`: esto permite que el rango de ataque sea coherente y justo, permitiendo atacar en diagonal a la misma distancia que en línea recta.

---

## 6. Manual de Usuario

### Interfaz Visual

Al arrancar, una pantalla de configuración permite elegir el número de jugadores y la clase de cada uno. Durante la partida, el mapa ocupa la izquierda y a la derecha se muestran:

* **Players:** todos los jugadores con su barra de vida; `►` marca al jugador en turno.
* **Panel del turno:** vida, ataque, defensa y alcance (ataque y defensa en verde si hay un bonus activo), equipo, efectos de estado con los turnos que les quedan, inventario, habilidades (listas o con los turnos de cooldown) y enemigos en rango.
* **Log:** los últimos eventos de la partida, coloreados por tipo y separados por ronda; los de rondas anteriores aparecen atenuados.

La cabecera indica la ronda, de quién es el turno y cuándo llega la tormenta o se reduce la zona. En la última línea aparecen las teclas disponibles y, en amarillo, el motivo si una acción no es válida. `H` abre una ayuda con los controles, la leyenda del mapa y las reglas.

| Símbolo     | Significado                                   | Color                  |
|-------------|-----------------------------------------------|------------------------|
| `██`        | Muro / Obstáculo                              | Gris                   |
| `♦`         | Loot: se recoge al pisarlo                    | Amarillo               |
| (fondo)     | Casillas al alcance del jugador en turno      | Azul oscuro            |
| (fondo)     | Casillas que cubrirá la próxima reducción     | Ámbar (2 rondas antes) |
| (fondo)     | Tormenta (fuera de la zona segura)            | Rojo oscuro            |
| `A`, `B`... | Jugador                                       | Color de su clase      |

El Guerrero es rojo, el Asesino cian y el Arquero verde. El jugador en turno aparece sobre fondo de su color, y al elegir objetivo cada enemigo atacable aparece sobre fondo amarillo con su número (`B1`, `C2`...).

### Controles

Cada tecla actúa al pulsarla; no hace falta Enter.

**Pantalla de configuración**

* `↑` / `↓` para cambiar de fila y `←` / `→` para cambiar la opción.
* `Enter` para empezar la partida.

**Partida**

* **Movimiento:** `W`, `A`, `S`, `D` o las flechas.
* **Consumibles:** `1 - 4` para usar un objeto del inventario.
* **Habilidades:** `Z`, `X`.
* **Atacar:** `F`. Si hay un solo enemigo en rango, el ataque es inmediato; si hay varios, se elige con `1 - 9` (`Esc` cancela).
* **Pasar Turno:** `Q`.
* **Ayuda:** `H` o `?` (cualquier tecla la cierra).
* **Fin de la partida:** `R` para jugar otra vez, `Q` o `Esc` para salir.
* **Salir:** `Ctrl+C` en cualquier momento.

### Tamaño de la Terminal

El mapa necesita una terminal lo bastante grande. Cada casilla ocupa dos columnas para que se vea cuadrada; si la terminal no es lo bastante ancha, el juego pasa solo a un mapa compacto de una columna por casilla. Si tampoco cabe, muestra un aviso hasta que se amplíe la ventana o se reduzca la fuente.

| Jugadores | Mapa  | Terminal mínima (columnas × filas) | Con mapa compacto |
|-----------|-------|------------------------------------|-------------------|
| 2         | 25×20 | 96 × 24                            | 71 × 24           |
| 3         | 35×25 | 116 × 29                           | 81 × 29           |
| 4         | 45×35 | 136 × 39                           | 91 × 39           |

En Windows se recomienda usar **Windows Terminal**.

---

## 7. Instalación y Ejecución

El proyecto es compatible con Windows, Linux y macOS. Se compila con **CMake** (3.21 o superior) y cualquier compilador con soporte de C++17 (MSVC, GCC o Clang).

La primera configuración descarga FTXUI (v7.0.3) y doctest (v2.5.3) desde GitHub, por lo que necesita conexión a Internet. Las siguientes compilaciones reutilizan la copia descargada en la carpeta `build`.

### Opción A: Línea de Comandos (todas las plataformas)

Desde la carpeta raíz del proyecto:

```bash
cmake --preset release
cmake --build --preset release
```

El ejecutable se genera en:

* Linux / macOS: `build/release/BattleRoyale`
* Windows: `build/release/Release/BattleRoyale.exe`

Para una compilación de depuración, usar el preset `debug` en lugar de `release`.

Sin presets (por ejemplo, con una versión de CMake anterior):

```bash
cmake -S . -B build
cmake --build build --config Release
```

### Opción B: IDE

Visual Studio, CLion y VS Code (con la extensión *CMake Tools*) detectan `CMakePresets.json` automáticamente:

* **Visual Studio:** *Archivo → Abrir → Carpeta* y seleccionar la raíz del proyecto. Visual Studio solo muestra los presets *Visual Studio Debug* y *Visual Studio Release* (`vs-debug`, `vs-release`). Usan Ninja con MSVC y compilan en `build/vs-debug` y `build/vs-release`, separados de las carpetas de la línea de comandos. Desde una terminal, estos presets funcionan en una *Developer PowerShell for VS*.
* **CLion / VS Code:** abrir la carpeta del proyecto y elegir un preset. En Windows, VS Code muestra los presets `vs-*`; en Linux y macOS, `debug` y `release`.

Cada carpeta de `build/` queda ligada al generador con el que se configuró por primera vez (Visual Studio, Ninja...). Si CMake muestra *"Does not match the generator used previously"*, borrar esa carpeta o usar *Project → Delete Cache and Reconfigure* en Visual Studio.

### Pruebas

Las pruebas unitarias (carpeta `tests/`) usan [doctest](https://github.com/doctest/doctest) y se ejecutan con CTest después de compilar:

```bash
cmake --build --preset release
ctest --preset release
```

Cubren las reglas del juego sin interfaz: personajes, habilidades, objetos, zona segura, generación del mapa y el flujo de turnos de `Game`. También juegan 300 partidas con órdenes aleatorias y comprueban que todas terminan y que el estado es coherente tras cada orden. Cada `TEST_SUITE` aparece en CTest como una etiqueta, por lo que se puede ejecutar un grupo concreto, por ejemplo `ctest --preset release -L Character`.

Para escribir pruebas de situaciones concretas, `Game` tiene un constructor que recibe un mapa y unos jugadores ya preparados, sin nada aleatorio (ver `tests/TestHelpers.hpp`).

Las pruebas se compilan por defecto. Para omitirlas (y no descargar doctest), configurar con `-DBR_BUILD_TESTS=OFF`. La integración continua (GitHub Actions) compila y ejecuta las pruebas en Windows, Linux y macOS en cada push.
