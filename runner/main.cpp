#if !defined(__vita__) || defined(PRUEBAS)
#define VIVO
#endif
#include <map>
#include <set>
#include <array>
// Runner: ejecuta el data.win original del usuario.
#include "gfx.h"
#include "../comun/plat.h"
#include "extra.h"
#include <algorithm>
#include <cstdlib>
extern bool gSalto;
using namespace plat; void vaciaPartidas(); void recuperaPartidas(); void presentaJuego(); void presentaQuieto(bool primera); void ponMando(const Mando&); void pasoTemporizadores();
// Guion de pruebas: "60=CRUZ,90=ABA:20" pulsa el boton en ese paso (y lo mantiene N pasos)
void sonidoFuera(); void perfil(bool); void perfilLento();
// Vigia (solo Vita): si el juego deja de avanzar, anota en que codigo esta para poder arreglarlo
#ifdef __vita__
static void vigia(){ int64_t antes=-1,in0=0; int quieto=0; for(;;){ plat::duerme(1000); int64_t p=R.pasos; if(p!=antes||p==0){ antes=p; quieto=0; in0=R.instr; continue; } if(++quieto%5==0&&quieto<=30){ int c=R.codAct; registro("[vigia] %d s sin avanzar: sala %d, codigo %s, %lld instrucciones desde que paro\n",quieto,R.sala,c>=0&&c<(int)R.D.cod.size()?R.D.cod[c].n.c_str():"(motor)",(long long)(R.instr-in0)); } } }
#endif
void ponRama(int,int64_t);
static void mirar(const std::string& q){ static std::map<std::string,std::string> antes; size_t p=0; while(p<q.size()){ size_t f=q.find(',',p); if(f==std::string::npos) f=q.size(); std::string s=q.substr(p,f-p); p=f+1; size_t d=s.find('.'); if(d==std::string::npos) continue; std::string o=s.substr(0,d),n=s.substr(d+1); int cual=0; { size_t h=o.find('#'); if(h!=std::string::npos){ cual=atoi(o.c_str()+h+1); o.resize(h); } } Obj* z=nullptr; if(o=="global") z=R.global.obj(); else for(auto& i:R.insts) if(R.D.obj[((Inst*)i.b)->o].n==o&&!cual--){ z=(Obj*)i.b; break; } std::string t="-"; if(z) try{ t=R.leer(z,R.id(n),true).str().substr(0,160); }catch(...){ t="?"; } if(antes[s]!=t){ antes[s]=t; registro("[mira] paso %d %s = %s\n",(int)R.pasos,s.c_str(),t.c_str()); } } }
// --llama PASO[+CADA],script[,numeros]: llama a un script del juego como obj_stats_10 (o script@objeto) (avanzar horas, abrir peleas...). Se puede repetir.
std::map<std::string,Fn>& fns();
struct Llamada{ long long prox,cada; std::string q; };
static void llamar(const std::string& t){ size_t c=t.find(','); std::string q=t.substr(0,c),quien="obj_stats_10"; size_t arr=q.find('@'); if(arr!=std::string::npos){ quien=q.substr(arr+1); q.resize(arr); } std::vector<Val> v; std::vector<std::pair<std::string,std::string>> pone; std::vector<std::pair<size_t,std::string>> dVar; while(c!=std::string::npos){ size_t f=t.find(',',c+1); std::string x=t.substr(c+1,f==std::string::npos?f:f-c-1); size_t i=x.find('='); if(i==std::string::npos){ if(x[0]=='$') dVar.push_back({v.size(),x.substr(1)}); v.push_back(Val(atof(x.c_str()))); } /* $nombre: el valor de esa variable de obj_stats_10 */ else { std::string u; for(size_t k=i+1;k<x.size();k++) if(x[k]=='%'&&k+2<x.size()){ u+=(char)strtol(x.substr(k+1,2).c_str(),nullptr,16); k+=2; } else u+=x[k]; /* %XX: la consola de Windows no pasa UTF-8 */ pone.push_back({x.substr(0,i),u}); } c=f; } auto f=R.funN.find("gml_Script_"+q); auto fb=fns().find(q); /* o una funcion del motor: ds_list_add... */ if(f==R.funN.end()&&fb==fns().end()){ plat::registro("[llama] no existe %s\n",q.c_str()); return; } Val y; for(auto& z:R.insts) if(((Inst*)z.b)->viva&&R.D.obj[((Inst*)z.b)->o].n==quien) y=z; /* nombre=valor: se pone en obj_stats_10 antes de llamar */ if(y.obj()) for(auto& z:pone){ char* fin; double d=strtod(z.second.c_str(),&fin); y.obj()->v[R.id(z.first)]=*fin?Val(z.second):Val(d); } try{ for(auto& z:dVar) if(y.obj()) v[z.first]=R.leer(y.obj(),R.id(z.second),true); Ctx k{y,y,-1}; Val w=f!=R.funN.end()?R.llamar(Val::fun(f->second),y,y,v):fb->second(k,v.data(),(int)v.size()); plat::registro("[llama] %s en el paso %lld -> %s\n",t.c_str(),(long long)R.pasos,w.str().substr(0,200).c_str()); }catch(Excep& x){ Obj* e=x.v.obj(); plat::registro("[llama] %s falla: %s\n",t.c_str(),(e?e->v[R.id("message")]:x.v).str().c_str()); } }
static void guiado(const std::string& g,int paso,Mando& m){ static uint32_t antes=0; if(g.empty()) return; static const std::pair<const char*,uint32_t> B[]={{"ARR",ARR},{"ABA",ABA},{"IZQ",IZQ},{"DER",DER},{"CRUZ",CRUZ},{"CIRC",CIRC},{"CUAD",CUAD},{"TRI",TRI},{"L",BOT_L},{"R",BOT_R},{"START",START},{"SELECT",SELECT},{"L2",GAT_L},{"R2",GAT_R}}; uint32_t b=0; size_t p=0; m.rx=m.ry=0; m.mb=0; while(p<g.size()){ size_t f=g.find(',',p); if(f==std::string::npos) f=g.size(); std::string s=g.substr(p,f-p); p=f+1; size_t e=s.find('='),d=s.find(':'); if(e==std::string::npos) continue; int i=atoi(s.c_str()),n=d==std::string::npos?3:atoi(s.c_str()+d+1); std::string k=s.substr(e+1,(d==std::string::npos?s.size():d)-e-1); { size_t r=s.find('*'); if(r!=std::string::npos){ int v=atoi(s.c_str()+r+1),c=std::max(1,atoi(s.c_str()+s.find('/',r)+1)); if(paso>=i&&paso<i+v*c) i+=(paso-i)/c*c; } } if(paso>=i&&paso<i+n){ for(auto& x:B) if(k==x.first) b|=x.second; if(k[0]=='@'){ m.mx=(float)atof(k.c_str()+1); size_t y=k.find('x'); if(y!=std::string::npos) m.my=(float)atof(k.c_str()+y+1); m.mb=1; } if(k=="RDER") m.rx=1; if(k=="RIZQ") m.rx=-1; if(k=="RARR") m.ry=-1; if(k=="RABA") m.ry=1; if(k=="LDER") m.lx=1; if(k=="LIZQ") m.lx=-1; } } m.pulsado=b&~antes; m.b=b; antes=b; }
// Recorrido de salas (guia comun de VitaComun): desde el paso INI entra en cada sala, descarta 60 cuadros, mide N y escribe una linea [recorrido]
struct Recorre{ int nPasos=0; int pant=0; int ini=0,n=60,i=0,c=-1,perdidos=0; double t0=0,antes=0,carga=0,suma=0,peor=0,logica=0,dibujo=0;
    std::map<std::string,int> av0; std::vector<int> lista; /* --salas a,b,c: solo esas */
    // pone al jugador en el cuadro del mapa de esa sala: el juego decide con el que zona es (map_data_[sala][0].xx/yy)
    static void mapa(int i){ Obj* g=R.global.obj(); auto q=g->v.find(R.id("map_data_")); if(q==g->v.end()||!q->second.arr()) return; auto& f=q->second.arr()->v; if(i>=(int)f.size()||!f[i].arr()||f[i].arr()->v.empty()) return; Obj* o=f[i].arr()->v[0].obj(); if(!o) return; auto x=o->v.find(R.id("xx")),y=o->v.find(R.id("yy")); if(x==o->v.end()||y==o->v.end()) return; g->v[R.id("player_map_x_")]=x->second.num(); g->v[R.id("player_map_y_")]=y->second.num(); }
    // --pon 1: al saltar de sala el juego no trae a la jugadora; se crea junto a la primera puerta, hacia dentro
    bool pon=false; void ponla(){ Inst* d=nullptr; for(auto& z:R.insts){ auto* i=(Inst*)z.b; if(!i->viva) continue; const std::string& n=R.D.obj[i->o].n; if(n=="oplayer") return; if(!d&&(n=="oroom_transition"||n=="oroom_goer"||n=="ospawn_point"||n=="obossrush_player_spawn"||n=="par_door")) d=i; } int o=-1; for(size_t k=0;k<R.D.obj.size();k++) if(R.D.obj[k].n=="oplayer") o=(int)k; if(o<0) return; double x=d?d->x:R.S.w/2,y=d?d->y:R.S.h/2; x=std::min(std::max(x,40.0),R.S.w-40.0); y=std::min(std::max(y,40.0),R.S.h-60.0); { Inst* q=R.crear(o,x,y,0); Val vq(T_OBJ,q); R.evento(q,14,0); R.evento(q,0,0); } plat::registro("[pon] %s en %.0f,%.0f (%s)\n",R.S.n.c_str(),x,y,d?R.D.obj[d->o].n.c_str():"centro"); }
    // errores nuevos de esta sala, con cuantas veces
    void fallos(){ for(auto& z:R.falta){ auto a=av0.find(z.first); int d=z.second-(a==av0.end()?0:a->second); if(d>0) plat::registro("[fallo] %s x%d %s\n",R.S.n.c_str(),d,z.first.c_str()); } }
    bool paso(int p){ if(!ini||p<ini) return true; double ah=plat::segundos(); int total=lista.empty()?(int)R.D.salaPos.size():(int)lista.size(); if(c<0){ if(i>=total){ plat::registro("[recorrido] fin\n"); return false; } { int q=lista.empty()?i:lista[i]; R.irA=q; mapa(q); } av0=R.falta; t0=ah; c=0; suma=peor=logica=dibujo=0; perdidos=nPasos=0; } return true; }
    void cuadro(int p,double l,double d){ if(!ini||p<ini||c<0) return; double ah=plat::segundos(),ms=(ah-antes)*1000; antes=ah; c++; int np=std::max(1,p-pant); pant=p; double todo=ms; if(np>1) ms/=np; if(c==1){ carga=(ah-t0)*1000; if(pon) ponla(); return; } if(c<=61) return; suma+=todo; nPasos+=np; /* por paso, no por imagen: si no, con dibujo a la mitad sale menos de lo real */ if(ms>peor) peor=ms; if(ms>25) perdidos++; logica+=l*1000; dibujo+=d*1000; if(c<61+n) return;
        double m=suma/std::max(1,nPasos),fps=m>0?1000/m:0; plat::registro("[recorrido] %d/%d sala %s: carga %.0f ms, %.1f fps, media %.2f ms, peor %.2f ms, %d frames perdidos (>25 ms), logica %.2f ms, dibujo %.2f ms, %d dibujos, %.1f imagenes/s [%s]\n",i+1,lista.empty()?(int)R.D.salaPos.size():(int)lista.size(),R.S.n.c_str(),carga,fps,m,peor,perdidos,logica/n,dibujo/n,gfx::gDib,suma>0?n*1000./suma:0.,fps>=55?"ok":"lenta"); fallos(); i++; c=-1; } };
