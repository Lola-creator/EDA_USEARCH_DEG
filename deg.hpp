#pragma once
#include <cstdlib>
#include <random>
#include "hnswlib/hnswlib/hnswlib.h"
#include <numeric>
#include <iostream>
#include <algorithm>
#include <vector>
#include <queue>
#include <cfloat>
#include <climits>
#include <cassert>
#include <cmath>
#include <string>
#include <stdexcept>
#include <fstream>

//#include <>
//#define DIMENSION 2
#define GRADO 30 
#define LIMITE_RANGE 60 
#define EPS 0.2f
#define MAX_SWAP 5           
#define OPT_CADA 50          
#define OPT_FINAL 0
#define OPT_NUEVOS 0 
#define K_OPT 30             // mejorAR
#define EPS_OPT 0.001f       // mejorarAR
#define NUMPI 64
#define FACTOR_OPT 10        

//ESP del paper

using namespace std;
struct Temporal 
{ 
    bool agregada; 
    int ind1; 
    int ind2; 
};

struct Pair
{
    int indice;
    float distancia;
  
    bool operator<(const Pair& o) const { return distancia < o.distancia; }
    bool operator>(const Pair& o) const { return distancia > o.distancia; }
};
class Vertice
{
    public:
        vector<float> dato;
        vector<Pair> vecino;

};

class Grafo
{
    private:

        int num;
        vector<Vertice> todo;
        vector<int> now; 
        int entrada = 0;    
        mt19937 gen{42};
        int iter = 0;

        hnswlib::L2Space* esp = nullptr;
        hnswlib::DISTFUNC<float> fdist = nullptr;
        void* fparam = nullptr;

        int dim = 0;
        vector<int> pivotes;          


    public:
        int get_num_nodos()
        {return num;}
        Vertice get_vertice(int & i)
        {
            return todo[i];
        }
        Grafo( )
        { num = 0; }
        long long n_dist = 0;
        double media();
        void insertar(vector<float> & in_dato);
        vector<Pair> buscar(vector<float> &datqu, int k, float eps);
        void dynamicMeAr();
        void mejorarVe(int &);
        int numopt(int &);
        void opSet(int n_opt = -1, int estrategia = 0);
        void cen();   
        bool guardar(string& archivo, double &tim);
        bool cargar(string& archivo, double& tim);
    private:
        void insertarA(int &, int &);
        void busquedaR(vector<float> &datqu, vector<Pair> &final, vector<int >& seeds_begin,
                     int k = LIMITE_RANGE, float eps = EPS);
        float distancia(const vector<float>& , const vector<float>& );
        bool revMRNG( int &in_2, float& dentre, vector<Pair>& vecinos);
        float dis_ono(int& ind, int& ); 
        bool existec(int &ind, int &veci);
        void balanceo(int& indice, vector<int>& seeds);//extender el grafo pero para mi balanceo
        void quitarAr(int inde1, int inde2);
        bool mejorarAr(int v1, int v2);

};

double Grafo::media()
{
    double suma = 0; 
    double cantidad = 0;//sino perdida
    for (Vertice& t : todo)
    {
        for (Pair& po : t.vecino)
        { 
            
            suma += po.distancia; 
            cantidad++; 
        }
    }  
    if (cantidad == 0)
        return 0;
    return (suma /cantidad);
}

void Grafo::cen()
{
    if (todo.empty()) //nada
        return;

    int daimen = todo[0].dato.size();
    vector<double> c(daimen, 0.0);

    for (Vertice& v : todo)
    {
        for (int i = 0;i<daimen;i++) 
        {
            c[i] += v.dato[i];

        }
            
    }
        

    vector<float> cf(daimen);
    for (int i = 0; i<daimen;i++) 
        cf[i] = (float)(c[i] / todo.size());


    float best = FLT_MAX;
    for (int i = 0; i < todo.size(); i++)
    {
        float d = distancia(todo[i].dato, cf);
        if (d < best) 
        { 
            best = d; 
            
            entrada = i;
        }
    }
    dim = daimen;
    pivotes.clear();
    pivotes.push_back(entrada);
    for (int p = 0; p<NUMPI && p< todo.size(); p++)
    {
        pivotes.push_back((int)(((long long)p * todo.size()) / NUMPI));
    }
        
}

void fue(string m)
{
    throw runtime_error("verificar(): " + m);
}

