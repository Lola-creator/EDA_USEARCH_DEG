#include "deg.hpp"
#include "comun.hpp"

#include <iostream>
#include <chrono>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <stdexcept>

using namespace std;
using namespace std::chrono;


#define ARCHIVO      "sift-128-euclidean.hdf5"
#define N_DATOS      10000
#define N_CONSULTAS  1000

#define K_CONSULTA      200      
#define EPS_CONSULTA    0.1f     


double evaluar(Grafo& g, vector<vector<float>>& test, vector<vector<float>>& gt_d,
               int recall_k, int k, float eps, ofstream& csv, size_t N,
               double tiempo_construccion)
{
    size_t NQ = test.size();
    g.n_dist = 0;
    long long hits = 0;
    vector<vector<Pair>> res(NQ);

    auto t = steady_clock::now();
    for (size_t i = 0; i < NQ; i++)
        res[i] = g.buscar(test[i], k, eps);
    double seg = duration<double>(steady_clock::now() - t).count();

    for (size_t i = 0; i < NQ; i++)
    {
   
        float umbral = gt_d[i][recall_k - 1] * 1.001f + 1e-6f;
        for (int r = 0; r < recall_k && r < (int)res[i].size(); r++)
        {
            float dq = res[i][r].distancia * res[i][r].distancia;
            if (dq <= umbral) hits++;
        }
    }

    double recall = hits / double(NQ * recall_k);
    double qps = NQ / seg;
    double dist = (double)g.n_dist / NQ;
    double ms = seg * 1000.0 / NQ;          

    cout<< "k="<<k<< "eps=" << eps<<"recall=" <<recall<<"qps=" <<qps<< "dist=" << dist<< "ms=" <<ms<<endl;

    csv<<N<< "," <<tiempo_construccion
    << ","<< recall_k<< "," << k << "," <<eps<< ","<<recall<< ","<<qps<< ","<<dist << "," <<ms<<endl;
    return recall;
}

