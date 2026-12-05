#ifndef ASSERV_HPP
#define ASSERV_HPP
/*Tout l'asservissement est mis dans un seul code qui comprends 3 fonctionnalités
- l'odom
- la génération des rampes
- les 2 PID (angle et position)
Tout est mis dans un même fichier pour simplifier la gestion des variables (internes/externes/volatiles ou pas) et des sections critiques
En effet, on va utiliser qu'un seul timer matériel pour pouvoir figer le temps et faire tous les calculs les uns à la suite
des autres. Cela permet d'avoir une grande précision et évite d'avoir des problèmes de concurrence si on a plusieurs interruptions en parallèle.
*/

// le code prend en entrée une consigne fournies de manière publique à tous les codes par json.cpp (ici un faux pour simplifier). 
// il fournit en sortie les variables suivantes, nécessaire au haut niveau pour leurs décisions.
// Ces variables sont updatées lors de l'interruption et seront utilisée par d'autres codes donc on les mets en volatile. 
// Pour lire les variables volatiles, faire une copie locale protégée par noInterrupts() et interrupts() 
// afin qu'une interruption ne modifie pas theta pendant la lecture de x et y par exemple. 


// Repère de physique classique :
// x est à l'horizontale, y à la verticale quand on regarde la table pour qu'elle soit plus haute que large. 
extern volatile float x; // (en cm) variable globale, initialisée dans asserv.hpp
extern volatile float y; // (en cm) variable globale, initialisée dans asserv.hpp
extern volatile float theta; // (en degres) variable globale, initialisée dans asserv.hpp
extern volatile float x_point; // (en cm/s) variable globale, initialisée dans asserv.hpp
extern volatile float y_point; // (en cm/s) variable globale, initialisée dans asserv.hpp
extern volatile float theta_point; // (en degres/s) variable globale, initialisée dans asserv.hpp

extern volatile float d_restante_th;
extern volatile float d_parcouru_reel_ligne;

extern volatile float angle_restant_th;

extern volatile float v_commande_odrive_d;
extern volatile float v_commande_odrive_g;

void asserv_setup(void);
void asserv_loop(void);

#endif