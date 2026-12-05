#ifndef JSON_HPP
#define JSON_HPP

// son seul objectif est d'updater les variables globales de consigne (cons) quand il reçoit un json. 

struct Command {
  bool avancer;       // pour que line fasse avancer ou reculer le robot, en angle, avancer = tourner dans le sens trigo
  bool line;
  float angle;        // en deg/s
  float dist;         // en cm
  float vit;          // en cm/s
  float accel;        // en cm/s²
};

// variable globale partagée avec tous les fichiers.
// initialisée dans le json.cpp selon ce que reçoit la liaison json (ici fausse liaison pour simplifier).
// volatile car lues dans l'isr. 

// on commande seulement en cm/s et cm/s² pour la vitesse et accélération pour avoir qu'un générateur de rampe générique
// c'est quand on reçoit la rampe dans le json qu'on convertis les deg/s en cm/s et idem accel. 
volatile extern Command cons;

// remplit les variables globales avec ce qu'a donné le json. 
void receive_json_fake(bool avancer, bool line,float angle_deg,float dist_cm,float vit_cm_s_ou_deg_s,float accel_cm_s2_ou_deg_s2);

#endif