# EDA_USEARCH_DEG

Integración del grafo **DEG (Dynamic Exploration Graph)** dentro de la librería de búsqueda vectorial **USearch**, desarrollada como trabajo del curso de EDA.

La idea del proyecto es trabajar sobre USearch y reemplazar su grafo jerárquico (HNSW) por un grafo DEG: un grafo regular de grado fijo que se construye y se refina de forma continua a medida que se insertan vectores.

---

## Autoría y créditos

Este trabajo se desarrolla sobre **USearch**, una librería creada por **Unum Cloud** (Ash Vardanian y colaboradores), publicada bajo licencia Apache 2.0. Todo el código de la librería pertenece a sus autores originales, y este repositorio incluye una copia de ella (versión 2.26.2) como base de trabajo.

Mi aporte consiste en lo siguiente:

- **Implementé `deg.hpp`**, el archivo que contiene el grafo DEG completo (inserción, búsqueda, balanceo de aristas y optimización continua). Es la parte central de este proyecto.
- **Integré DEG en `index.hpp`** con unas pocas modificaciones puntuales, todas protegidas con `#if defined(USEARCH_DEG)` (ver [Cambios en `index.hpp`](#cambios-en-indexhpp)). El resto de `index.hpp` es el original de USearch.
- **Armé la carpeta `deg_prueba/`**, fuera de USearch, donde desarrollé y probé `deg.hpp` antes de incorporarlo a la librería.

| Parte | Autoría |
|---|---|
| `deg.hpp` (en `usearch/include/usearch/` y en `deg_prueba/`) | Implementación propia |
| `usearch/include/usearch/index.hpp` | Original de USearch (Unum Cloud), con modificaciones mínimas propias para integrar DEG |
| Resto de `usearch/` | USearch (Unum Cloud), sin modificaciones |
| `.vscode/` | Configuración local del editor |

---

## Estructura del repositorio

```
EDA_USEARCH_DEG/
├── deg_prueba/
│   └── deg.hpp              # Implementación de DEG (versión de trabajo)
├── usearch/                 # USearch v2.26.2 (Unum Cloud)
│   └── include/usearch/
│       ├── deg.hpp          # Implementación de DEG integrada
│       ├── index.hpp        # USearch + puntos de integración de DEG
│       ├── index_dense.hpp  # Original, sin cambios
│       └── index_plugins.hpp# Original, sin cambios
└── .vscode/                 # Configuración local del editor
```

---

## Qué implementa `deg.hpp`

`deg.hpp` no se compila por separado: se incluye dentro de la clase `index_gt` de `index.hpp` (por eso no tiene `#include` ni declaración de clase propia y usa miembros como `neighbors_base_`, `node_at_` o `nodes_count_`).

### Parámetros del grafo

Definidos como macros al inicio del archivo:

| Macro | Valor | Uso |
|---|---|---|
| `GRADO` | 30 | Grado fijo de cada nodo del grafo. |
| `VECINOS` | 60 | Candidatos que se buscan al insertar un nodo (se sube a `2 * GRADO` si es menor). |
| `EPS_IN` | 0.2 | Factor de exploración (ε) durante la inserción. |
| `EPS_SE` | 0.05 | Factor de exploración (ε) durante las búsquedas de consulta. |
| `NUMPI` | 16 | Cantidad de nodos semilla adicionales al buscar. |
| `MAX_SWAP` | 5 | Máximo de pasos de intercambio al mejorar una arista. |
| `OPT_CADA` | 50 | Cada cuántas inserciones se dispara la optimización. |
| `OPT_NUEVOS` | 0 | Si es distinto de 0, optimiza también las aristas recién creadas. |
| `K_OPT` | 30 | Candidatos en las búsquedas internas de optimización. |
| `EPS_OPT` | 0.001 | ε en las búsquedas internas de optimización. |
| `FACTOR_OPT` | 10 | Factor que escala el total de optimizaciones. |

### Funciones principales

- **`insertarD`**: punto de entrada para insertar un nodo. Si hay pocos nodos (≤ `GRADO + 1`) conecta con todos; si no, llama a `balanceo`. Cada `OPT_CADA` inserciones lanza la optimización.
- **`balanceo`**: busca candidatos cercanos y construye los `GRADO` vecinos del nuevo nodo, verificando la condición tipo MRNG (`revMRNG`) y quitando aristas de los vecinos para mantener el grado constante.
- **`busquedaR`**: búsqueda por rango sobre el grafo con factor ε. Tiene una versión genérica (con consulta y predicado) y otra que trabaja con un nodo ya insertado y devuelve pares índice/distancia.
- **`mejorarAr`**: intenta mejorar una arista intercambiándola por otras (hasta `MAX_SWAP` pasos) y revierte todo si no logra mejora.
- **`Nome`**: optimiza las aristas de un nodo.
- **`opSet`**: elige qué nodos optimizar (al azar o los de mayor suma de pesos de aristas).
- **`numopt` / `objetivo_opt`**: calculan cuántas optimizaciones corresponden según el avance de la construcción.
- **`buscar`**: búsqueda de consulta; arma las semillas (el nodo de entrada más `NUMPI` nodos repartidos) y llama a `busquedaR` con `EPS_SE`.
- **`insertarA`, `quitarAr`, `existec`, `dis_ono`, `rpesody`**: utilidades para agregar o quitar aristas, consultar si existen y mantener el vector `peso` con las distancias de cada arista.

---

## Cambios en `index.hpp`

Los cambios funcionales respecto a USearch v2.26.2 son estos, todos bajo `#if defined(USEARCH_DEG)`:

1. **Includes extra** (`<limits>`, `<string>`, `<vector>`) cuando DEG está activo.
2. **Verificación de capacidad** al agregar un nodo: se rechaza la inserción si `connectivity_base < GRADO + 2`.
3. **Inserción**: en lugar del procedimiento HNSW se llama a `insertarD`, y se actualizan las estadísticas de distancias calculadas y nodos visitados.
4. **Búsqueda**: se llama a `buscar` en lugar de la búsqueda HNSW.
5. **`choose_random_level_`**: devuelve siempre nivel 0, de modo que el grafo tiene un solo nivel (DEG no es jerárquico).
6. **`#include "deg.hpp"`** dentro de la clase `index_gt`.

Además, el archivo difiere del original en formato (estilo de llaves y comentarios), sin cambio de comportamiento.

---

## Cómo activar DEG

DEG se activa definiendo la macro `USEARCH_DEG` al compilar. Sin ella, USearch se comporta exactamente como el original.

Requisitos:

- C++17 o superior.
- `connectivity_base >= GRADO + 2` (es decir, ≥ 32). El valor por defecto de USearch (`connectivity = 16`, `connectivity_base = 32`) ya lo cumple.
- Las dependencias de USearch (`numkong` y `stringzilla`) son submódulos del proyecto original y **no están incluidos en este repositorio**; hay que agregarlos aparte.

Ejemplo de compilación (adaptar rutas):

```bash
g++ -std=c++17 -O2 -DUSEARCH_DEG -Iusearch/include -Iusearch/numkong/include main.cpp -o main
```

---

## Créditos y referencias

- **USearch**, de Unum Cloud (Ash Vardanian y colaboradores), licencia Apache 2.0: <https://github.com/unum-cloud/USearch>. La licencia original se conserva en `usearch/LICENSE`.
- **DEG**: Hezel, Barthel, Schall y Jung, *Fast Approximate Nearest Neighbor Search with a Dynamic Exploration Graph using Continuous Refinement*, 2023: <https://arxiv.org/abs/2307.10479>.