// --lugares PASO,N[,DESDE]: con la partida ya empezada, visita cada lugar de la ciudad entrando como por una puerta (grid_exits) y anota lo que cuesta
std::map<std::string,Fn>& fns();
struct Lugares{ int ini=0,n=240,k=0,c=-1; std::vector<std::array<double,5>> l; double peor=0,lg=0,db=0,t0=0,car=0,ant=0; int lentos=0; std::map<std::string,int> f0;
    static Obj* de(const char* o){ for(auto& i:R.insts) if(((Inst*)i.b)->viva&&R.D.obj[((Inst*)i.b)->o].n==o) return (Obj*)i.b; return nullptr; }
    void prepara(){ Obj* d=de("obj_DB_39"); if(!d){ plat::registro("[lugares] sin base de datos\n"); return; } Ctx c{}; Val g=R.leer(d,R.id("grid_exits"),true); auto en=[&](double x,double y){ Val a[3]={g,Val(x),Val(y)}; return fns()["ds_grid_get"](c,a,3); }; Val h=fns()["ds_grid_height"](c,&g,1); std::set<int> ya; for(int y=0;y<(int)h.num();y++){ Val q=en(1,y); if(!q.esNum()||q.num()<=0||!ya.insert((int)q.num()).second) continue; Val a=en(7,y),b=en(8,y),e=en(15,y); if(a.esNum()&&b.esNum()) l.push_back({q.num(),a.num(),b.num(),e.esNum()?e.num():1,(double)y}); } std::sort(l.begin(),l.end()); plat::registro("[lugares] %d con entrada\n",(int)l.size()); }
    bool paso(int p){ if(!ini||p<ini) return true; if(p==ini) prepara(); if(c>=0) return true; if(k>=(int)l.size()){ plat::registro("[lugares] fin\n"); return false; } Obj* s=de("obj_stats_10"); if(!s) return false; auto& q=l[k]; auto pon=[&](const char* n,double x){ s->v[R.id(n)]=Val(x); }; pon("prev_location",R.leer(s,R.id("location"),true).num()); pon("location",q[0]); pon("pl_x",q[1]); pon("pl_y",q[2]); pon("pl_facing",q[3]); R.irA=5; f0=R.falta; c=0; peor=lg=db=0; lentos=0; t0=ant=plat::segundos(); return true; }
    void cuadro(int p,double a,double b){ if(!ini||c<0) return; double h=plat::segundos(),ms=(h-ant)*1000; ant=h; if(++c==3) car=(h-t0)*1000; if(c<=3) return; lg+=a*1000; db+=b*1000; if(ms>peor) peor=ms; if(ms>25) lentos++; if(c==4) t0=h; if(c<n) return; int m=c-4; plat::registro("[lugar] %.0f: %.1f fps, entrada %.0f ms, peor %.0f ms, %d lentos, logica %.2f, dibujo %.2f, %d dibujos, %d instancias\n",l[k][0],m/(h-t0),car,peor,lentos,lg/(m+1),db/(m+1),gfx::gDib,(int)R.insts.size()); for(auto& z:R.falta){ auto x=f0.find(z.first); int d=z.second-(x==f0.end()?0:x->second); if(d>0) plat::registro("[fallo] lugar %.0f x%d %s\n",l[k][0],d,z.first.c_str()); } if(getenv("RM_OBJETOS")){ std::map<std::string,int> m; for(auto& v:R.insts){ Inst* i=(Inst*)v.b; if(i->viva) m[R.D.obj[i->o].n]++; } std::string t; for(auto& z:m) t+=" "+z.first+"*"+std::to_string(z.second); plat::registro("[objetos] %.0f%s\n",l[k][0],t.c_str()); } k++; c=-1; (void)p; } };
