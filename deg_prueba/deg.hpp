#define GRADO 30           
#define VECINOS 60            
#define EPS_IN 0.2f        
#define EPS_SE 0.05f  
#define NUMPI 16        
#define MAX_SWAP 5     
#define OPT_CADA 50     
#define OPT_NUEVOS 0    
#define K_OPT 30        
#define EPS_OPT 0.001f  
#define FACTOR_OPT 10

public:

//que es cap no entendi , ya entendi
    std::vector<distance_t> peso;
    int pesos_cont = 0;
    std::size_t num_opt = 0;     

    struct Pair//en general seria 3 no 2 pero
    {
        compressed_slot_t indice;
        distance_t distancia;
        bool operator<(Pair o) const noexcept 
        { 
            return distancia < o.distancia; 
        }
    };

    struct Temporal
    {
        bool agregada;
        compressed_slot_t ind1;
        compressed_slot_t ind2;
        distance_t distancia;       
    };

    //no entendi
        struct Nfil 
        {
            bool operator()(member_cref_t const&) const noexcept//solo por minheap
            {
                return true;
            }
        };

        struct shfill 
        {
            compressed_slot_t aqui;
            bool operator()(compressed_slot_t indice) const noexcept 
            { 
                return indice == aqui; 
            }
        };

    std::size_t rcapa() const noexcept
    {
        return config_.connectivity_base; //cuantos vecinos caben en la lista tdp
    }
    bool capacidad() const noexcept
    {
        return config_.connectivity_base >= GRADO + 2;
    }

    bool existec(compressed_slot_t uno, compressed_slot_t dos) const noexcept
    {
        neighbors_ref_t vecinos = neighbors_base_(node_at_(uno));
        for (std::size_t i =0;i <vecinos.size();i++)
        {
            if (vecinos[i] == dos)
            {
                return true;
            }
        }

        return false;
    }

    distance_t dis_ono(compressed_slot_t ind1, compressed_slot_t ind2)
        const noexcept
    {
        neighbors_ref_t help = neighbors_base_(node_at_(ind1));
        for (std::size_t i=0;i<help.size(); i++)
        {
            if (help[i] ==ind2)
            {
            //formulita es indice y pesos son vecinos aayacentes, + i noma
            std::size_t indice = (ind1) *rcapa() + i;
                return peso[indice];
            }
        }


        return std::numeric_limits<distance_t>::max();//flaot max si no peso
    }

    void insertarA(compressed_slot_t ind1, compressed_slot_t ind2, distance_t in_dista) noexcept
    {
        neighbors_ref_t veciA = neighbors_base_(node_at_(ind1));
        neighbors_ref_t veciB = neighbors_base_(node_at_(ind2));

        std::size_t aa = (ind1)*rcapa()+  veciA.size();
        peso[aa] = in_dista;
        veciA.push_back(ind2);
        std::size_t bb =(ind2)*rcapa()+ veciB.size();
        peso[bb] = in_dista;
        veciB.push_back(ind1);
    }



