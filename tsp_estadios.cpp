// ============================================================================
//  Ruta circular mínima (TSP) por todos los estadios UEFA
//  - Distancias: línea recta sobre la esfera (haversine), en km
//  - Heurística: Vecino más cercano -> 2-opt + Or-opt -> Iterated Local Search
//
//  Compilar:  g++ -O2 -std=c++17 -o tsp_estadios tsp_estadios.cpp
//  Ejecutar:  ./tsp_estadios estadios_uefa_congelado.csv [opciones]
//
//  Opciones:
//    --tiempo S       segundos de optimización (por defecto 20)
//    --semilla N      semilla del generador aleatorio (por defecto 1)
//    --excluir "A,B"  países a excluir, tal y como aparecen en el CSV
//                     (p.ej. "Greenland,Russia,Kazakhstan")
//    --inicio "texto" estadio/equipo de partida (si no, lo pregunta)
//    --salida fich    CSV de salida con la ruta (por defecto ruta.csv)
//    --sin-listado    no imprime por pantalla el listado de estadios en orden
//                     (por defecto sí lo imprime, y siempre se guarda en ruta.csv)
// ============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// ----------------------------------------------------------------------------
//  Datos
// ----------------------------------------------------------------------------
struct Estadio {
    string nombre, ciudad, equipos_raw, pais;
    vector<string> equipos;      // equipos locales separados
    double lat = 0, lon = 0;
    string nombre_n, ciudad_n;   // normalizados (para buscar)
    vector<string> equipos_n;
};

// ----------------------------------------------------------------------------
//  Normalización de texto: minúsculas, sin acentos, solo letras/números
//  (así "Atlético", "atletico" y "ATLETICO" son lo mismo)
// ----------------------------------------------------------------------------
static string plegar_codepoint(uint32_t c) {
    if (c < 128) {
        if (isalnum((int)c)) return string(1, (char)tolower((int)c));
        return " ";
    }
    // Latin-1 suplemento
    if (c >= 0xC0 && c <= 0xFF) {
        if (c <= 0xC5 || (c >= 0xE0 && c <= 0xE5)) return "a";
        if (c == 0xC6 || c == 0xE6) return "ae";
        if (c == 0xC7 || c == 0xE7) return "c";
        if ((c >= 0xC8 && c <= 0xCB) || (c >= 0xE8 && c <= 0xEB)) return "e";
        if ((c >= 0xCC && c <= 0xCF) || (c >= 0xEC && c <= 0xEF)) return "i";
        if (c == 0xD0 || c == 0xF0) return "d";
        if (c == 0xD1 || c == 0xF1) return "n";
        if ((c >= 0xD2 && c <= 0xD6) || c == 0xD8 || (c >= 0xF2 && c <= 0xF6) || c == 0xF8) return "o";
        if (c == 0xD7 || c == 0xF7) return " ";
        if ((c >= 0xD9 && c <= 0xDC) || (c >= 0xF9 && c <= 0xFC)) return "u";
        if (c == 0xDD || c == 0xFD || c == 0xFF) return "y";
        if (c == 0xDE || c == 0xFE) return "th";
        if (c == 0xDF) return "ss";
    }
    // Latin extendido-A
    if (c >= 0x100 && c <= 0x17F) {
        if (c <= 0x105) return "a";
        if (c <= 0x10D) return "c";
        if (c <= 0x111) return "d";
        if (c <= 0x11B) return "e";
        if (c <= 0x123) return "g";
        if (c <= 0x127) return "h";
        if (c <= 0x131) return "i";
        if (c <= 0x133) return "ij";
        if (c <= 0x135) return "j";
        if (c <= 0x138) return "k";
        if (c <= 0x142) return "l";
        if (c <= 0x14B) return "n";
        if (c <= 0x151) return "o";
        if (c <= 0x153) return "oe";
        if (c <= 0x159) return "r";
        if (c <= 0x161) return "s";
        if (c <= 0x167) return "t";
        if (c <= 0x173) return "u";
        if (c <= 0x175) return "w";
        if (c <= 0x178) return "y";
        if (c <= 0x17E) return "z";
        return "s";
    }
    if (c == 0x218 || c == 0x219 || c == 0x15E || c == 0x15F) return "s";
    if (c == 0x21A || c == 0x21B) return "t";
    if (c == 0x259 || c == 0x18F) return "a";   // ə (azerí)
    return " ";                                   // comillas, guiones largos...
}