// --actividad PASO,LUGAR,K: en ese lugar pone a Ringo dentro del triangulo K (examenes, juegos, trabajos...) para pulsar ahi con --mando
struct Actividad{ int ini=0,lugar=0,k=0;
    void paso(int p){ if(!ini) return; Obj* s=Lugares::de("obj_stats_10"); if(!s) return; if(p==ini){ s->v[R.id("prev_location")]=Val(R.leer(s,R.id("location"),true).num()); s->v[R.id("location")]=Val((double)lugar); R.irA=5; return; } if(p!=ini+90) return;
        std::vector<Obj*> t; for(auto& i:R.insts) if(((Inst*)i.b)->viva&&R.D.obj[((Inst*)i.b)->o].n=="obj_triangle_19") t.push_back((Obj*)i.b); Obj* pl=Lugares::de("obj_world_player_14"); auto n=[&](Obj* o,const char* c){ Val v=R.leer(o,R.id(c),false); return v.esNum()?v.num():-999.; };
        for(int i=0;i<(int)t.size();i++) plat::registro("[actividad] lugar %d triangulo %d/%d: tipo %.0f x %.0f..%.0f y %.0f..%.0f\n",lugar,i,(int)t.size(),n(t[i],"activity"),n(t[i],"x1"),n(t[i],"x2"),n(t[i],"y1"),n(t[i],"y2"));
        if(!pl||k>=(int)t.size()) return; double x=(n(t[k],"x1")+n(t[k],"x2"))/2,y=(n(t[k],"y1")+n(t[k],"y2"))/2; Inst* in=(Inst*)pl; in->x=x; in->y=y; pl->v[R.id("my_x")]=Val(x); pl->v[R.id("zy")]=Val(y); plat::registro("[actividad] Ringo en %.0f,%.0f\n",x,y); } };
