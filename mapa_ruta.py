#!/usr/bin/env python3
"""
Dibuja la ruta generada por tsp_estadios (ruta.csv) sobre un mapa de Europa.

Genera:
  - <prefijo>.png : mapa final con la ruta completa
  - <prefijo>.gif : animación donde el camino se va dibujando tramo a tramo

Requisitos: pip install matplotlib pillow
Uso:
  python mapa_ruta.py ruta.csv
  python mapa_ruta.py ruta.csv --extent todo        # incluye Groenlandia, Siberia, etc.
  python mapa_ruta.py ruta.csv --frames 200 --fps 20 --salida mi_mapa
"""
import argparse
import csv
import json
import math
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import animation
from matplotlib.collections import LineCollection, PolyCollection


def leer_ruta(fichero):
    with open(fichero, encoding="utf-8") as f:
        filas = list(csv.DictReader(f, delimiter=";"))
    for r in filas:
        r["lat"], r["lon"] = float(r["lat"]), float(r["lon"])
        r["km_tramo"], r["km_acumulado"] = float(r["km_tramo"]), float(r["km_acumulado"])
    return filas


def leer_paises(fichero):
    """Devuelve la lista de anillos exteriores de todos los polígonos (lon, lat)."""
    gj = json.load(open(fichero, encoding="utf-8"))
    anillos = []
    for feat in gj["features"]:
        g = feat["geometry"]
        polys = g["coordinates"] if g["type"] == "MultiPolygon" else [g["coordinates"]]
        for p in polys:
            anillos.append(p[0])
    return anillos


def preparar_ejes(ax, paises, ruta, extent):
    ax.add_collection(PolyCollection(paises, facecolors="#eef1ea", edgecolors="#9aa39a",
                                     linewidths=0.4, zorder=1))
    ax.set_facecolor("#cfe3f2")
    if extent == "europa":
        xmin, xmax, ymin, ymax = -25, 45, 33, 72
    else:
        lons = [r["lon"] for r in ruta]; lats = [r["lat"] for r in ruta]
        xmin, xmax = min(lons) - 3, max(lons) + 3
        ymin, ymax = min(lats) - 3, max(lats) + 3
    ax.set_xlim(xmin, xmax); ax.set_ylim(ymin, ymax)
    # corrección de aspecto: 1º de longitud mide menos que 1º de latitud
    ax.set_aspect(1 / math.cos(math.radians((ymin + ymax) / 2)))
    ax.set_xticks([]); ax.set_yticks([])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("ruta", help="CSV generado por tsp_estadios")
    ap.add_argument("--mundo", default=str(Path(__file__).with_name("world.geojson")))
    ap.add_argument("--salida", default="mapa_ruta", help="prefijo de los ficheros de salida")
    ap.add_argument("--extent", choices=["europa", "todo"], default="europa")
    ap.add_argument("--frames", type=int, default=150, help="nº de fotogramas del GIF")
    ap.add_argument("--fps", type=int, default=15)
    ap.add_argument("--sin-gif", action="store_true")
    a = ap.parse_args()

    ruta = leer_ruta(a.ruta)
    paises = leer_paises(a.mundo)
    n = len(ruta) - 1                       # tramos (el último vuelve al inicio)
    pts = [(r["lon"], r["lat"]) for r in ruta]
    segs = [[pts[i], pts[i + 1]] for i in range(n)]
    total = ruta[-1]["km_acumulado"]
    inicio = ruta[0]

    cmap = plt.get_cmap("turbo")
    colores = [cmap(i / max(1, n - 1)) for i in range(n)]

    # ------------------------------------------------------------------ PNG
    fig, ax = plt.subplots(figsize=(13, 9), dpi=130)
    preparar_ejes(ax, paises, ruta, a.extent)
    ax.add_collection(LineCollection(segs, colors=colores, linewidths=0.9, zorder=3))
    ax.scatter([p[0] for p in pts[:-1]], [p[1] for p in pts[:-1]], s=5, c="#222", zorder=4)
    ax.scatter([inicio["lon"]], [inicio["lat"]], marker="*", s=260, c="red",
               edgecolors="black", linewidths=0.8, zorder=6)
    ax.set_title(f"Ruta circular por {n} estadios UEFA  ·  {total:,.0f} km\n"
                 f"Salida y llegada: {inicio['estadio']} ({inicio['ciudad']}, {inicio['pais']})",
                 fontsize=13)
    fig.tight_layout()
    fig.savefig(a.salida + ".png")
    plt.close(fig)
    print(f"Guardado {a.salida}.png")

    if a.sin_gif:
        return

    # ------------------------------------------------------------------ GIF
    fig, ax = plt.subplots(figsize=(10, 7.2), dpi=90)
    preparar_ejes(ax, paises, ruta, a.extent)
    lc = LineCollection([], linewidths=1.1, zorder=3)
    ax.add_collection(lc)
    ax.scatter([p[0] for p in pts[:-1]], [p[1] for p in pts[:-1]], s=3, c="#777", zorder=2)
    ax.scatter([inicio["lon"]], [inicio["lat"]], marker="*", s=220, c="red",
               edgecolors="black", linewidths=0.8, zorder=6)
    actual, = ax.plot([], [], "o", ms=8, mfc="white", mec="black", mew=1.5, zorder=7)
    texto = ax.text(0.01, 0.99, "", transform=ax.transAxes, va="top", ha="left", fontsize=10,
                    bbox=dict(boxstyle="round", fc="white", ec="#888", alpha=0.9), zorder=10)

    frames = min(a.frames, n)
    # reparte los tramos de forma uniforme entre los fotogramas (+ pausa final)
    indices = [round((k + 1) * n / frames) for k in range(frames)] + [n] * (a.fps)

    def dibujar(k):
        k = indices[k]
        lc.set_segments(segs[:k])
        lc.set_color(colores[:k])
        x, y = pts[k]
        actual.set_data([x], [y])
        r = ruta[k]
        texto.set_text(f"Estadio {k}/{n}\n{r['estadio']}\n{r['ciudad']}, {r['pais']}\n"
                       f"{r['km_acumulado']:,.0f} km de {total:,.0f} km")
        return lc, actual, texto

    ax.set_title(f"Ruta circular por {n} estadios UEFA", fontsize=12)
    fig.tight_layout()
    anim = animation.FuncAnimation(fig, dibujar, frames=len(indices), blit=False)
    anim.save(a.salida + ".gif", writer=animation.PillowWriter(fps=a.fps))
    plt.close(fig)
    print(f"Guardado {a.salida}.gif")


if __name__ == "__main__":
    main()