vector<Pair> Grafo::buscar(vector<float> &datqu, int kconsulta, float eps)
{
    vector<Pair> final;
    vector<int >seeds = {entrada};  
    if (!pivotes.empty())
        seeds = pivotes;
    busquedaR(datqu, final, seeds, kconsulta, eps);
    return final;
}


bool Grafo::guardar(string& archivo, double& tim)
{
    ofstream f(archivo, ios::binary);
    if (!f.is_open()) 
    {
        return false;
    }
        
    if (!todo.empty())
        dim = todo[0].dato.size();
    int grado = GRADO;
    int npiv = pivotes.size();

    f.write((char*)&num, sizeof(int));
    f.write((char*)&dim, sizeof(int));
    //
    
    f.write((char*)&grado, sizeof(int));
    f.write((char*)&entrada, sizeof(int));
    f.write((char*)&npiv, sizeof(int));
    f.write((char*)&tim, sizeof(double));
    f.write((char*)pivotes.data(), pivotes.size() * sizeof(int));

    for (int i = 0; i < num; i++)
    {
        f.write((char*)todo[i].dato.data(), dim * sizeof(float));
        int nv = todo[i].vecino.size();
        f.write((char*)&nv, sizeof(int));

        for (Pair& p :todo[i].vecino)
        {
            f.write((char*)&p.indice, sizeof(int));
            f.write((char*)&p.distancia, sizeof(float));
        }
    }
    return f.good();
}

bool Grafo::cargar(string& archivo, double& tim)
{
    ifstream f(archivo, ios::binary);
    if (!f.is_open()) 
        return false;

    int grado = 0;
    int npiv = 0;

    f.read((char*)&num, sizeof(int));
    f.read((char*)&dim, sizeof(int));
    f.read((char*)&grado, sizeof(int));
    f.read((char*)&entrada, sizeof(int));
    f.read((char*)&npiv, sizeof(int));
    f.read((char*)&tim, sizeof(double));


    if (grado != GRADO || num < 0 || dim <= 0) 
        return false;

    pivotes.resize(npiv);
    f.read((char*)pivotes.data(), pivotes.size() * sizeof(int));

    todo.assign(num, Vertice());
    for (int i = 0; i < num; i++)
    {
        todo[i].dato.resize(dim);
        f.read((char*)todo[i].dato.data(), dim * sizeof(float));
        int nv = 0;

        f.read((char*)&nv, sizeof(int));
        if (nv < 0 || nv > GRADO + 2) 
            return false;
        todo[i].vecino.resize(nv);  
        for (int j = 0; j < nv; j++)
        {
            f.read((char*)&todo[i].vecino[j].indice, sizeof(int));
            f.read((char*)&todo[i].vecino[j].distancia, sizeof(float));
        }
    }
    if (!f.good())
         return false;

    if (!esp)
    {
        esp = new hnswlib::L2Space(dim);
        fdist = esp->get_dist_func();
        fparam = esp->get_dist_func_param();
    }
    now.assign(num, 0);
    iter = 0;
    return true;
}

void Grafo::insertarA(int& indice1, int& indice2 )
{
    float peso = distancia(todo[indice1].dato,  todo[indice2].dato);
    todo[indice1].vecino.push_back({indice2, peso});
    todo[indice2].vecino.push_back({indice1, peso});
}

void Grafo::insertar(vector<float> & in_dato)
{
    Vertice insertar;
    insertar.dato = in_dato;
    todo.push_back(insertar);
    int indice = todo.size() -1;


    if(GRADO+1>=todo.size() )
    {
        for(int indi = 0;indi<indice ;indi++)
        {
            insertarA(indi, indice);
            
        }

    }
    else
    {
        vector<int> semi = {0};      
        balanceo(indice, semi);
    }
    num++;
}

float Grafo::distancia(const vector<float>& uno, const vector<float>& dos)
{
    n_dist++;
    if (!esp)
    {
        esp = new hnswlib::L2Space(uno.size());
        fdist = esp->get_dist_func();
        fparam = esp->get_dist_func_param();
    }
    return sqrt(fdist(uno.data(), dos.data(), fparam));
}