#ifdef VIVO
// --vivo CARPETA (PC y VPK de pruebas; en la Vita la carpeta es relativa a ux0:data/fading): espera ordenes en CARPETA/orden, juega esos pasos y deja las capturas. 1a linea: PASOS CADA GUION
// (tiempos contados desde la orden). Lineas siguientes: "pon OBJETO VARIABLE VALOR", "ve LUGAR", "mira OBJETO VARIABLE", "fin".
// "haz FUNCION args": llama a una funcion o guion del juego como obj_stats_10 (o como OBJETO:FUNCION); un argumento @N.nombre es la variable de la instancia del objeto numero N
static void haz(const std::string& l){ std::vector<std::string> z; std::string t; for(char ch:l+" "){ if((unsigned char)ch<=32){ if(!t.empty()) z.push_back(t); t.clear(); } else t+=ch; } Obj* yo=Lugares::de("obj_stats_10"); if(!z.empty()){ size_t c=z[0].find(':'); if(c!=std::string::npos){ yo=Lugares::de(z[0].substr(0,c).c_str()); z[0]=z[0].substr(c+1); } } if(z.empty()||!yo) return; std::vector<Val> a;
    for(size_t i=1;i<z.size();i++){ int n=0; char v[80]; if(sscanf(z[i].c_str(),"@%d.%79s",&n,v)==2){ Val r; for(auto& q:R.insts){ Inst* x=(Inst*)q.b; if(x->viva&&x->o==n){ r=R.leer(x,R.id(v),true); break; } } a.push_back(r); } else a.push_back(Val(atof(z[i].c_str()))); }
    try{ Val r; auto q=R.codN.find("gml_Script_"+z[0]); if(q!=R.codN.end()) r=R.corre(q->second,Val(yo),Val(yo),a.data(),(int)a.size(),1); else { auto w=fns().find(z[0]); if(w==fns().end()){ registro("[vivo] no hay funcion %s\n",z[0].c_str()); return; } Ctx c{Val(yo),Val(yo),-1}; r=w->second(c,a.data(),(int)a.size()); } registro("[vivo] %s -> %s\n",z[0].c_str(),r.str().substr(0,200).c_str()); }catch(Excep& x){ registro("[vivo] error en %s: %s\n",z[0].c_str(),x.v.str().c_str()); } }
