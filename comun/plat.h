// Capa minima de plataforma: ventana, mando, sonido y triangulos. PC = SDL2 + OpenGL; Vita = vitaGL.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace plat {
enum Boton : uint32_t { ARR=1, ABA=2, IZQ=4, DER=8, CRUZ=16, CIRC=32, CUAD=64, TRI=128, BOT_L=256, BOT_R=512, START=1024, SELECT=2048, GAT_L=4096, GAT_R=8192 };
struct Mando { uint32_t b=0, pulsado=0; float lx=0, ly=0, rx=0, ry=0; float mx=480, my=272; uint32_t mb=0; };   // raton en 960x544; en la Vita, el panel delantero
struct Vert { float x,y,u,v; uint8_t r,g,b,a; };
bool iniciar(const char* titulo);
bool cuadro(Mando& m);                      // lee entrada; false = salir
void presentar(); int repetidos(); // refrescos de pantalla sin imagen nueva desde la ultima pregunta (solo Vita)
void cerrar();
void sinEspera();                           // pruebas: sin esperar a la pantalla
double segundos();
void limpiar(float r,float g,float b);
unsigned textura(int w,int h,const uint8_t* rgba,bool suave=false);
void borrarTextura(unsigned t);
void triangulos(const Vert* v,int n,unsigned tex);   // coordenadas 960x544; tex 0 = color liso
// Hilos y candado propios: en la Vita los de la biblioteca estandar no son de fiar
void hilo(void(*f)(),int nucleo); void duerme(int ms); void pgoVuelca(); // solo en la compilacion que toma medidas
struct Cerrojo{ void* p; Cerrojo(); void lock(); void unlock(); };
void sonido(void(*mezcla)(int16_t* estereo,int cuadros));  // 48 kHz
// Archivos durante el juego: partida, sonido e imagenes los usan desde hilos distintos. En la Vita van directos al sistema
// (fopen de newlib no aguanta varios hilos) y de uno en uno (Vita3K se cerraba al coincidir dos).
struct Fich; Fich* abreF(const char* ruta,const char* modo); size_t leeF(void* p,size_t s,size_t n,Fich* f); size_t escribeF(const void* p,size_t s,size_t n,Fich* f); int vaF(Fich* f,long d,int desde); long dondeF(Fich* f); int cierraF(Fich* f); int borraF(const char* r); int cambiaF(const char* a,const char* b);
std::string recurso(const char* nombre);    // archivo que viaja con el programa
std::string guardado(const char* nombre);   // archivo de partida
std::string partida(const char* nombre);    // partidas y ajustes: carpeta propia, nunca encima de los originales
bool pruebas();                              // VPK de pruebas (lleva pruebas.txt); en PC siempre
std::vector<std::string> lista(const std::string& carpeta);   // nombres de los archivos
std::string nucleos();                       // carga de cada nucleo desde la llamada anterior
void carpeta(const std::string& ruta);      // crea la carpeta y las que falten
void ponTactil(int modo);                   // gatillos L2/R2: 0 no, 1 panel trasero solo arriba, 2 trasero entero, 3 pantalla
std::string memoria();                      // RAM, VRAM y sonido, para el registro
bool captura(const char* bmp);              // solo PC
void registro(const char* fmt,...);
void registroAparte();                       // desde aqui el registro se escribe desde otro hilo (escribir en la tarjeta para el juego ~15 ms por linea)
}