void lessu(compressed_slot_t indi , compressed_slot_t indi2) noexcept
{
        neighbors_ref_t sergio = neighbors_base_(node_at_(indi));
        std::size_t tams = sergio.size();
        std::size_t tempp = tams;
        for (std::size_t i=0;i < tams;i++)
        {
            if (sergio[i] == indi2) 
            {
                tempp = i;
                break;//si es vecino, sal
            }
        }
            
        if (tempp == tams)//end of sregio, no hay
        {
            return;
        }
            
        shfill igual{indi2};
        sergio.erase_if(igual);//orden q

        std::size_t inicio = (indi) * rcapa();
        distance_t* ptw = &peso[inicio];

        for (std::size_t j=tempp; j+1<tams;j++)
        {
            
            ptw[j] = ptw[j + 1];
        }
            
    }

    void quitarAr(compressed_slot_t inicio, compressed_slot_t final) 
    noexcept {
        lessu(inicio, final);
        lessu(final,inicio);
    }


    template <typename metric_at>
    distance_t distancia(metric_at&& which, compressed_slot_t ind1, compressed_slot_t ind2, context_t& todo) noexcept
    {
        return todo.measure(citerator_at(ind1), citerator_at(ind2), which);
    }


    template <typename metric_at>
    void rpesody(std::size_t nodos, metric_at&& heil, context_t& tcont) noexcept 
    {
        if (peso.size() < ( nodos*rcapa()))
        {
            peso.resize(nodos * rcapa());
        }
            

        for (std::size_t i = pesos_cont; i + 1 < nodos; i++) 
        {
            compressed_slot_t nodo = static_cast<compressed_slot_t>(i);
            neighbors_ref_t bno = neighbors_base_(node_at_(nodo));
            for (std::size_t j = 0; j < bno.size(); j++)
            {

                    peso[i * rcapa() + j] = tcont.measure(citerator_at(nodo), citerator_at(bno[j]), heil);
            }
               
        }
        std::size_t ayu = pesos_cont;
        if (nodos > ayu)
        {
            int temp = nodos;
            pesos_cont = temp;
        }
            
    }


    template <typename query_at, typename metric_at, typename predicate_at>
    bool busquedaR(query_at&& datqu, metric_at&& cualm, predicate_at&& predicate, 
        compressed_slot_t const* sem, 
                    std::size_t tams,       
                   std::size_t kv, float eps, context_t& context) const noexcept {

        top_candidates_t& refin = context.top_candidates;//menos costo porque 60 noma
        next_candidates_t& nsemil = context.next_candidates;

        visits_hash_set_t& alrdv = context.visits;//visits

        refin.clear();

        nsemil.clear();
        alrdv.clear();
        refin.reserve(kv + 1);
        alrdv.reserve(tams + 1);


        distance_t maxflt = std::numeric_limits<distance_t>::max();
        distance_t di_lejana = maxflt;
        distance_t limite = maxflt;

        for (std::size_t i= 0;i <tams;i++) 
        {
            compressed_slot_t sid = sem[i];
            if (alrdv.set(sid))   
            {   continue;   }

            distance_t din = context.measure(datqu, citerator_at(sid), cualm);//no existe
            if (!nsemil.insert({-din, sid}))
            {   return false; //error
            }
                
            if (predicate(member_cref_t{node_at_(sid).ckey(), sid}))
            {
                refin.insert({din, sid}, kv);
            }
                
        }

        if (refin.size()>=kv)
         {
            di_lejana = refin.top().distance;
            limite = di_lejana *(distance_t)((1 + eps) * (1 + eps));
        }

            while (!nsemil.empty()) 
        {
            candidate_t ahora = nsemil.top();
            if (-1*ahora.distance > limite)//demasiado lejos
            {
                break;
            }
                
            nsemil.pop();
            context.iteration_cycles++;

            neighbors_ref_t vecinos = neighbors_base_(node_at_(ahora.slot));
            
            alrdv.reserve(alrdv.size() + vecinos.size());

            for (std::size_t ierr= 0;ierr<vecinos.size();ierr++) 
            {
                compressed_slot_t ind = vecinos[ierr];
                if (alrdv.set(ind))   
                {  continue; }
                    
                distance_t dis = context.measure(datqu, citerator_at(ind), cualm);
                if (dis <= limite) 
                {
                    if (!nsemil.insert({-dis, ind}))//proximos 
                    {
                        return false;
                    }
                        
                    if (dis <= di_lejana && predicate(member_cref_t{node_at_(ind).ckey(), ind})) 
                    {
                        refin.insert({dis, ind}, kv);
                        if (refin.size() >= kv) 
                        {

                            di_lejana = refin.top().distance;
                            limite = di_lejana * ((distance_t)((1 + eps) * (1 + eps)));
                        }
                    }
                }
            }
        }
        return true;
    }

    template <typename metric_at>
    bool busquedaR(compressed_slot_t datqu, std::vector<Pair>& final, std::vector<compressed_slot_t>& seeds_c,
                   std::size_t k_in, float eps_ini, metric_at&& cualm, context_t& cont) noexcept
    {
        Nfil todos;
        final.clear();
        if (!busquedaR(citerator_at(datqu), cualm, todos, 
        seeds_c.data(), seeds_c.size(), k_in, eps_ini, cont))
            {return false;  }
        top_candidates_t& fint = cont.top_candidates;
        for (std::size_t i=0; i<fint.size();i++)
        {
            final.push_back({fint.data()[i].slot, fint.data()[i].distance});
        }
            
        return true;
    }