void Grafo::busquedaR(vector<float> &datqu, vector<Pair> &final,
                      vector<int>& seeds_begin, int k, float eps)
{
    priority_queue<Pair> final_re;//max hea[p] vammmoooo
    priority_queue<Pair, vector<Pair>, greater<Pair>> csemillas;

    if (now.size() < todo.size()) 
    {   
        now.resize(todo.size(), 0); }
    iter++;

    for (int i : seeds_begin)
    {
        if (now[i] != iter)
        {
            now[i] = iter;
            float temp = distancia(todo[i].dato, datqu);
            csemillas.push({i, temp});
            final_re.push({i, temp});
            if (final_re.size() > k) 
            { 
                final_re.pop();
            }
        }
    }
  

    float di_lejana = FLT_MAX;
    if(final_re.size() >= k)
    {
        di_lejana = final_re.top().distancia;
    }
    int a = 0;
    while (!csemillas.empty())//mas cercano a da
    {
        Pair temp = csemillas.top();
        csemillas.pop();
        if (temp.distancia > di_lejana*(1 + eps)) 
            break;

        for (Pair& veci : todo[temp.indice].vecino)
        {
            int ind = veci.indice;
            if (now[ind] == iter) //avoid visitados sino circulo
                continue;

            now[ind] = iter;
            float dis = distancia(todo[ind].dato, datqu);
            if (dis <= di_lejana * (1 + eps))
            {
            csemillas.push({ind, dis});
            if (dis <= di_lejana)
            {
                final_re.push({ind, dis});
            
                if (final_re.size() > k) 
                {
                     final_re.pop();
                } 
                if (final_re.size() >= k) 
                {
                    di_lejana = final_re.top().distancia;    }    
            }
            
        
        
        
        }
        }
    }
    while (!final_re.empty()) 
    { 
        final.push_back(final_re.top()); 
        final_re.pop(); 
    }
    reverse(final.begin(), final.end());
}

bool Grafo::revMRNG(int &in_2, float& dentre,
                    vector<Pair>& vecinos)
{
    for (Pair& temp : vecinos)
    {
        int in_3 = temp.indice;

        if (!existec(in_2, in_3))//porque no puede tenerlo como vecinos??
            continue;

        if (dentre > max(temp.distancia, dis_ono(in_2, in_3)))
            return false;
    }

    return true;
}

float Grafo::dis_ono(int& ind, int& ind2) 
{
    for (Pair& temp : todo[ind].vecino)
    {
        if (temp.indice == ind2) 
            return temp.distancia;            
    }
    return FLT_MAX;
    
}

bool Grafo::existec(int &ind, int &veci)
{
    for (Pair & temp : todo[ind].vecino) 
    {
        if (temp.indice == veci) 
        return true;
    }
    
    return false;
}
//son lo mismo jaajaja
bool ya_esta(int x, vector<Pair> &vecinos) {
    for (Pair e : vecinos)
        if (e.indice == x) 
        {
            return true;
        }
    return false;
}
bool exister(vector<int> & temp, int &xa)
{
    for(int t : temp)
    {
        if(t == xa)
        {
            return true;
        }
    }
    return false;
}


void Grafo::balanceo(int& indice, vector<int>& seeds)
{
    vector<Pair> vecinos;
    // no va pero si va poer no

    vector<int> final;

    int k_busqueda = LIMITE_RANGE;
    while (true)
    {
        final.clear();//limpiar final sino se repite
        vector<Pair> mascerca;
        busquedaR(todo[indice].dato, mascerca, seeds, k_busqueda, EPS);

        for (Pair& f : mascerca)
        {
            final.push_back(f.indice);
        } 

        bool sinrng = false;

        while (vecinos.size() < GRADO)
        {
            int contar = vecinos.size();
            for (int i = 0; i < mascerca.size() && vecinos.size() < GRADO; i++)
            {
                int ind_buq = mascerca[i].indice;
                if (ya_esta(ind_buq, vecinos)) 
                {    continue;   }
                if (!(sinrng || revMRNG(ind_buq, mascerca[i].distancia, vecinos))) 
                    continue;

                int lejano = -1;//porque hallamos la distancia mas lejana???? el vecino mas lejano?
                float dlejos = -1;
                for (Pair& temp : todo[ind_buq].vecino)
                {
                    if (!ya_esta(temp.indice, vecinos) && temp.distancia > dlejos)
                    {
                        dlejos = temp.distancia;
                        lejano = temp.indice;
                    }
                }    
                if (lejano == -1) //tonces no arista entonces fue
                    continue;

                quitarAr(ind_buq, lejano);
                vecinos.push_back({ind_buq, mascerca[i].distancia});
                vecinos.push_back({lejano, distancia(todo[indice].dato, todo[lejano].dato)});
            }
            
            if (sinrng && vecinos.size() == contar) 
                break;
            
            sinrng = true;
        }
        if (vecinos.size() == GRADO) 
        {   
            break;   
        }


        k_busqueda = k_busqueda* 2;
        if (k_busqueda > todo.size()) 
        { break; }
    }

    for (Pair& e : vecinos) 
    {   
        insertarA(indice, e.indice); 
    }


    if (OPT_NUEVOS)//hacer mejoras always
    {
        for (Pair& ve : vecinos)
        {                                   //si lo quito no pasa nada?? 
            if (!exister(final, ve.indice) && existec(indice, ve.indice))
            {
                mejorarAr(indice, ve.indice);
            } 
        }
            
    }
        
}

