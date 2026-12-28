#pragma once
#include <string>
#include <unordered_map>
// Una letra de una fuente: trozo (x,y,w,h) de la lamina tex, avance y desplazamiento. dw/dh: tamano en el juego si no es el del trozo
struct Gl{ double x,y,w,h,av,of,oy; int tex; double dw=0,dh=0; };
namespace letras {
int cuantas(); std::string nombre(int i); void elige(int i);
const Gl* cambia(int fuente,int c,const std::unordered_map<int,Gl>& orig);   // null: se dibuja la del juego
}
