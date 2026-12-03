#ifndef JSON_HPP
#define JSON_HPP

// son seul objectif est d'updater les variables globales d_cons, v_cons, a_cons quand il reçoit un json. 

// variables globales partagées avec tous les fichiers.
// initialisées dans le json.cpp selon ce que reçoit la liaison json (ici fausse liaison pour simplifier).
// volatile car lues dans l'isr. 
volatile extern float d_cons; // en cm
volatile extern float v_cons; // en cm/s
volatile extern float a_cons; // en cm/s²

// remplit les variables globales avec ce qu'a donné le json. 
void receive_json_fake(float dist, float vit, float accel);

#endif