void Grafo::quitarAr(int inde1, int inde2)
{
    vector<Pair>& lista_a = todo[inde1].vecino;
    for (int i = 0; i < lista_a.size(); i++)
        if (lista_a[i].indice == inde2)
        {
            lista_a[i] = lista_a.back();   
            lista_a.pop_back();           
            break;
        }

    vector<Pair>& lista_b = todo[inde2].vecino;
    for (int i = 0; i < lista_b.size(); i++)
        if (lista_b[i].indice == inde1)
        {
            lista_b[i] = lista_b.back();
            lista_b.pop_back();
            break;
        }
}



bool Grafo::mejorarAr(int in_ind1, int in_ind2)
{
    vector<Temporal> cambioste;             //temporal muy muy muy mu  necesario
    float sin_arista = dis_ono(in_ind1, in_ind2);


    quitarAr(in_ind1, in_ind2);
    cambioste.push_back({false, in_ind1, in_ind2});
    int inicio = in_ind1;
    int extre = in_ind2;

    while (cambioste.size() < MAX_SWAP)
    {

        float temp = sin_arista;
        vector<Pair> mascercanos;
        vector<int> sem = {inicio, extre};//porque aqui si y no cuando insertamos???
        busquedaR(todo[in_ind2].dato, mascercanos , sem, K_OPT, EPS_OPT);   

        int possi_1 = inicio;
        int possi_2 = extre;
        for (Pair& m : mascercanos)
        {
            int indt = m.indice;
            if (indt == in_ind1 ||indt == in_ind2 ||  existec(in_ind2, indt)) 
            {
                continue;
            }
                
            for (Pair& pn : todo[indt].vecino)
            {
                int n = pn.indice;
                if (n == in_ind2) //en teoria y alo filtre pero por sii acaso noma
                    continue;
                
                float supmejora = sin_arista - m.distancia + pn.distancia;
                
                if (temp < supmejora) 
                {   
                    temp = supmejora; 
                    possi_1 = indt; 
                    possi_2 = n; 
                }
            }
        }
        if (temp == sin_arista) 
            break;  

        inicio = possi_1; 
        extre = possi_2; 
        sin_arista = temp;

        insertarA(in_ind2, inicio);  
        cambioste.push_back({true,  in_ind2, inicio});
        quitarAr(inicio, extre);   
        cambioste.push_back({false, inicio, extre});

        if (in_ind1 == extre)//cerrando
        {
            float maxi = 0; 
            
            int v5 = -1;
            int v6 = -1;
            vector<Pair> cercanos;
            vector<int> sem2 = {in_ind2, inicio};
            busquedaR(todo[in_ind1].dato, cercanos, sem2, K_OPT, EPS_OPT);   
            for (Pair& recorrer : cercanos)
            {
                int cerin = recorrer.indice;
                if (cerin == in_ind1 || existec(in_ind1, cerin)) 
                    { continue;}
                for (Pair& veve : todo[cerin].vecino)
                {
                    int vevein = veve.indice;
                    if (vevein == in_ind1 || existec(in_ind1, vevein)) 
                        continue;   
                    float supmejora = sin_arista + veve.distancia - recorrer.distancia
                               - distancia(todo[vevein].dato, todo[in_ind1].dato);
                    if (maxi < supmejora) 
                    {   maxi = supmejora; 
                        v5 = cerin; 
                        v6 = vevein; 
                    }
                }
            }
            if (maxi > 0)
            {
                insertarA(in_ind1, v5);
                insertarA(in_ind1, v6);
                quitarAr(v5, v6);
                return true;
            }
        }
        else if (!existec(in_ind1, extre) && 
        ((sin_arista - distancia(todo[in_ind1].dato, todo[extre].dato))) > 0)
        {
            vector<Pair> final1, final2;

            vector<int> semte = {in_ind2, inicio};
            busquedaR(todo[in_ind1].dato, final1, semte, K_OPT, EPS_OPT);   
            busquedaR(todo[extre].dato, final2, semte, K_OPT, EPS_OPT);   

            if (ya_esta(in_ind1, final1) || ya_esta(extre, final2))
            {
                insertarA(in_ind1, extre);
                return true;
            }
        }

        int v = extre; 
        extre = inicio; 
        inicio = in_ind2; 
        in_ind2 = v;
    }

    for (int i = cambioste.size() - 1; i >= 0; i--)
    {
        if (cambioste[i].agregada) 
        {
            quitarAr(cambioste[i].ind1, cambioste[i].ind2);
        }
        else  
        {
            insertarA(cambioste[i].ind1, cambioste[i].ind2);
        }             
    }
    return false;
}

