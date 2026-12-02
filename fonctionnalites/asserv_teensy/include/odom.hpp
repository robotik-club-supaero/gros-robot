#ifndef ODOM_HPP
#define ODOM_HPP

// La seule utilité de odom.cpp est d'updater x,y, theta en permanence
// odom.cpp n'expose donc que son setup et sa loop pour pouvoir être lancés depuis main.cpp
// En effet, en arduino, il ne doit y avoir qu'un setup() et un loop() parmi tous les programmes et c'est dans le main.cpp

void odom_setup(void);
void odom_loop(void);

// Repère de physique classique :
// x est à l'horizontale, y à la verticale quand on regarde la table pour qu'elle soit plus haute que large. 
extern volatile float x; // (en cm) variable globale, initialisée dans odom.hpp
extern volatile float y; // (en cm) variable globale, initialisée dans odom.hpp
extern volatile float theta; // (en degres) variable globale, initialisée dans odom.hpp
extern volatile float x_point; // (en cm/s) variable globale, initialisée dans odom.hpp
extern volatile float y_point; // (en cm/s) variable globale, initialisée dans odom.hpp
extern volatile float theta_point; // (en degres/s) variable globale, initialisée dans odom.hpp

// Ces variables sont updatées lors de l'interruption qui permet de faire les calculs de l'odom donc elles sont volatiles
// Pour lire les variables volatiles, faire une copie locale protégée par noInterrupts() et interrupts() 
// afin qu'une interruption ne modifie pas theta pendant la lecture de x et y.

// Remarque : c'est odom qui expose au monde le x,y,theta car c'est lui qui les connait et les initialise. 
// Libre au reste du code de les utiliser. 
// main.cpp n'est qu'un chef d'orchestre. Ce n'est pas à lui de gérer x,y,theta. 
#endif