void medir_recall(Grafo& g, Dataset& d, size_t N, int dim, double factor_opt,
                  double tiempo_construccion)
{
    size_t NQ = d.test.size();

    vector<int> recalls;
    for (int r : {10, 20, 100, 1000})
        if (r <= (int)N) recalls.push_back(r);
    int kmax = recalls.back();

    cout<<"Calculando vecinos verdaderos hasta K=" <<kmax<<"..."<<endl;

    vector<vector<int>> gt(NQ);
    vector<vector<float>> gt_d(NQ); 
    auto t_ground = steady_clock::now();

    #pragma omp parallel for schedule(dynamic)  
    for (long long i = 0; i < (long long)NQ; i++)
    {
        vector<pair<float, int>> dist(N);
        for (size_t j = 0; j < N; j++)
            dist[j] = { l2(d.test[i], d.train[j], dim), (int)j };

        partial_sort(dist.begin(), dist.begin() + kmax, dist.end());

        gt[i].resize(kmax);
        gt_d[i].resize(kmax);
        for (int k = 0; k < kmax; k++)
        {
            gt[i][k] = dist[k].second;
            gt_d[i][k] = dist[k].first;
        }
    }

    cout <<"Ground Truth calculado en "
<<duration<double>(steady_clock::now()-t_ground).count()<<" segundos"<<endl;

    string nombre = nombre_dataset(ARCHIVO);
    string nombre_csv = "deg_" + nombre + "_" + to_string(N) + "_opt" + to_string((int)factor_opt) + ".csv";
    ofstream csv(nombre_csv);
    if (!csv.is_open())
    {
        cout << "No se pudo crear el CSV\n";
        return;
    }

    csv << "n,build_s,recall_k,k,eps,recall,qps,dist,ms\n";

    cout << "RESULT DEG\n";

    cout << fixed << setprecision(4);

    float epss[] = {0.0f, 0.01f, 0.02f, 0.05f, 0.08f, 0.1f, 0.15f, 0.2f, 0.3f};

    for (int recall_k : recalls)
    {
        cout << "\nRecall@" << recall_k << "\n";
        cout << "-- barrido eps (k = " << recall_k << ")\n";
        for (float eps : epss)
            if (evaluar(g, d.test, gt_d, recall_k, recall_k, eps, csv, N, tiempo_construccion) >= 0.9999) break;

        cout << "-- barrido k (eps = 0), equivale a ef en HNSW\n";
        for (int k : {10, 15, 20, 30, 40, 50, 75, 100, 150, 200, 300, 500, 800, 1200})
        {
            if (k <= recall_k || k > (int)N) continue;
            if (evaluar(g, d.test, gt_d, recall_k, k, 0.0f, csv, N, tiempo_construccion) >= 0.9999) break;
        }
        g.n_dist = 0;
        auto t_prom = steady_clock::now();
        for (size_t i = 0; i < NQ; i++)
            g.buscar(d.test[i], recall_k, 0.0f);
        double ms_prom = duration<double>(steady_clock::now() - t_prom).count() * 1000.0 / NQ;
        cout << "TIEMPO PROMEDIO DE BUSQUEDA (k=" << recall_k << ", eps=0): " << ms_prom << " ms\n";
    }
    cout.unsetf(ios::fixed);
    cout << setprecision(6);
    cout << "CSV generado: " << nombre_csv << "\n";
}
void consultas(Grafo& g, Dataset& d, int dim, size_t N)
{
    string archivo_txt = "resultados_deg_" + nombre_dataset(ARCHIVO) + "_" + to_string(N) + ".txt";
    mt19937 gen(12345);

    int k_vecinos = K_VECINOS;
    cout << "num:  " << K_VECINOS << "): ";
    string linea;
    if (!getline(cin, linea)) 
        return;
    if (!linea.empty()) 
        k_vecinos = atoi(linea.c_str());

    if (k_vecinos <= 0) 
        k_vecinos = K_VECINOS;

    if (k_vecinos > N) 
        k_vecinos = N;


    int k_busqueda = max(K_CONSULTA, 2 * k_vecinos);
    if (k_busqueda > N) 
        k_busqueda = N;

    vector<float> q;
    string descripcion;
    while (leer_punto(d, dim, q, descripcion,gen))
    {
        g.n_dist = 0;
        auto t = steady_clock::now();
        vector<Pair> res = g.buscar(q, k_busqueda, EPS_CONSULTA);
        double us = duration<double, micro>(steady_clock::now()-t).count();

        vector<int> indices;
        vector<float> distancias;
        for (int r = 0; r < k_vecinos && r < res.size(); r++)
        {
            indices.push_back(res[r].indice);
            distancias.push_back(res[r].distancia);
        }
        reportar("DEG", archivo_txt, d, dim, q,descripcion,indices,distancias,
    us,g.n_dist, k_vecinos);
    }
}