void Grafo::dynamicMeAr()
{
    if (todo.size() <= GRADO + 1)
        return;
    int val = (gen() % todo.size());
    mejorarVe(val);
}

void Grafo::mejorarVe(int & indice)
{
    if (todo.size() <= GRADO + 1)
        return;

    vector<int> N;                                
    for (Pair& p : todo[indice].vecino) 
    {   N.push_back(p.indice);}

    for (int v2 : N)
    {
        if (!existec(indice, v2)) 
                continue;
        float dentre = dis_ono(indice, v2);
        if (!revMRNG(v2, dentre, todo[indice].vecino))  //correcion noma
        {
            mejorarAr(indice, v2);
        }
    }

    int v2 = -1; float mx = -1;                   
    for (Pair& p : todo[indice].vecino)
    {
        if (p.distancia > mx) 
        { 
            mx = p.distancia; 
            v2 = p.indice; 
        }
    }
        
    if (v2 != -1) 
    {
        mejorarAr(indice, v2);
    }
}

int Grafo::numopt(int & tam)
{
    double n = 25.6 * pow((double)tam, 0.55);
    if (n > (double)tam)
    {
            n = (double)tam;
    }
        
    return (int)(n * FACTOR_OPT);
}

void Grafo::opSet(int cantidad,   int estrategia)
{
    int tam = todo.size();
    if (tam <= GRADO + 1 ||cantidad <= 0) 
        return;

    if (estrategia==0)
    {
        for (int k= 0; k<cantidad; k++)  
        {
            int valor = gen() % tam;

            mejorarVe(valor);
        }
        return;
    }

    cantidad = min(cantidad, tam);



    vector<Pair> pormejorar;
    pormejorar.reserve(tam);

    for (int i=0; i<tam;i++)
    {
        float suma =0;
        for (Pair& veci :todo[i].vecino) 
        {
        suma += veci.distancia;
        }
            pormejorar.push_back({i, suma});
    }

    sort(pormejorar.begin(), pormejorar.end(), greater<Pair>());//no es distancia literal o

    for (int k = 0; k < cantidad; k++)
    {
        mejorarVe(pormejorar[k].indice);
    }
}


/*

queda, entonces empecemos a meterlo a usearch, explica que hiciste en el index, por lo pronto yo solo agregue el header de deg.hpp con todas las funciones y pues tengo que editar el index (creo que el deg es una estructura no muy grande y pues no se , siento que sera sencillo de meter?? o como,) ahora, como el hnsw tiene candados y asi,y yo optimizo aristas pues no puedo usar eso y tampoco los hilos

quiero que me digas como lo haras parte por parte omaiga, 

y dame un deg que elimine esto
quitar los atajos de velocidad (compactar, busquedaPlana, prefetch), para tener un DEG más simple y fiel al paper;
esta chvere pero tengo quee ser fiel al paper sisisis, 

El bloque de #define con #ifndef esto, osea siempre habran optmizaciones, siempre siempre, creo que inclusive aumentaremos mas 


*/