# Proyecto Grafos

Imagina hacer un tour por toda Europa visitando estadios. Este proyecto calcula un recorrido que, partiendo de un estadio inicial, pasa por todos los estadios UEFA del dataset y vuelve al punto de salida recorriendo los menos kilómetros posibles (distancias en línea recta). Después dibuja ese recorrido sobre un mapa.

## Requisitos

- Linux, macOS o Windows con WSL.
- g++ con soporte de C++17: calcula el tour.
- Python 3.8 o superior con matplotlib y pillow: dibuja el mapa.
- Git: para descargar el proyecto (opcional si usas la descarga en ZIP).
- Conexión a internet, solo para descargar el proyecto e instalar lo anterior.

## Instalación

### 1. Abrir una terminal

- **Ubuntu / Linux:** abre la aplicación *Terminal*.
- **macOS:** abre la aplicación *Terminal*.
- **Windows:** primero hay que instalar WSL (solo la primera vez). Abre *PowerShell como administrador*, ejecuta `wsl --install` y reinicia el ordenador. Después abre la aplicación **Ubuntu** desde el menú Inicio: esa es la terminal que se usa en todos los pasos siguientes.

### 2. Instalar lo necesario

Ubuntu, Linux y Windows (WSL):

```
sudo apt install build-essential git python3-matplotlib python3-pil
```

macOS:

```
xcode-select --install
pip3 install matplotlib pillow
```

Si usas Anaconda: `conda install matplotlib pillow`.

### 3. Descargar el proyecto

```
git clone https://github.com/Melchor2305/proyectografos.git
cd proyectografos
```

Si no quieres usar git, en la página del repositorio pulsa **Code > Download ZIP**, descomprime el archivo y entra en la carpeta resultante con `cd`.

### 4. Compilar el programa

```
g++ -O2 -std=c++17 -o tsp_estadios tsp_estadios.cpp
```

Si todo va bien no muestra nada y aparece un archivo nuevo llamado `tsp_estadios`.

## Mapa base

El mapa de fondo es `world.geojson`. Está incluido en el repositorio, así que no hay que descargar nada más: `mapa_ruta.py` lo busca por defecto en la misma carpeta que el script. Si lo guardas en otro sitio, indícalo con `--mundo ruta/al/world.geojson`.

## Calcular un tour

En la terminal, dentro de la carpeta del proyecto, escribe:

```
./tsp_estadios estadios_uefa_actualizado.csv --inicio "Old Trafford"
```

Tarda unos 20 segundos. Muestra por pantalla los estadios en orden de visita, con los km de cada tramo, y guarda el recorrido en `ruta.csv`.

Puedes cambiar "Old Trafford" por cualquier otro estadio o equipo; no importan las tildes ni las mayúsculas. Si no escribes `--inicio`, el programa te lo pregunta.

Otras opciones:

- `--excluir "A,B"`: quita países del recorrido, separados por comas y con el nombre en inglés del CSV. Por ejemplo, `--excluir "Greenland,Russia,Kazakhstan"`.
- `--sin-listado`: no imprime por pantalla el listado de estadios.

En el archivo: "ejemplos_busqueda.md" se da un listado de posibles equipos/estadios que se pueden utilizar como punto de salida para diferentes pruebas, o casos.

## Ver el tour en un mapa

Con el recorrido ya calculado, en la misma carpeta escribe:

```
python3 mapa_ruta.py ruta.csv
```

Se crean dos ficheros:

- `mapa_ruta.png`: imagen con el recorrido completo. El color de la línea va del azul al rojo según el orden de la visita, y la estrella roja marca el estadio de salida.
- `mapa_ruta.gif`: animación que dibuja el recorrido paso a paso. Ábrela con un navegador.

Opciones:

- `--extent todo`: muestra también Groenlandia, Siberia y Kazajistán. Por defecto el mapa se recorta a Europa.
- `--sin-gif`: genera solo la imagen, que es más rápido.

## Estructura

- `README.md`: este documento.
- `tsp_estadios.cpp`: programa que calcula el recorrido.
- `mapa_ruta.py`: programa que dibuja el recorrido en el mapa.
- `estadios_uefa_actualizado.csv`: lista de estadios UEFA con sus coordenadas.
- `world.geojson`: mapa de fondo con los países.
- `ruta.csv`: recorrido calculado (se genera al ejecutar `tsp_estadios`).
- `mapa_ruta.png`: mapa final en imagen (se genera al ejecutar `mapa_ruta.py`).
- `mapa_ruta.gif`: animación del mapa final (se genera al ejecutar `mapa_ruta.py`).
- `ejemplos_busqueda.md` : listado de posibles ejemplo de equipos o estadios para pruebas.
- Recorrido calculado --> `ruta.py`
- Mapa final imagen (Varía depende el punto de salida) --> `mapa_ruta.png`
- Animación del mapa final --> `mapa_ruta.gif`