int main(int argc, char** argv)
{

        size_t N_SOLICITADOS = N_DATOS;
        if (argc > 1)
            N_SOLICITADOS = stoull(argv[1]);

        srand(42);

        Dataset d = cargar_hdf5(ARCHIVO, N_SOLICITADOS, N_CONSULTAS);

        size_t N = d.train.size();
        size_t NQ = d.test.size();
        int dim = d.dim;

        if (N == 0 || NQ == 0 || dim <= 0)
            throw runtime_error("Dataset vacio o dimension invalida");

        cout<<"Archivo: " << ARCHIVO <<endl;
        cout<<"Train leidos: " << N << " de " << d.train_total <<endl;
    cout<<"Consultas: " << NQ <<endl;
            cout<<"Dimension: " << dim <<endl;

        for (const auto& v : d.test)
        {
            if (v.size() != dim)
                throw runtime_error("Dimension incorrecta en test");
        }
            
        Grafo g;

        double factor_opt = 10;

        string archivo_grafo = "grafo_deg_" + nombre_dataset(ARCHIVO)+"_" + to_string(N)
                + "_opt"+to_string(factor_opt) + ".bin";
        bool reconstruir = false;
        if (argc > 2 && string(argv[2]) == "nuevo")
            reconstruir = true;

        double tiempo_construccion = 0;
        bool cargado = false;

        if (!reconstruir && existe_archivo(archivo_grafo))
        {
            cout<<"Cargando grafo de "<<archivo_grafo<<"..."<<endl;
            auto t_carga = steady_clock::now();
            if (g.cargar(archivo_grafo, tiempo_construccion) && g.get_num_nodos() == N)
            {
                cargado = true;
                cout << "Grafo cargado en "
            << duration<double>(steady_clock::now() - t_carga).count() << " s"<<endl;
              cout<<"TIEMPO DE CONSTRUCCION DEL GRAFO (cuando se construyo): "
        <<tiempo_construccion<<endl;
            cout<<"Numero de nodos: "<< g.get_num_nodos()<<endl;
            }
            else
            {
                cout<<"El archivo no es valido o no coincide con N; se construye de nuevo"<<endl;
            }
        }

        if (!cargado)
        {
            int T = Grafo::cuantas_opt(N);
            cout << "Factor de optimizacion: " << factor_opt <<endl;
            size_t bloques = (N + OPT_CADA - 1) / OPT_CADA;

        cout<<"Optimizaciones previstas: " <<T<<endl;

            auto t0 = steady_clock::now();
            double seg_opt = 0;                 
            int realizadas = 0;

            for (int i = 0; i < N; i++)
            {
                g.insertar(d.train[i]);

                if ((i + 1) % OPT_CADA == 0 || i + 1 == N)
                {
                    size_t bloque_actual = (i + 1 + OPT_CADA - 1) / OPT_CADA;
                    int objetivo = (long long)T * bloque_actual / bloques;
                    int cantidad = objetivo - realizadas;
                    if (cantidad > 0)
                    {
                        auto t_o = steady_clock::now();
                        g.optimizarLote(cantidad);
                        seg_opt += duration<double>(steady_clock::now() - t_o).count();
                        realizadas += cantidad;
                    }
                }

                if ((i + 1) % 100000 == 0)
                    cout<< "  insertados " << (i+1)<<" ("
                << duration<double>(steady_clock::now()-t0).count() << " s)"<<endl;
            }

            if (OPT_FINAL)
                g.optimizarLote(T / 2);

            g.calcular_entrada();                
            g.compactar();                      

            tiempo_construccion =
                duration<double>(steady_clock::now() - t0).count();

            cout << "Construccion + optimizacion: " << tiempo_construccion << " segundos"
                 << "  (insercion " << tiempo_construccion - seg_opt
                 << " s, optimizacion " << seg_opt << " s)\n";
            cout << "TIEMPO DE CONSTRUCCION DEL GRAFO: " << tiempo_construccion << " s\n";   

            cout << " ERIFICACION\n";

            g.verificar();
            cout << "Numero de nodos: " << g.get_num_nodos() << "\n";
            if (g.conexo())
                cout << "Conexo: SI\n";
            else
                cout << "Conexo: NO\n";
            cout << "Peso promedio de aristas: " << g.peso_promedio() << "\n";

            if (g.guardar(archivo_grafo, tiempo_construccion))
                cout << "Grafo guardado en " << archivo_grafo << "\n";
            else
                cout << "No se pudo guardar el grafo\n";
        }

        while (true)
        {
            cout << "\n1) medir recall (genera CSV)\n2) buscar un punto (" << K_VECINOS << " vecinos)\n"
                 << "3) generar TXT con todos los puntos (train y test)\n4) salir\nOpcion: ";
            string op;
            if (!getline(cin, op)) break;
            if (op == "1")
                medir_recall(g, d, N, dim, factor_opt, tiempo_construccion);
            else if (op == "2")
                consultas(g, d, dim, N);
            else if (op == "3")
                generar_txt_puntos(d, "puntos_" + nombre_dataset(ARCHIVO) + "_" + to_string(N) + ".txt");
            else if (op == "4")
                break;
        }

        cout << "FIN"<<endl;
        cout << "Nodos DEG: " << g.get_num_nodos() << "\n";

        return 0;


}