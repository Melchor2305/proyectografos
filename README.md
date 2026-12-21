# PROYECTO GRAFOS
Imagínese realizar un tour por toda Europa visitando estadios. Nuestro proyecto se basa exactamente en lo dicho, realizar un recorrido en el que haga la travesía arrancando de un estadio inicial por todos los estadios UEFA en los menores kilómetros posibles.

## Requisitos
1. Linux, macOS o Windows con WSL --> Calcular el tour (C++).
2. Python 3.8 o superior, matploltlib y pillow --> Ver el tour en un mapa.
3. Ficheros de datos.
4. Conexión a internet para descargar los ficheros y datos.

## Instalación

#### 1. Abrir una terminal

- **Ubuntu / Linux:** abre la aplicación *Terminal*.
- **macOS:** abre la aplicación *Terminal*.
- **Windows:** primero hay que instalar WSL (solo la primera vez). Abre *PowerShell como administrador*, ejecuta `wsl --install` y reinicia el ordenador. Después abre la aplicación **Ubuntu** desde el menú Inicio: esa es la terminal que se usa en todos los pasos siguientes.

#### 2. Instalar lo necesario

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

#### 3. Descargar el proyecto

```
git clone https://github.com/Melchor2305/proyectografos.git
cd proyectografos
```

Si no quieres usar git, en la página del repositorio pulsa **Code > Download ZIP**, descomprime el archivo y entra en la carpeta resultante con `cd`.

#### 4. Compilar el programa

```
g++ -O2 -std=c++17 -o tsp_estadios tsp_estadios.cpp
```

Si todo va bien no muestra nada y aparece un archivo nuevo llamado `tsp_estadios`.

## Descargar el mapa
El mapa base es `world.geojson`.
Está incluido en el repositorio, así que no hay que descargar nada más: `mapa_ruta.py` lo busca por defecto en la misma carpeta que el script. 
Si lo guardas en otro sitio, indícalo con `--mundo ruta/al/world.geojson`.

## Calcular un tour
En la terminal, dentro de la carpeta del proyecto, escribe:
```
./tsp_estadios estadios_uefa_actualizado.csv --inicio "Old Trafford"
```
En Windows escribe `tsp_estadios.exe` en vez de `tsp_estadios`.

Se puede cambiar "Old Trafford" por otro estadio/equipo, sin importar las tíldes ni las mayúsculas.
Si no escribes `--inicio` el programa te lo pregunta.

Puedes excluir paises con la opcion --excluir "A,B" (separas los paises a excluir entre comas).
Puedes pedir que no te genere el listado de todos los estadios con la opcion --sin-listado .

## Ver el tour en un mapa
Con el recorrido ya calculado escribe(en la terminal de la carpeta donde esten los archivos):
```
python mapa_ruta.py ruta.csv --extent todo
```
Se crean dos ficheros:
- Una imagen con el mapa de todo el recorrido dibujado, la linea va cambiando de color según se vaya distanciando(formato `png`).
- Una animación que va dibujando el recorrido paso a paso (formato `gif`).
Puedes pedir que no genere el gif, con la opcion --sin-gif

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