string normalizar(const string& s) {
    string out;
    for (size_t i = 0; i < s.size();) {
        unsigned char b = s[i];
        uint32_t cp; int len;
        if (b < 0x80)      { cp = b; len = 1; }
        else if ((b >> 5) == 6)  { cp = b & 0x1F; len = 2; }
        else if ((b >> 4) == 14) { cp = b & 0x0F; len = 3; }
        else               { cp = b & 0x07; len = 4; }
        for (int k = 1; k < len && i + k < s.size(); k++) cp = (cp << 6) | (s[i + k] & 0x3F);
        i += len;
        out += plegar_codepoint(cp);
    }
    // colapsar espacios
    string res; bool sp = true;
    for (char ch : out) {
        if (ch == ' ') { if (!sp) res += ' '; sp = true; }
        else { res += ch; sp = false; }
    }
    if (!res.empty() && res.back() == ' ') res.pop_back();
    return res;
}

// ----------------------------------------------------------------------------
//  Lectura del CSV (separador ';')
//  Cabecera: Confederation;Stadium;City;HomeTeams;Capacity;Country;Lat;Lon;Coord_Origen
// ----------------------------------------------------------------------------
static string trim(string s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

vector<Estadio> leer_csv(const string& fichero) {
    ifstream f(fichero);
    if (!f) { cerr << "No se puede abrir " << fichero << "\n"; exit(1); }
    vector<Estadio> v;
    string linea;
    getline(f, linea);                                  // cabecera
    if (linea.size() >= 3 && (unsigned char)linea[0] == 0xEF) linea.erase(0, 3);  // BOM
    while (getline(f, linea)) {
        if (trim(linea).empty()) continue;
        vector<string> c; string campo; stringstream ss(linea);
        while (getline(ss, campo, ';')) c.push_back(trim(campo));
        if (c.size() < 8) continue;
        Estadio e;
        e.nombre = c[1]; e.ciudad = c[2]; e.equipos_raw = c[3]; e.pais = c[5];
        try { e.lat = stod(c[6]); e.lon = stod(c[7]); } catch (...) { continue; }
        stringstream st(c[3]); string t;
        while (getline(st, t, ',')) {
            t = trim(t);
            if (!t.empty() && t != "-") e.equipos.push_back(t);
        }
        e.nombre_n = normalizar(e.nombre);
        e.ciudad_n = normalizar(e.ciudad);
        for (auto& q : e.equipos) e.equipos_n.push_back(normalizar(q));
        v.push_back(move(e));
    }
    return v;
}

// ----------------------------------------------------------------------------
//  Distancia haversine (km)
// ----------------------------------------------------------------------------
double haversine(double lat1, double lon1, double lat2, double lon2) {
    const double R = 6371.0088, rad = M_PI / 180.0;
    double dphi = (lat2 - lat1) * rad, dl = (lon2 - lon1) * rad;
    double a = sin(dphi / 2) * sin(dphi / 2) +
               cos(lat1 * rad) * cos(lat2 * rad) * sin(dl / 2) * sin(dl / 2);
    return 2 * R * asin(min(1.0, sqrt(a)));
}

// ----------------------------------------------------------------------------
//  Búsqueda del estadio de partida (por nombre de estadio o de equipo)
// ----------------------------------------------------------------------------
vector<int> buscar(const vector<Estadio>& E, const string& consulta) {
    string q = normalizar(consulta);
    if (q.empty()) return {};
    vector<int> exactos, parciales;
    for (int i = 0; i < (int)E.size(); i++) {
        bool ex = (E[i].nombre_n == q), pa = (E[i].nombre_n.find(q) != string::npos);
        for (auto& t : E[i].equipos_n) {
            if (t == q) ex = true;
            if (t.find(q) != string::npos) pa = true;
        }
        if (ex) exactos.push_back(i);
        else if (pa) parciales.push_back(i);
    }
    return exactos.empty() ? parciales : exactos;   // si hay coincidencia exacta, solo esas
}

int elegir_inicio(const vector<Estadio>& E, string consulta) {
    while (true) {
        if (consulta.empty()) {
            cout << "\nEstadio o equipo de partida: ";
            if (!getline(cin, consulta)) exit(1);
        }
        vector<int> r = buscar(E, consulta);
        if (r.empty()) {
            cout << "  No he encontrado nada para \"" << consulta << "\". Prueba con otra parte del nombre.\n";
            consulta.clear();
            continue;
        }
        if (r.size() == 1) return r[0];
        cout << "  Hay " << r.size() << " coincidencias:\n";
        int mostrar = min<int>(r.size(), 30);
        for (int k = 0; k < mostrar; k++) {
            const Estadio& e = E[r[k]];
            cout << "   [" << k + 1 << "] " << e.nombre << " (" << e.ciudad << ", " << e.pais << ")"
                 << (e.equipos.empty() ? "" : "  -  " + e.equipos_raw) << "\n";
        }
        if ((int)r.size() > mostrar) cout << "   ... (" << r.size() - mostrar << " más, concreta la búsqueda)\n";
        cout << "  Número (o Enter para buscar de nuevo): ";
        string s; getline(cin, s);
        if (!s.empty()) {
            int n = atoi(s.c_str());
            if (n >= 1 && n <= mostrar) return r[n - 1];
        }
        consulta.clear();
    }
}

// ----------------------------------------------------------------------------
//  TSP
// ----------------------------------------------------------------------------
struct TSP {
    int n;
    vector<double> D;                 // matriz n*n
    vector<vector<int>> vecinos;      // K vecinos más cercanos de cada nodo
    vector<int> t, pos;               // tour y posición de cada nodo

    double d(int a, int b) const { return D[(size_t)a * n + b]; }
    int suc(int i) const { return t[(i + 1) % n]; }
    int pre(int i) const { return t[(i - 1 + n) % n]; }

    double longitud(const vector<int>& tour) const {
        double s = 0;
        for (int i = 0; i < n; i++) s += d(tour[i], tour[(i + 1) % n]);
        return s;
    }
    void reindexar() { for (int i = 0; i < n; i++) pos[t[i]] = i; }

    void construir(const vector<Estadio>& E, int K) {
        n = E.size();
        D.assign((size_t)n * n, 0);
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                D[(size_t)i * n + j] = D[(size_t)j * n + i] =
                    haversine(E[i].lat, E[i].lon, E[j].lat, E[j].lon);
        K = min(K, n - 1);
        vecinos.assign(n, {});
        for (int i = 0; i < n; i++) {
            vector<int> idx;
            for (int j = 0; j < n; j++) if (j != i) idx.push_back(j);
            partial_sort(idx.begin(), idx.begin() + K, idx.end(),
                         [&](int a, int b) { return d(i, a) < d(i, b); });
            vecinos[i].assign(idx.begin(), idx.begin() + K);
        }
        pos.assign(n, 0);
    }

    // --- Vecino más cercano ---
    vector<int> vecino_mas_cercano(int inicio) {
        vector<int> tour; vector<char> vis(n, 0);
        int cur = inicio; vis[cur] = 1; tour.push_back(cur);
        for (int k = 1; k < n; k++) {
            int best = -1; double bd = 1e18;
            for (int j = 0; j < n; j++)
                if (!vis[j] && d(cur, j) < bd) { bd = d(cur, j); best = j; }
            vis[best] = 1; tour.push_back(best); cur = best;
        }
        return tour;
    }

    // --- Invierte el camino circular de posiciones i..j (ambas incluidas) ---
    void invertir(int i, int j) {
        int len = ((j - i + n) % n) + 1;
        if (len * 2 > n) { int ni = (j + 1) % n, nj = (i - 1 + n) % n; i = ni; j = nj; len = n - len; }
        for (int k = 0; k < len / 2; k++) {
            int a = t[i], b = t[j];
            t[i] = b; pos[b] = i; t[j] = a; pos[a] = j;
            i = (i + 1) % n; j = (j - 1 + n) % n;
        }
    }

    // --- 2-opt con listas de vecinos ---
    bool mejora_2opt(int a) {
        int i = pos[a];
        // sentido hacia delante
        {
            int b = suc(i);
            double dab = d(a, b);
            for (int c : vecinos[a]) {
                double dac = d(a, c);
                if (dac >= dab) break;
                int j = pos[c], dd = suc(j);
                if (c == b || dd == a) continue;
                double delta = dac + d(b, dd) - dab - d(c, dd);
                if (delta < -1e-9) { invertir((i + 1) % n, j); return true; }
            }
        }
        // sentido hacia atrás
        {
            int b = pre(i);
            double dab = d(a, b);
            for (int c : vecinos[a]) {
                double dac = d(a, c);
                if (dac >= dab) break;
                int j = pos[c], dd = pre(j);
                if (c == b || dd == a) continue;
                double delta = dac + d(b, dd) - dab - d(c, dd);
                if (delta < -1e-9) { invertir(i, (j - 1 + n) % n); return true; }
            }
        }
        return false;
    }

    // --- Or-opt: mueve un segmento de 1..3 nodos a otro hueco (en ambos sentidos) ---
    bool mejora_oropt(int a) {
        for (int L = 1; L <= 3 && L < n - 3; L++) {
            // segmento que EMPIEZA en a (a = s0) y otro que TERMINA en a
            for (int modo = 0; modo < 2; modo++) {
                int i0 = modo == 0 ? pos[a] : (pos[a] - (L - 1) + n) % n;   // posición del primer nodo
                int s0 = t[i0], sL = t[(i0 + L - 1) % n];
                int p = t[(i0 - 1 + n) % n], nx = t[(i0 + L) % n];
                double quitar = d(p, s0) + d(sL, nx) - d(p, nx);
                if (quitar < 1e-9) continue;
                auto en_seg = [&](int v) {
                    int off = (pos[v] - i0 + n) % n;
                    return off < L;
                };
                for (int extremo = 0; extremo < 2; extremo++) {
                    int x = extremo == 0 ? s0 : sL;
                    for (int c : vecinos[x]) {
                        if (d(x, c) >= quitar) break;
                        if (en_seg(c)) continue;
                        // dos huecos posibles: (pre(c),c) y (c,suc(c))
                        for (int h = 0; h < 2; h++) {
                            int u = h == 0 ? pre(pos[c]) : c;
                            int v = h == 0 ? c : suc(pos[c]);
                            if (en_seg(u) || en_seg(v)) continue;
                            double base = d(u, v);
                            double c1 = d(u, s0) + d(sL, v) - base;   // u s0..sL v
                            double c2 = d(u, sL) + d(s0, v) - base;   // u sL..s0 v
                            bool inv = c2 < c1;
                            double coste = inv ? c2 : c1;
                            if (coste - quitar < -1e-9) {
                                aplicar_oropt(i0, L, u, inv);
                                return true;
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

    void aplicar_oropt(int i0, int L, int u, bool invertido) {
        vector<int> seg, resto;
        for (int k = 0; k < L; k++) seg.push_back(t[(i0 + k) % n]);
        for (int k = 0; k < n - L; k++) resto.push_back(t[(i0 + L + k) % n]);
        if (invertido) reverse(seg.begin(), seg.end());
        vector<int> nuevo; nuevo.reserve(n);
        for (int x : resto) {
            nuevo.push_back(x);
            if (x == u) nuevo.insert(nuevo.end(), seg.begin(), seg.end());
        }
        t.swap(nuevo);
        reindexar();
    }

    void busqueda_local() {
        bool mejora = true;
        while (mejora) {
            mejora = false;
            for (int a = 0; a < n; a++) {
                while (mejora_2opt(a)) mejora = true;
                if (mejora_oropt(a)) mejora = true;
            }
        }
    }

    // --- Perturbación local: intercambia dos tramos contiguos (double-bridge) ---
    void perturbar(mt19937& rng) {
        if (n < 8) return;
        int maxlen = min(50, (n - 2) / 3);
        int l1 = 1 + rng() % maxlen, l2 = 1 + rng() % maxlen;
        int i = rng() % (n - l1 - l2 - 1);
        // t = [0..i] + B[i+1+l1 .. i+l1+l2] + A[i+1 .. i+l1] + resto
        rotate(t.begin() + i + 1, t.begin() + i + 1 + l1, t.begin() + i + 1 + l1 + l2);
        reindexar();
    }

    // --- Iterated Local Search ---
    double optimizar(double segundos, uint32_t semilla, bool verbose) {
        mt19937 rng(semilla);
        reindexar();
        busqueda_local();
        double mejor = longitud(t);
        vector<int> mejor_t = t;
        if (verbose) cout << "  Tras 2-opt + Or-opt: " << fixed << setprecision(1) << mejor << " km\n";
        auto t0 = chrono::steady_clock::now();
        long iter = 0; double ultimo_print = 0;
        while (true) {
            double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
            if (el >= segundos) break;
            t = mejor_t; reindexar();
            perturbar(rng);
            busqueda_local();
            double L = longitud(t);
            if (L < mejor - 1e-9) { mejor = L; mejor_t = t; }
            iter++;
            if (verbose && el - ultimo_print >= 5) {
                ultimo_print = el;
                cout << "  [" << setw(4) << (int)el << " s] iteraciones: " << iter
                     << "  mejor: " << mejor << " km\n";
            }
        }
        t = mejor_t; reindexar();
        if (verbose) cout << "  Iteraciones totales: " << iter << "\n";
        return mejor;
    }
};

// ----------------------------------------------------------------------------
//  main
// ----------------------------------------------------------------------------
int main(int argc, char** argv) {
    if (argc < 2) {
        cerr << "Uso: " << argv[0] << " estadios.csv [--tiempo S] [--semilla N] "
             << "[--excluir \"Pais1,Pais2\"] [--inicio \"texto\"] [--salida ruta.csv]\n";
        return 1;
    }
    string fichero = argv[1], excluir, inicio_txt, salida = "ruta.csv";
    double tiempo = 20; uint32_t semilla = 1;
    bool listado = true;
    for (int i = 2; i < argc; i++) {
        string o = argv[i];
        if (o == "--sin-listado") { listado = false; continue; }
        if (i + 1 >= argc) { cerr << "Falta el valor de " << o << "\n"; return 1; }
        string v = argv[++i];
        if (o == "--tiempo") tiempo = stod(v);
        else if (o == "--semilla") semilla = stoul(v);
        else if (o == "--excluir") excluir = v;
        else if (o == "--inicio") inicio_txt = v;
        else if (o == "--salida") salida = v;
        else { cerr << "Opción desconocida: " << o << "\n"; return 1; }
    }

    vector<Estadio> todos = leer_csv(fichero);
    // filtro de países
    vector<string> paises_excl;
    { stringstream ss(excluir); string p; while (getline(ss, p, ',')) paises_excl.push_back(normalizar(p)); }
    vector<Estadio> E;
    for (auto& e : todos) {
        bool fuera = false;
        for (auto& p : paises_excl) if (normalizar(e.pais) == p) fuera = true;
        if (!fuera) E.push_back(e);
    }
    cout << "Estadios leídos: " << todos.size() << "  |  en el recorrido: " << E.size() << "\n";
    if (E.size() < 4) { cerr << "Muy pocos estadios.\n"; return 1; }

    int inicio = elegir_inicio(E, inicio_txt);
    cout << "\nSalida y llegada: " << E[inicio].nombre << " (" << E[inicio].ciudad << ", "
         << E[inicio].pais << ")\n";

    TSP tsp;
    tsp.construir(E, 10);

    cout << "\n1) Vecino más cercano...\n";
    tsp.t = tsp.vecino_mas_cercano(inicio);
    double l_nn = tsp.longitud(tsp.t);
    cout << "  Longitud: " << fixed << setprecision(1) << l_nn << " km\n";

    cout << "\n2) Mejora (2-opt + Or-opt + búsqueda local iterada, " << tiempo << " s)...\n";
    double l_fin = tsp.optimizar(tiempo, semilla, true);

    // rotar para empezar en el estadio elegido
    int p0 = tsp.pos[inicio];
    rotate(tsp.t.begin(), tsp.t.begin() + p0, tsp.t.end());
    tsp.reindexar();

    // --- Listado de estadios en orden de visita ---
    if (listado) {
        cout << "\n=== ORDEN DE VISITA (" << tsp.n << " estadios) ===\n" << fixed << setprecision(1);
        double acum_l = 0;
        for (int k = 0; k <= tsp.n; k++) {
            int a = tsp.t[k % tsp.n];
            double tramo = k == 0 ? 0 : tsp.d(tsp.t[k - 1], a);
            acum_l += tramo;
            const Estadio& e = E[a];
            cout << setw(4) << k + 1 << ". " << e.nombre << " (" << e.ciudad << ", " << e.pais << ")";
            if (k == 0) cout << "  [SALIDA]";
            else cout << "  +" << tramo << " km  (acum. " << acum_l << " km)";
            if (k == tsp.n) cout << "  [LLEGADA: vuelta al inicio]";
            cout << "\n";
        }
    }

    cout << "\n=== RESULTADO ===\n"
         << "Vecino más cercano : " << l_nn << " km\n"
         << "Ruta optimizada    : " << l_fin << " km  (" << setprecision(1)
         << 100.0 * (l_nn - l_fin) / l_nn << " % menos)\n";

    ofstream out(salida);
    out << "orden;estadio;ciudad;pais;lat;lon;km_tramo;km_acumulado\n";
    out << fixed << setprecision(6);
    double acum = 0;
    for (int k = 0; k <= tsp.n; k++) {
        int a = tsp.t[k % tsp.n];
        double tramo = k == 0 ? 0 : tsp.d(tsp.t[k - 1], a);
        acum += tramo;
        const Estadio& e = E[a];
        out << k << ';' << e.nombre << ';' << e.ciudad << ';' << e.pais << ';' << e.lat << ';' << e.lon
            << ';' << setprecision(2) << tramo << ';' << acum << setprecision(6) << '\n';
    }
    cout << "Ruta guardada en " << salida << " (" << tsp.n + 1 << " filas, la última vuelve al inicio)\n";

    // tramos más largos (suelen ser los saltos a islas / países lejanos)
    vector<pair<double, int>> tr;
    for (int k = 0; k < tsp.n; k++) tr.push_back({tsp.d(tsp.t[k], tsp.t[(k + 1) % tsp.n]), k});
    sort(tr.rbegin(), tr.rend());
    cout << "\nTramos más largos:\n";
    for (int k = 0; k < 5; k++) {
        int i = tr[k].second;
        cout << "  " << setw(7) << setprecision(1) << tr[k].first << " km   "
             << E[tsp.t[i]].nombre << " (" << E[tsp.t[i]].pais << ")  ->  "
             << E[tsp.t[(i + 1) % tsp.n]].nombre << " (" << E[tsp.t[(i + 1) % tsp.n]].pais << ")\n";
    }
    return 0;
}