//revisando mrng o mnrg fue
    bool revMRNG(compressed_slot_t in_2, distance_t dentre, std::vector<Pair>& vecinos) noexcept
    {
        for ( std::size_t i = 0;i<vecinos.size();i++)
        {
            compressed_slot_t in_3 = vecinos[i].indice;

            if (!existec(in_2, in_3))
            {continue;}

            distance_t hila = dis_ono(in_2, in_3);
            distance_t mayor = vecinos[i].distancia;
            if (hila > mayor)
            {
        mayor = hila;//cambio omaiga
            }
                
            if (dentre > mayor)
            {   return false;   }
        }

        return true;
    }

    static bool ya_esta(compressed_slot_t x, std::vector<Pair>& vecinos) noexcept
    {
        for (std::size_t i=0;i<vecinos.size();i++)
        {
            if (vecinos[i].indice == x)
            { return true;
            }

        }
            
        return false;
    }


    template <typename metric_at>
    bool balanceo(compressed_slot_t indice, std::vector<compressed_slot_t>& seeds, metric_at&& cual, context_t& todo) noexcept
    {
        std::vector<Pair> vecinos;
        std::vector<Pair> mascerca;

        std::size_t k_busqueda = VECINOS;
        if (k_busqueda < 2 * GRADO)//muy poco, no cubre tonces aumenta 
        {
            k_busqueda = 2 * GRADO;
        }
           

        bool seguir = true;
        while (seguir)
        {
            if (!busquedaR(indice, mascerca, seeds, k_busqueda, EPS_IN, cual, todo))
                return false;

            bool sinrng = false;

            while (vecinos.size() < GRADO)
            {
                std::size_t contar = vecinos.size();
                for (std::size_t i = 0; i < mascerca.size() && vecinos.size() < GRADO; i++)
                {
                    compressed_slot_t ind_buq = mascerca[i].indice;
                    if (ind_buq == indice || ya_esta(ind_buq, vecinos))
                    {    continue;   }
                    if (!(sinrng || revMRNG(ind_buq, mascerca[i].distancia, vecinos)))
                    {
                        continue;
                    }

                    neighbors_ref_t tveinbu = neighbors_base_(node_at_(ind_buq));
                    bool hay = false;
                    compressed_slot_t lejano = 0;
                    distance_t dlejos = -std::numeric_limits<distance_t>::max();
                    for (std::size_t ll = 0; ll<tveinbu.size();ll++)
                    {
                        std::size_t randd = (ind_buq)*rcapa()+ll;

                        distance_t tep = peso[randd];

                        if (!ya_esta(tveinbu[ll], vecinos) && tep>dlejos)
                        {
                            dlejos = tep;
                            lejano = tveinbu[ll];
                            hay = true;
                        }
                    }
                    if (!hay)//que si no se pudo, de nuvo
                    {   continue;   }

                    quitarAr(ind_buq, lejano);
                    vecinos.push_back({ind_buq, mascerca[i].distancia});
                    vecinos.push_back({lejano, distancia(cual, indice, lejano, todo)});
                }

                if (sinrng && vecinos.size() == contar) break;

                sinrng = true;
            }
            if (vecinos.size() == GRADO)
            {
                seguir = false;
            }
            else
            {
                k_busqueda = k_busqueda * 2;  //mas
                seguir = (k_busqueda <= nodes_count_.load());
            }
        }

        for (std::size_t i = 0;i<vecinos.size();i++)
        {
            insertarA(indice, vecinos[i].indice, vecinos[i].distancia);
        }

        if (OPT_NUEVOS)//siempre iptimzamos sino baja
        {
            for (std::size_t i = 0; i < vecinos.size(); i++)
            {
                compressed_slot_t ve = vecinos[i].indice;

                if (!ya_esta(ve, mascerca) && existec(indice, ve))
                {
                    mejorarAr(indice, ve, cual, todo);
                }
            }
        }
        return vecinos.size() == GRADO;//no se pudo 
    }


    template <typename metric_at>
    bool mejorarAr(compressed_slot_t in_ind1, compressed_slot_t in_ind2, metric_at&& cme, context_t& borcon) noexcept
    {
        std::vector<Temporal> cambioste;
        std::vector<Pair> mascercanos;
        distance_t sin_arista = dis_ono(in_ind1, in_ind2);//mejoraaaaa

        quitarAr(in_ind1, in_ind2);
        cambioste.push_back({false, in_ind1, in_ind2, sin_arista});
        compressed_slot_t inicio = in_ind1;
        compressed_slot_t extre = in_ind1;
        bool listo = false;

        for (int pasos = 0; !listo && pasos <= MAX_SWAP; pasos++)
        {
            std::vector<compressed_slot_t> sem = {inicio, extre};
            if (!busquedaR(in_ind2, mascercanos, sem, K_OPT, EPS_OPT, cme, borcon))
            {    break;} 

            distance_t temp = sin_arista;
            bool hay = false;
            compressed_slot_t possi_1 = inicio;
            compressed_slot_t possi_2 = extre;
            distance_t dn = 0;
            distance_t quit = 0;
 
            for (std::size_t i = mascercanos.size(); i > 0; i--)
            {
                compressed_slot_t indt = mascercanos[i - 1].indice;
                if (indt == in_ind1 || indt == in_ind2 || existec(in_ind2, indt)) 
                {continue;}

                neighbors_ref_t vecdvec = neighbors_base_(node_at_(indt));

                for (std::size_t tas =0; tas< vecdvec.size();tas++)
                {
                    compressed_slot_t ven = vecdvec[tas];
                    std::size_t indice   = (indt)*rcapa()+tas;
                    distance_t nosen= peso[indice];
                    distance_t supmejora = sin_arista - mascercanos[i - 1].distancia + nosen;
                    if (ven != in_ind2 && temp < supmejora)
                    {
                        temp = supmejora;
                        possi_1 = indt;
                        possi_2 = ven;
                        dn = mascercanos[i - 1].distancia;
                        quit = nosen;
                        hay = true;
                    }
                }
            }
            if (!hay)
                break;

            inicio = possi_1;
            extre = possi_2;
            sin_arista = temp;

            insertarA(in_ind2, inicio, dn);
            cambioste.push_back({true, in_ind2, inicio, dn});
            quitarAr(inicio, extre);
            cambioste.push_back({false, inicio, extre, quit});

            if (in_ind1 == extre)//genealmente con 1 swap, pero no
            {
           
                distance_t bsm = 0;
                compressed_slot_t tinip = 0;
                compressed_slot_t textp = 0;
                distance_t di = 0;
                distance_t de = 0;

                std::vector<Pair> cercanos;

                std::vector<compressed_slot_t> sem2 = {in_ind2, inicio};

                if (!busquedaR(extre, cercanos, sem2, K_OPT, EPS_OPT, cme, borcon))
                    break;

                for (std::size_t tel=0; tel <cercanos.size();tel++)
                {
                    compressed_slot_t cerin = cercanos[tel].indice;
                    if (cerin == extre || existec(extre, cerin))
                    {   continue;}

                    neighbors_ref_t nlcer = neighbors_base_(node_at_(cerin));
                    for (std::size_t cam=0; cam<nlcer.size();cam++)
                    {
                        compressed_slot_t vevein = nlcer[cam];
                        if (vevein == extre || existec(extre, vevein))
                        {   continue;   }

                        std::size_t cansa = (cerin)* rcapa() +cam;

                        distance_t pc= peso[cansa];
                        distance_t ex_ve = distancia(cme, extre, vevein, borcon);
                        distance_t supmejora = (sin_arista + pc) - (cercanos[tel].distancia + ex_ve);
                        if (bsm < supmejora)
                        {
                            bsm = supmejora;
                            tinip = cerin;
                            textp = vevein;
                            di = cercanos[tel].distancia;
                            de = ex_ve;
                        }
                    }
                }
                if (bsm>0)
                {
                    insertarA(extre, tinip, di);
                    insertarA(extre, textp, de);
                    quitarAr(tinip, textp);
                    listo = true;
                    break;
                }
            }
            else if (!existec(in_ind1, extre))
            {
                distance_t d14 = distancia(cme, in_ind1, extre, borcon);
                if (sin_arista - d14 > 0)
                {
                    std::vector<Pair> final1;
                    std::vector<Pair> final2;
                    std::vector<compressed_slot_t> semte = {in_ind2, inicio};
                    if (!busquedaR(in_ind1, final1, semte, K_OPT, EPS_OPT, cme, borcon))
                        break;
                    bool camino = ya_esta(in_ind1, final1);
                    bool nocamino = false;
                    if (!camino)
                    {
                        if (!busquedaR(extre, final2, semte, K_OPT, EPS_OPT, cme, borcon))
                            break;
                        camino = ya_esta(extre, final2);
                    }
                    if (camino)
                    {
                        insertarA(in_ind1, extre, d14);
                        listo = true;
                        break;
                    }
                }
            }

            compressed_slot_t tempo = in_ind1;
            in_ind1 = extre;
            extre = inicio;
            inicio = in_ind2;
            in_ind2 = tempo;

            if (sin_arista < 0)
                break;
        }

        if (listo)
                return true;
//fallamos again
        for (std::size_t i=cambioste.size();i>0;i--)
        {
            if (cambioste[i - 1].agregada)
            {
                quitarAr(cambioste[i - 1].ind1, cambioste[i - 1].ind2);
            }
            else
            {
                insertarA(cambioste[i - 1].ind1, cambioste[i - 1].ind2, cambioste[i - 1].distancia);
            }
        }
        return false;
    }