struct Vivo{ std::string dir; long long fin=0; Lugares lu; int bot=0; // bot 1: pelea solo (con ventaja: solo para comprobar que la pelea termina bien)
    void pelea(Mando& m,int paso){ if(!bot) return; Obj* p=Lugares::de("obj_player_7"); if(!p) return; static uint32_t antes=0; auto n=[](Obj* o,const char* c){ Val v=R.leer(o,R.id(c),true); return v.esNum()?v.num():0.; }; auto* yo=(Inst*)p; if(n(p,"HP")<600) p->v[R.id("HP")]=Val(900.); double mejor=1e9,dx=0; for(auto& i:R.insts){ Inst* e=(Inst*)i.b; if(!e->viva||R.D.obj[e->o].n!="obj_enemy_9") continue; double h=n(e,"HP"); if(h<=0) continue;  double d=e->x-yo->x; if(std::fabs(d)<mejor){ mejor=std::fabs(d); dx=d; } }
        uint32_t b=0; if(mejor<1e9){ if(mejor>34) b=mejor>90?0:dx>0?DER:IZQ; else if((n(p,"facing_right")>0)!=(dx>0)) b=paso%6<3?(dx>0?DER:IZQ):0; else b=paso%6<3?(paso%240<160?CUAD:CRUZ):0; } if(paso%130<14) b=paso%4<2?(dx>0?IZQ:DER):CUAD; if(yo->x<40) b=DER; if(yo->x>600) b=IZQ; if(paso%120<3&&Lugares::de("obj_tutorial_message_50")) b|=BOT_L; m.b=b; m.pulsado=b&~antes; antes=b; } bool espera(int paso,std::string& guion,int& cada,int& capDesde,int& rapido,const std::function<void()>& foto){ if(dir.empty()||paso<fin) return true; foto(); registro("[vivo] paso %d sala %s\n",paso,R.S.n.c_str()); if(FILE* f=fopen((dir+"/listo").c_str(),"w")) fclose(f);
    std::string o=dir+"/orden"; FILE* f; double t0=segundos(); while(!(f=fopen(o.c_str(),"r"))){ duerme(20); if(segundos()-t0>1500) return false; } static char l[8192]; bool una=true,sigue=true; while(fgets(l,sizeof l,f)){ if(una){ una=false; int n=1,c=0,k=0; sscanf(l,"%d %d %n",&n,&c,&k); fin=paso+n; cada=c; capDesde=paso+1; rapido=c?0:(int)std::max(0LL,fin-4); guion.clear(); std::string g=l+k; while(!g.empty()&&(unsigned char)g.back()<=32) g.pop_back(); size_t p=0; while(p<g.size()){ size_t q=g.find(',',p); if(q==std::string::npos) q=g.size(); std::string z=g.substr(p,q-p); p=q+1; size_t e=z.find('='); if(e!=std::string::npos) guion+=std::to_string(paso+1+atoi(z.c_str()))+z.substr(e)+","; } continue; }
        char a[80],b[80]; double v; int q; if(!strncmp(l,"fin",3)) sigue=false; sscanf(l,"bot %d",&bot); if(!strncmp(l,"haz ",4)) haz(l+4); if(sscanf(l,"pon %79s %79s %lf",a,b,&v)==3){ if(Obj* x=Lugares::de(a)) { x->v[R.id(b)]=Val(v); if(Inst* in=aInst(x)){ if(!strcmp(b,"x")) in->x=v; if(!strcmp(b,"y")) in->y=v; } } else registro("[vivo] no hay %s\n",a); } if(sscanf(l,"mira %79s %79s",a,b)==2){ int k=0; for(auto& i:R.insts){ Inst* x=(Inst*)i.b; if(x->viva&&R.D.obj[x->o].n==a&&k++<12) { std::string t; try{ t=R.leer((Obj*)x,R.id(b),true).str().substr(0,200); }catch(...){ t="(no existe)"; } registro("[vivo] %s.%s = %s\n",a,b,t.c_str()); } } }
        if(sscanf(l,"ve %d",&q)==1){ if(lu.l.empty()) lu.prepara(); Obj* s=Lugares::de("obj_stats_10"); for(auto& d:lu.l) if((int)d[0]==q&&s){ auto pon=[&](const char* n,double x){ s->v[R.id(n)]=Val(x); }; pon("prev_location",R.leer(s,R.id("location"),true).num()); pon("location",d[0]); pon("pl_x",d[1]); pon("pl_y",d[2]); pon("pl_facing",d[3]); R.irA=5; } } }
    fclose(f); remove((dir+"/listo").c_str()); remove(o.c_str()); return sigue; } };
