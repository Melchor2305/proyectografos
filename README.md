# PROYECTO GRAFOS
Imagínese realizar un tour por toda Europa visitando estadios. Nuestro proyecto se basa exactamente en lo dicho, realizar un recorrido en el que haga la travesía arrancando de un estadio inicial por todos los estadios UEFA en los menores kilómetros posibles.

## Requisitos
1. Linux, macOS o Windows con WSL --> Calcular el tour (C++).
2. Python 3.8 o superior, matploltlib y pillow --> Ver el tour en un mapa.
3. Ficheros de datos.
4. Conexión a internet para descargar los ficheros y datos.

## Instalación
Desde la carpeta "proyectografos" descargar:
```
git clone <URL-del-repositorio>
cd <carpeta-del-repositorio>
pip install matplotlib pillow
g++ -O2 -std=c++17 -o tsp_estadios tsp_estadios.cpp
```
## Descargar mapa
El mapa base es `world.geojson`.
Está incluido en el repositorio, así que no hay que descargar nada más: `mapa_ruta.py` lo busca por defecto en la misma carpeta que el script. 
Si lo guardas en otro sitio, indícalo con `--mundo ruta/al/world.geojson`.

## Calcular un tour
En la terminal, dentro de la carpeta del proyecto, escribe:

```./tsp_estadios estadios_uefa_actualizado.csv --inicio "Old Trafford"```

En Windows escribe `tsp_estadios.exe` en vez de `tsp_estadios`.

Se puede cambiar "Old Trafford" por otro estadio/equipo, sin importar las tíldes ni las mayúsculas.
Si no escribes `--inicio` el programa te lo pregunta.

## Ver el tour en un mapa
Con el recorrido ya calculado escribe:

```python mapa_ruta.py ruta.csv --extent todo```

Se crean dos ficheros:
- Una imagen con el mapa de todo el recorrido dibujado, la linea va cambiando de color según se vaya distanciando(formato `png`).
- Una animación que va dibujando el recorrido paso a paso (formato `gif`).

## Estructura
La carpeta se divide en varios ficheros:
- El propio fichero donde se expone la realización del proyecto --> `README.md`
- Programa que calcula el recorrido --> `tsp_estadios.cpp`
- Programa que dibuja el recorrido en el mapa --> `mapa_ruta.py`
- Lista de estadios UEFA con sus coordenadas --> `estadios_uefa_actualizado`
- Mapa de fondo con los países --> `world.geojson`
- Recorrido calculado --> `ruta.py`
- Mapa final imagen (Varía depende el punto de salida) --> `mapa_ruta.png`
- Animación del mapa final --> `mapa_ruta.gif`