//respecto a =l incide
    template <typename metric_at>
    void Nome(compressed_slot_t indice, metric_at&& usarme, context_t& usacont) noexcept
    {
    if (nodes_count_.load() <= GRADO + 1)
        return;

        std::vector<compressed_slot_t>intp;
        neighbors_ref_t lola =neighbors_base_(node_at_(indice));
        for (std::size_t j=0;j<lola.size();j++)
        {   intp.push_back(lola[j]);} 

        std::vector<Pair> vecinos;
        for (std::size_t i=0;i<intp.size();i++)
        {
            compressed_slot_t in1 = intp[i];//could imprv pero no seguro

            if (!existec(indice,in1))
                { continue; }
            distance_t dentre = dis_ono(indice,in1);
            vecinos.clear();
            neighbors_ref_t ayudp2 = neighbors_base_(node_at_(indice));


            for (std::size_t gg=0;gg<ayudp2.size();gg++)
            {
                std::size_t ayuda =(indice)*rcapa() +gg;
                vecinos.push_back({ayudp2[gg], peso[ayuda]});
            }
                
            if (!revMRNG(in1,dentre,vecinos))
            {
                mejorarAr(indice,in1,usarme,usacont);
            }
        }
            //buscando a ver si podemos mejorar alguito
        bool existep = false;
        compressed_slot_t indicetemporaly = 0;
        distance_t sosm = -1;
        neighbors_ref_t utlin = neighbors_base_(node_at_(indice));
        for (std::size_t iterando = 0;iterando<utlin.size();iterando++)
        {
            std::size_t dios = (indice)*rcapa()+iterando;
            distance_t pesopes = peso[dios];
            if (pesopes> sosm)
            {
                sosm = pesopes;
                indicetemporaly = utlin[iterando];
                existep = true;
            }
        }

        if (existep)//se pudo
        {
            mejorarAr(indice,indicetemporaly , usarme , usacont);
        }
    }

    int numopt(int tam) noexcept
    {
        double umero=25.6*std::pow((double)tam, 0.55);
        if (umero> (double)tam)
        {
              umero=(double)tam;
        }

        return (int)(umero*FACTOR_OPT);
    }

    template <typename metric_at>
    void opSet(int cantidad, int estrategia, metric_at&& metel, context_t& ahora) noexcept
    {
        int tam = static_cast<int>(nodes_count_.load());//sin eso no corre nada nada nada
        if (tam <= GRADO + 1 ||cantidad <= 0)
            return;

        if (estrategia==0)
        {
            for (int temo=0;temo<cantidad;temo++)
            {
                compressed_slot_t valor = static_cast<compressed_slot_t>(ahora.level_generator() % tam);

                Nome(valor, metel, ahora);
            }
            return;//si estrategia pero si mejora, si no pues nada
        }

        if (cantidad > tam)
        {
         cantidad = tam;
        }
            

        std::vector<Pair> fata;
        fata.reserve(tam);

        for (int afuera=0;afuera<tam;afuera++)
        {
            distance_t acmul =0;
            std::size_t sos0 = afuera;
            neighbors_ref_t vecino= neighbors_base_(node_at_(sos0));
            for (std::size_t dentro= 0;dentro<vecino.size(); dentro++)
            {
                std::size_t sos = (afuera) *rcapa()+ dentro;
                acmul +=peso[sos];
            }
            fata.push_back({static_cast<compressed_slot_t>(afuera), acmul});
        }


        std::sort(fata.begin(), fata.end());
        std::reverse(fata.begin(), fata.end());

        for (int ii= 0; ii <cantidad;ii++)
        {
            Nome(fata[ii ].indice, metel, ahora);
        }
    }

    int objetivo_opt(std::size_t tamn, std::size_t tamts) noexcept
    {
        int total = (int)tamts;
        int actual = (int)tamn;
        int opt_total = numopt(total);

        int bloques = total / OPT_CADA;
        if (total % OPT_CADA != 0)
        {
            bloques++;
        }

        int bloque_actual = actual / OPT_CADA;
        if (actual % OPT_CADA != 0)
        {
            bloque_actual++;
        }

        return (opt_total * bloque_actual) / bloques;
    
    }


    template <typename metric_at>
    bool insertarD(compressed_slot_t nuevo, metric_at&& medi, context_t& todo) noexcept 
    {
        compressed_slot_t cast = nuevo;
        std::size_t cann = nuevo + 1;//el tam pue
        std::size_t total = nodes_capacity_.load();
        if (total<cann)
        {
            total =  cann;
        }
            
        std::size_t si_pesoscont = pesos_cont;
        if ((si_pesoscont + 1)<cann && cann > 2)
        {
             num_opt = objetivo_opt(cann - 1, total);
        }
            
        rpesody(cann, medi, todo);

        if (cann <= GRADO+1) //insercion traquila y todo bien, facl
        {
            for (std::size_t i = 0; i + 1 < cann; i++) 
            {
                compressed_slot_t temp = static_cast<compressed_slot_t>(i);
                insertarA(temp, cast, distancia(medi, cast, temp, todo));
            }
        } 
        else 
        {

            std::vector<compressed_slot_t> semi = {static_cast<compressed_slot_t>(todo.level_generator() % static_cast<std::size_t>(nuevo))};
            if (!balanceo(cast, semi, medi, todo))
            {
                return false;//que no se pudo insertar omaiga
            }
                
        }

        if (cann % OPT_CADA == 0 || cann == total)
        {
            std::size_t dear = objetivo_opt(cann, total);
            if (dear > num_opt)
            {
                int resta = dear - num_opt;
                int cantidad = resta;
                int estrategia = 0;
                opSet(cantidad, estrategia, medi, todo);
                num_opt = dear;
            }
        }
        return true;
    }

    template <typename query_at, typename metric_at, typename predicate_at>
    bool buscar(query_at&& datry, metric_at&& medicion, predicate_at&& stal ,std::size_t tbu, context_t& genreal) const noexcept 
    {
        compressed_slot_t semillas[NUMPI + 1];
        std::size_t numn = nodes_count_.load();
        std::size_t cuantas = 0;
        semillas[cuantas] = static_cast<compressed_slot_t>(entry_slot_);
        cuantas++;
        for (std::size_t ipter = 0;ipter<NUMPI && ipter<numn;ipter++)
        {
            semillas[cuantas] = static_cast<compressed_slot_t>((ipter*numn) / NUMPI);
        cuantas++;
        }
            
        return busquedaR(datry, medicion, stal, semillas, cuantas, tbu, EPS_SE, genreal);
    }