#endif
#ifdef VIVO
static Vivo vivo;
#endif
extern int gSinSon; extern int64_t gTraEv; extern double gPrepT; void preparaTodo(); void informeDibujo(); void reiniciaFun(); void informeFun();
// Versiones conocidas del juego, por el largo de data.win. Admitir otra es anadir una fila
static std::string version(const std::string& r){ static const struct{ long n; const char* t; } V[]={{706180856,"Steam 1.0.0.0 (build 21324752)"}}; Fich* f=abreF(r.c_str(),"rb"); if(!f) return ""; vaF(f,0,SEEK_END); long n=dondeF(f); cierraF(f); for(auto& x:V) if(x.n==n) return x.t; registro("[datos] version no conocida: data.win de %ld bytes\n",n); return "Versión sin probar. Probada: "+std::string(V[0].t); }
int main(int n,char** v){ bool precarga=true; Lugares lug; Actividad act; std::string ruta,e; Recorre rec; int pasos=0,sala=0; const char* cap=nullptr; bool regYa=false; int cada=0,espia=-1,capDesde=0,rapidoHasta=0; std::string guion,mira,rama; std::vector<Llamada> llamadas; int gp=0,g0=0,g1=0,gn=4; (void)cada;
std::vector<std::string> ar; std::string vivoDir;
#ifdef __vita__
    // prueba.txt (opcional): las mismas opciones que en PC, una por linea
    (void)n;(void)v; ruta=guardado("data.win"); if(FILE* f=fopen(guardado("prueba.txt").c_str(),"r")){ static char l[8192]; while(fgets(l,sizeof l,f)){ std::string s=l; while(!s.empty()&&(unsigned char)s.back()<=32) s.pop_back(); if(!s.empty()) ar.push_back(s); } fclose(f); }
#else
    if(n<2){ puts("uso: musgo data.win [--pasos N] [--sala N] [--captura f.bmp]"); return 2; } ruta=v[1]; for(int i=2;i<n;i++) ar.push_back(v[i]);
#endif
    [[maybe_unused]] int pf0=0,pf1=0; [[maybe_unused]] bool pfOn=false; /* --perfil A,B: solo en la version PERFIL */ for(size_t i=0;i+1<ar.size();i+=2){ std::string o=ar[i]; const char* w=ar[i+1].c_str(); if(o=="--actividad") sscanf(w,"%d,%d,%d",&act.ini,&act.lugar,&act.k); if(o=="--perfil") sscanf(w,"%d,%d",&pf0,&pf1); if(o=="--pasos") pasos=atoi(w); if(o=="--sala") sala=atoi(w); if(o=="--captura") cap=w; if(o=="--cada") cada=atoi(w); if(o=="--espia") espia=atoi(w); if(o=="--sonido") gSinSon=atoi(w); /* 0 normal, 1 nada, 2 solo cortos, 3 sin mezclar, 4 apuntar cada carga */ if(o=="--vivo"){
#ifdef __vita__
        vivoDir=guardado(w);
#else
        vivoDir=w;
#endif
        pasos=1<<30; } if(o=="--traza") gTraEv=atoll(w); if(o=="--lienzo") gfx::gLienzo=atoi(w); if(o=="--regya") regYa=atoi(w)!=0; /* registro al momento: si se cierra de golpe, no falta el final */ if(o=="--capdesde") capDesde=atoi(w); if(o=="--hasta") rapidoHasta=atoi(w); /* sin dibujar hasta ese paso: pruebas cortas */ if(o=="--mando") guion=w; if(o=="--mira") mira=w; if(o=="--rama") rama=w; if(o=="--precarga") precarga=atoi(w)!=0; if(o=="--llama"){ const char* c=strchr(w,','); const char* m=strchr(w,'+'); if(c) llamadas.push_back({atoll(w),m&&m<c?atoll(m+1):0,c+1}); } if(o=="--recorrido") sscanf(w,"%d,%d",&rec.ini,&rec.n); if(o=="--lugares"){ sscanf(w,"%d,%d,%d",&lug.ini,&lug.n,&lug.k); } if(o=="--desde") rec.i=atoi(w); if(o=="--salas") for(const char* q=w;*q;){ rec.lista.push_back(atoi(q)); while(*q&&*q!=',') q++; if(*q) q++; } if(o=="--pon") rec.pon=atoi(w)!=0; if(o=="--mide") gMideGl=atoi(w)!=0; if(o=="--sin"){ std::string q=w; gSinVbo=q.find("vbo")!=std::string::npos; gSinUni=q.find("uni")!=std::string::npos; gSinSimple=q.find("simple")!=std::string::npos; } if(o=="--gira") sscanf(w,"%d,%d,%d,%d",&gp,&g0,&g1,&gn); }
#ifndef __vita__
    if(pasos) sinEspera();
#endif
    if(!iniciar("Runner")) return 1; if(!gfx::iniciar()){ registro("[error] sin graficos\n"); cerrar(); return 1; } gfx::versionJuego=version(ruta); gfx::inicio(); double t=segundos(); if(!R.abrir(ruta,e)){ registro("[error] %s\n",e.c_str()); Mando m; for(int i=0;i<20&&cuadro(m);i++){ if(i<3) gfx::cartel("No puedo abrir los datos del juego","Copia la carpeta de Steam en ux0:data/fading","",-1); duerme(500); } cerrar(); return 1; } registro("[datos] abierto en %.2f s\n",segundos()-t);
#ifdef PERFIL
    perfil(false);
#endif
    gfx::prepara(); t=segundos(); recuperaPartidas();  ponAtajos(); R.globales(); registro("[vm] globales en %.2f s\n",segundos()-t); extra::iniciar(rec.ini!=0); gfx::cargaFin();
#ifdef __vita__
    hilo(vigia,2);
#endif
    if(const char* e=getenv("RM_RAMAS")) rama=e; for(const char* w=rama.c_str();*w;){ char z[160]=""; long long q=0; const char* f=strchr(w,','); if(sscanf(w,"%159s %lld",z,&q)==2) for(size_t i=0;i<R.D.cod.size();i++) if(R.D.cod[i].n==z) { ponRama((int)i,q); registro("[rama] sigo %s en el paso %lld\n",z,q); } if(!f) break; w=f+1; }
    if(precarga) preparaTodo(); double prepA=gPrepT; R.entrar(sala); Mando m; int64_t pausa=0; bool parado=false; double tAnt=segundos(); if(!regYa) registroAparte(); double uL=0,uD=0,uP=0,tl=0,td=0,tp=0,peorMs=0,tMed=segundos(); int lentos=0; int64_t i0=R.instr;
    
    // La pantalla va a 60 y el juego a su velocidad (R.fps: 30; 10 y 15 en la camara lenta). "acum" es la parte del paso ya
    // recorrida: al llegar a 1 se da un paso; entre pasos se repinta el ultimo a medio camino (gfx::repinta).
    double acum=1,atraso=0,tickAnt=segundos(); uint32_t pulsadoPend=0,mbPend=0; Mando mP; bool salir=false,dibujado=false; long long imagenes=0; int esperaMs=0; (void)esperaMs; static const bool fuerza=getenv("RM_SALTA")!=nullptr;
    auto foto=[&](const char* suf){ char z[40]; snprintf(z,40,"_%05d%s.bmp",(int)(R.pasos+pausa),suf); captura((std::string(cap?cap:"cap")+z).c_str()); };
    auto unPaso=[&](bool ver){ guiado(guion,(int)(R.pasos+pausa),m);
#ifdef VIVO
        vivo.pelea(m,(int)R.pasos);
#endif
#ifdef PERFIL
        if(!pf1){ pf0=pasos-600; pf1=pasos-1; } if(pf0!=pf1&&!pfOn&&R.pasos>=pf0&&R.pasos<pf1){ pfOn=true; perfil(false); } if(pfOn&&R.pasos>=pf1){ pfOn=false; pf0=1<<30; perfil(true); }
#endif
        if(gp&&R.pasos>=gp&&(R.pasos-gp)%gn==0){ int q=g0+(int)(R.pasos-gp)/gn; if(q>=g1){ salir=true; return; } R.irA=q; } if(!rec.paso((int)R.pasos)||!lug.paso((int)R.pasos)){ salir=true; return; } act.paso((int)R.pasos); if(gMideGl) reiniciaFun(); double a=segundos();
        // cambio de sala pendiente: GameMaker no dibuja la sala vieja y da ya el primer paso de la nueva en el mismo fotograma
        for(int seguidos=0;;seguidos++){ ponMando(m); pasoTemporizadores(); R.paso(); huella(); if(!mira.empty()) mirar(mira); for(auto& ll:llamadas) if(R.pasos==ll.prox){ ll.prox=ll.cada?R.pasos+ll.cada:-1; llamar(ll.q); } if(R.irA<0||R.fin||seguidos>=10) break; }
        double b=segundos(); uL+=b-a; tl+=b-a; gfx::espia=pasos&&R.pasos==espia; const bool salto=!ver||fuerza; if(salto){ gSalto=gfx::mudo=true; presentaJuego(); gfx::mudo=gSalto=false; gfx::corte(); if(!dibujado) return; } else { gfx::grabaIni(); presentaJuego(); gfx::grabaFin(); dibujado=true; } double c=segundos(); uD+=c-b; td+=c-b; rec.cuadro((int)R.pasos,b-a,c-b); lug.cuadro((int)R.pasos,b-a,c-b); };
    while(!R.fin&&!salir&&cuadro(m)){ double ahora=segundos(),ms=(ahora-tAnt)*1000; tAnt=ahora; if(ms>peorMs) peorMs=ms; if(ms>25){ lentos++; if(R.pasos>1) registro("[lento] paso %d sala %s: %.0f ms; logica %.0f, dibujo %.0f, espera %.0f; preparar codigo %.0f\n",(int)R.pasos,R.S.n.c_str(),ms,uL*1000,uD*1000,uP*1000,(gPrepT-prepA)*1000); informeDibujo(); if(gMideGl) informeFun(); } prepA=gPrepT; uL=uD=uP=0;
        // menu del port: el juego no avanza
#ifdef VIVO
        vivo.dir=vivoDir; if(!vivo.espera((int)(R.pasos+pausa),guion,cada,capDesde,rapidoHasta,[&]{ if(R.pasos) foto("a"); })) break;
#endif
        { Mando x=m; if(pasos) guiado(guion,(int)(R.pasos+pausa),x); if(extra::paso(x,ms)){ pausa++; presentaQuieto(!parado); parado=true; extra::dibuja(); if(cada&&(R.pasos+pausa)%cada==0) foto(""); presentar(); if(pasos&&pausa>20000) break; atraso=0; tickAnt=segundos(); pulsadoPend=0; continue; } if(!pasos) m=x; } parado=false;
        // Refrescos perdidos: el juego los recupera (si no, iria lento). Con pruebas en PC cada vuelta es un refresco exacto
        int n=1; atraso=std::max(-3.,std::min(4.,atraso+ms/(1000/59.94)-1));
#ifndef __vita__
        if(pasos) atraso=0;
#endif
        if(!extra::mitad()) atraso=std::min(atraso,0.); if(atraso>=1.2){ int q=(int)atraso; n+=q; atraso-=q; }
        // un toque corto entre dos pasos no se pierde
        pulsadoPend|=m.pulsado; mbPend|=m.mb; double r=std::min(1.,std::max(1.,R.fps)/60); acum+=r*n; int dar=(int)(acum+1e-6); acum=std::max(0.,acum-dar); if(dar>4) dar=4; if(R.pasos<rapidoHasta){ dar=1; acum=0; } bool paso=dar>0; if(paso){ mP=m; m.pulsado|=pulsadoPend; m.b|=pulsadoPend; m.mb|=mbPend; for(int i=0;i<dar&&!R.fin&&!salir;i++){ unPaso(i==dar-1&&R.pasos>=rapidoHasta); m.pulsado=0; } { float x=m.mx,y=m.my; m=mP; m.mx=x; m.my=y; } pulsadoPend=mbPend=0; } if(salir) break; if(R.pasos<rapidoHasta) continue;
        r=std::min(1.,std::max(1.,R.fps)/60); double tt=segundos(); bool media=dibujado&&gfx::repinta((float)std::min(1.,acum+r)); extra::dibuja(); double dd=segundos()-tt; uD+=dd; td+=dd; imagenes++;
        if(cada&&R.pasos%cada==0&&R.pasos>=capDesde) foto(paso&&r<1?"a":"b"); (void)media; if(pasos&&R.pasos>=pasos&&acum+r>=1-1e-6){ if(cap) captura(cap); break; }
#ifndef __vita__
        // monitores de mas de 60 Hz: el ritmo lo marca el reloj
        if(!pasos){ for(;;){ double q=segundos()-tickAnt; if(q>=1/60.5) break; duerme(q<1/60.5-.002?1:0); } tickAnt=segundos(); }
#endif
        tt=segundos(); presentar(); uP=segundos()-tt; tp+=uP; if(uP>.001&&atraso>0) atraso=0; /* si la pantalla ha hecho esperar, su cola esta llena: no se debe nada */
        static long long infAnt=0; if(paso&&R.pasos/300!=infAnt){ infAnt=R.pasos/300; static long long pMed=0,iMed=0; static gfx::Sesenta sMed; double h=segundos(),np=std::max(1.,(double)(R.pasos-pMed)); registro("[fps] %.1f imagenes/s, %.1f pasos/s (el juego pide %.0f), peor %.1f ms, %d de mas de 25 ms; %d repetidos en pantalla\n",(imagenes-iMed)/(h-tMed),(R.pasos-pMed)/(h-tMed),R.fps,peorMs,lentos,repetidos());
            auto& s=gfx::gSes; registro("[60] de %lld pasos, %lld intermedias, %lld cortes, %lld sin poder\n",s.pasos-sMed.pasos,s.medias-sMed.medias,s.cortes-sMed.cortes,s.fallos-sMed.fallos); sMed=s; registro("[tiempo] sala %s, %d instancias, por paso: logica %.2f + dibujo %.2f + espera %.2f ms, %d dibujos, %lld instr/paso\n",R.S.n.c_str(),(int)R.insts.size(),tl*1000/np,td*1000/np,tp*1000/np,gfx::gDib,(long long)((R.instr-i0)/np)); registro("[trozos] %d leidos en %.1f ms (peor %.1f), %d sueltos, %.1f MiB, pico %.1f\n",gfx::gCar.n,gfx::gCar.ms,gfx::gCar.peor,gfx::gCar.sueltos,gfx::memTex()/1048576.,gfx::memTrozos()/1048576.); gfx::gCar=gfx::Cargas(); if(gMideGl){ registro("[gl] enviar %.2f ms\n",gTGl*1000/np); gTGl=0; }
            if(R.pasos%3600>=900&&R.pasos%3600<1200&&!ar.empty()){ std::string z=memoria(); if(!z.empty()) registro("[mem] %s\n",z.c_str()); } tMed=h; pMed=R.pasos; iMed=imagenes; peorMs=0; lentos=0; tl=td=tp=0; i0=R.instr; } }
#ifdef PGO_GEN
    plat::pgoVuelca();
#endif
    finCompara();
    std::vector<std::pair<int,std::string>> f; for(auto& x:R.falta) f.push_back({x.second,x.first}); std::sort(f.rbegin(),f.rend()); if(pasos) for(auto& z:R.insts){ auto* i=(Inst*)z.b; registro("[inst] %s x=%.0f y=%.0f vis=%d act=%d prof=%.0f spr=%d\n",R.D.obj[i->o].n.c_str(),i->x,i->y,i->vis,i->activa,i->prof,i->spr); if(R.insts.size()>80) break; } registro("[gpu] %d dibujos, %d vertices, %d MiB de paginas\n",gfx::gDib,gfx::gVert,(int)(gfx::memTex()>>20)); { std::string z=memoria(); if(!z.empty()) registro("[mem] %s\n",z.c_str()); } registro("[resumen] sala %d %s, %d instancias, %lld pasos, %d avisos distintos\n",R.sala,R.S.n.c_str(),(int)R.insts.size(),(long long)R.pasos,(int)f.size()); for(size_t i=0;i<f.size()&&i<60;i++) registro("  %6d  %s\n",f[i].first,f[i].second.c_str()); fflush(stdout); vaciaPartidas(); sonidoFuera(); cerrar(); _Exit(0); }
