# Console Battle Royale

**Console Battle Royale** es un simulador de batalla táctica por turnos que implementa mecánicas de supervivencia, loot y combate en un entorno de consola, desarrollado aplicando principios de Programación Orientada a Objetos y C++ Moderno.

---

## 1. Introducción y Descripción

El objetivo del proyecto es simular una experiencia Battle Royale completa en modo texto. Entre 2 y 4 jugadores compiten en un mapa generado proceduralmente donde la estrategia y el equipamiento determinan al vencedor.

### Mecánicas Principales

* **Supervivencia:** los jugadores aparecen sin equipo y deben buscar armas y armaduras (loot).
* **La Tormenta:** un algoritmo reduce el área jugable cada 5 rondas, infligiendo daño directo a quienes queden fuera.
* **Sistema de Clases:** Guerrero, Asesino y Arquero, cada uno con estadísticas y habilidades únicas.
* **Combate Táctico**: sistema de rangos, cooldowns y efectos de estado (veneno, buffs).

---

## 2. Tecnologías y Herramientas

El proyecto ha sido construido utilizando estándares de **C++ Moderno** para garantizar eficiencia y seguridad de memoria.

* **Gestión de Memoria:** se ha preferido el uso de punteros inteligentes (`std::unique_ptr`) para evitar fugas de memoria.

Para la renderización visual se ha utilizado:

* `<iostream>` y `Códigos ANSI`: para aumentar el rendimiento de escribir en consola y para colorear texto.

---

## 3. Game Loop

El juego sigue un bucle principal que gestiona el flujo de la partida:

1. **Inicialización:** configuración del mapa, creación de jugadores y distribución inicial de loot.
2. **Chequeo de Condiciones de Victoria:** verificación si queda un solo jugador en pie.
3. **Turnos de Jugadores:** cada jugador realiza acciones (moverse, atacar, usar habilidades/consumibles).
4. **Actualización de la Zona Segura:** la zona jugable se reduce periódicamente.
5. **Renderizado:** actualización de la consola para reflejar el estado actual del juego.

---

## 4. Arquitectura del Software

El código sigue una arquitectura modular:

* `core`: lógica del juego principal.
* `entities`: definiciones de personajes.
* `items`: armas, armaduras y consumibles.
* `abilities`: sistema de habilidades y efectos.
* `map`: generación y gestión del mapa.
* `systems`: gestión de input y renderizado en consola.

### 4.1. Jerarquía de Entidades

La base del juego es el polimorfismo. Todas las entidades heredan de una clase común.

* `GameObject`: clase base. Contiene posición `(x,y)` y sprite.
  * `Character` (abstracta): Añade HP, Ataque, Defensa, Inventario y gestión de *Status Effects*.
    * `Warrior`: tanque. Alta defensa. Habilidades: *Heavy Strike*, *Battle Cry*.
    * `Assassin`: DPS. Alto daño. Habilidades: *Viper Strike* (Veneno), *Armor Piercer*.
    * `Ranger`: rango. Ataque a distancia. Habilidades: *Snipe*, *MultiShot*.

### 4.2 Sistema de Habilidades

Las habilidades son objetos que heredan de `Ability`.

```cpp
class Ability {
public:
    virtual std::string Execute(Character& user, Character* target) = 0;
    // ...
};
```

Cada habilidad implementa su propia lógica en `Execute`, permitiendo efectos variados como daño, curación o estados alterados:

* `HeavyStrike`: daño alto al objetivo.
* `BattleCry`: aumenta defensa propia temporalmente.
* `ViperStrike`: daño moderado + aplica veneno.
* `ArmorPiercer`: daño que ignora parte de la defensa del objetivo.
* `Snipe`: ataque a distancia con alta precisión.
* `MultiShot`: ataca dos veces a un objetivo (para ser cambiado a múltiples objetivos en futuras versiones).

### 4.3. Factory para Creación de Personajes

Se utiliza el patrón Factory para instanciar personajes, armas, armadura y consumibles:

* `PlayerFactory`: crea instancias de `Warrior`, `Assassin` y `Ranger`.
* `ArmorFactory`: crea armaduras con diferentes niveles de defensa.
* `WeaponFactory`: crea armas con distintos valores de ataque.
* `ConsumableFactory`: crea pociones de salud y otros consumibles.

---

## 5. Algoritmos Clave

### 5.1. Gestión de Zona Segura

La clase `SafeZoneManager` gestiona la reducción periódica de la zona segura. Un algoritmo controla un rectángulo (`minX, maxX, minY, maxY`) que disminuye sus dimensiones cada 5 rondas, si un jugador no está dentro de la zona segura, este recibe daño directo.

### 5.2. Generación Procedural del Mapa

El mapa es único en cada partida. Se utiliza una distribución uniforme para colocar muros (10% densidad) y loot (1% densidad).

* **Algoritmo**:
  1. Inicializar una cuadrícula vacía.
  2. Iterar sobre cada celda y asignar muros.
  3. Distribuir loot aleatoriamente en celdas vacías.
  4. Instanciar jugadores en posiciones aleatorias libres.

### 5.2 Cálculo de Distancia (Chebyshev)

Para el sistema de rangos en una cuadrícula, se utiliza la **Distancia de Chebyshev**:

`Distancia = max(|x2 - x1|, |y2 - y1|)`: esto permite que el rango de ataque sea coherente y justo, permitiendo atacar en diagonal a la misma distancia que en línea recta.

---

## 6. Manual de Usuario

### Interfaz Visual

El juego utiliza Códigos ANSI para colorear la terminal, facilitando la lectura:

| Símbolo   | Significado        | Color          |
|-----------|--------------------|----------------|
| #         | Muro / Obstáculo   | Blanco         |
| L         | Loot (Caja)        | Amarillo       |
|           | Suelo Seguro       | (Vacío)        |
| ~         | Zona Peligrosa     | Rojo           |
| A, B, ... | Nombre del Jugador | Color de Clase |

(El Guerrero es Rojo, Asesino Cian, Arquero Verde).

### Controles

* **Movimiento:** `W`, `A`, `S`, `D` para mover el personaje.
* **Acciones:** `1 - 4` para usar consumibles del inventario.
* **Habilidades**: `Z`, `X` para usar habilidades.
* **Atacar:** Tecla `F` para seleccionar objetivo y atacar.
* **Saltar Turno:** Tecla `Q` para finalizar el turno sin acción.

## 7. Instalación y Ejecución

El proyecto es compatible con Windows, Linux y macOS.

### Opción A: Visual Studio (Recomendado Windows)

1. Abrir el archivo .sln.
2. Compilar en modo Debug o Release.
3. Ejecutar.

### Opción B: Línea de Comandos (G++/Clang)

Asegúrarse de estar en la carpeta raíz del proyecto y ejecutar:

```bash
g++ -o battle_royale src/*.cpp -I include/
./battle_royale
```
