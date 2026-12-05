#include <Arduino.h>
#include "asserv.hpp"

// inclusions privées nécessaires aux détails d'implémentation
#include <Encoder.h>
#include "pins.hpp"
#include "constantes.hpp"
#include "debug.hpp"
#include "json.hpp"

// ==============================================================================================================
// initialisation des variables extern (= partagées aux autres codes)
// Elles sont itinialisées seulement ici !
volatile float x = 0.0;      // en cm, extern
volatile float y = 0.0;      // en cm, extern
volatile float theta = 0.0;  // en degrés, extern
volatile float x_point = 0.0; // en cm/s, extern
volatile float y_point = 0.0; // en cm/s, extern
volatile float theta_point = 0.0; // en cm/s, extern

volatile float d_restante_th = 0.0; // extern, la distance théoriquement encore à parcourir sur la rampe actuelle (monde parfait, robot sans erreur)
volatile float d_parcouru_reel_ligne = 0.0; //extern 

volatile float angle_restant_th = 0.0; //extern

volatile float v_commande_odrive_d = 0.0;
volatile float v_commande_odrive_g = 0.0;

// ==============================================================================================================
// variables globales au fichier, non partagées au reste des programmes
// ces variables sont donc non externes
// On met un volatile dès que la variable est utilisée en dehors de seulement les boucles isr, par exemple pour print. 

// Pour fonctionnalité : odom
volatile float distG_tot = 0.0; // en cm
volatile float distD_tot = 0.0; // en cm
long ancienTicksG = 0;
long ancienTicksD = 0;


volatile float v_actuelle_th = 0.0; // interne en cm/s la vitesse théorique à laquelle on voudrait être en ce moment au vu de la rampe. 
volatile float v_reelle_ligne = 0.0; // interne
volatile float v_angle_actuelle_th = 0.0; // interne, en deg/s

// pour compter le nombre d'isr par seconde dans la asserv_loop et vérifier qu'elles se sont bien toutes faites
// en réalité on calcule le nombre d'isr depuis le dernier print
volatile int nb_isr = 0; 
long last_print_time = 0.0; 
// ==============================================================================================================


IntervalTimer interruptTimer; //timer qui fait l'interrupt 
// il appelle la fonction d'isr à fréquence fixe. 

/*Pour la librairie Encoder voir : 
https://www.pjrc.com/teensy/td_libs_Encoder.html

Les 2 signals de chaque encodeurs sont connectés à des pins qui ont la capacité d'interrupt car tous les pins DIGITAUX
de la Teensy 4.1 ont la capacité.

Il est dit dans la doc de ne pas utiliser softwareSerial car ça peut poser bloquer la boucle et donc ça rate des fronts montants des encodeurs.
*/ 

Encoder encGauche(encodeur_g_pin1, encodeur_g_pin2);
Encoder encDroit(encodeur_d_pin1, encodeur_d_pin2);


void odom_isr(){
  long ticksG = -encGauche.read();
  long ticksD = encDroit.read();

  // positif si le robot avance, négatif s'il recule
  long deltaTicksG = ticksG - ancienTicksG; 
  long deltaTicksD = ticksD - ancienTicksD;

  // Conversion en centimètres parcourus sur l'élément de parcours dl
  float distG = (float)deltaTicksG / TICKS_PAR_CM;
  float distD = ((float)deltaTicksD * RATIO_G_D) / TICKS_PAR_CM;
  
  // Chemin total parcouru par chaque roue
  distG_tot += distG;
  distD_tot += distD;

  // Calcul du déplacement linéaire et angulaire sur l'élément de parcours dl
  float deltaDistance = (distD + distG) / 2.0;
  float deltaTheta = RAD_VERS_DEG * (distD - distG) / ENTRAXE_CM;
  float dx = deltaDistance * cos(theta*DEG_VERS_RAD);
  float dy = deltaDistance * sin(theta*DEG_VERS_RAD);
  
  // Mise à jour de la position.
  // Hypothèse sous jacente : 
  // On suppose que pendant un très court instant, le robot avance tout droit selon son orientation actuelle (theta),
  // puis tourne sur lui-même de deltaTheta. D'où le fait qu'on fasse les calculs avec l'ancien theta. 
  
  x     += dx;
  y     += dy;
  theta += deltaTheta;
  d_parcouru_reel_ligne += deltaDistance;
  v_reelle_ligne += deltaDistance * 1000000.0 / INTERRUPT_INTERVAL_MICROS;
  
  x_point = dx * 1000000.0 / INTERRUPT_INTERVAL_MICROS;
  y_point = dy * 1000000.0 / INTERRUPT_INTERVAL_MICROS;
  theta_point = deltaTheta * 1000000.0 / INTERRUPT_INTERVAL_MICROS;

  // pour garder theta entre -180 et +180
  while (theta > 180.0)  theta -= 360.0;
  while (theta < -180.0) theta += 360.0;

  // on mets les anciens ticks à ceux courants pour la boucle suivante
  ancienTicksG = ticksG;
  ancienTicksD = ticksD;
}

// regarder la doc pour comprendre les formules
// tout est commandé en cm/s et cm/s², même les rampes angulaires. la conversion est effectuée par json.cpp
void rampe_isr(){
  float d_stop; // pour s'arrêter à 0 depuis vitesse v_actuelle_th
  float d_transition; // pour passer de la vitesse actuelle théorique à une nouvelle de consigne (inférieure)
  if (cons.accel != 0){ // pour éviter de diviser par 0
    d_stop = v_actuelle_th*v_actuelle_th / (2 * cons.accel);
    d_transition = (v_actuelle_th * v_actuelle_th - cons.vit*cons.vit)/ (2 * cons.accel); 
  }
  else{
    d_stop = 0.0; // valeurs arbitraires mais bon normalement c'est pas censé arriver. 
    d_transition = 0.0;
  }
  
   
  float delta_v_boucle_actuelle = cons.accel * INTERRUPT_INTERVAL_MICROS/1000000.0; // on convertis en secondes. 

  d_restante_th = d_restante_th - v_actuelle_th * INTERRUPT_INTERVAL_MICROS/1000000.0;
  // cas A : accélération normale (départ ou accélération vers cons.accel)
  if ((v_actuelle_th<cons.vit)&&(d_restante_th > d_stop)){
    v_actuelle_th = min(v_actuelle_th + delta_v_boucle_actuelle, cons.vit);
  }
  // cas B : vitesse de croisière (palier constant)
  else if ((v_actuelle_th == cons.vit)&&(d_restante_th > d_stop)){
    // on fait rien !
  }
  // cas C : décélération finale
  else if (d_restante_th <= d_stop){
    v_actuelle_th = max(v_actuelle_th - delta_v_boucle_actuelle, 0.0);
    
    
    // autre formule :  sqrt(2 * cons.accel * d_restante_th);
    // l'autre formule proposée en commentaire est aussi valable mais plus compliquée à comprendre car il faut faire les calculs physiques. 
    // je préfère celle du haut car elle évite aussi d'avoir une racine d'un négatif si on dépasse l'objectif et qu'on se 
    // retrouve avec une d_restante_th négative. 
    
  }
  // cas particulier : sur-régime, réduction de vitesse en cours de route
  // sous cas C1 : trop tard pour atteindre le nouveau cons.vit -> on s'arrête à l'accel max -> cf cas C

  // sous cas C2 : on a le temps de ralentir vers le nouveau cons.vit
  else if (d_restante_th > d_transition + d_stop){
    v_actuelle_th = max(v_actuelle_th - delta_v_boucle_actuelle, cons.vit);
    // une fois la vitesse de croisière atteinte, on repassera dans le cas B. 
  }
};


float pid_dist_isr(){
  float erreur = (cons.dist - d_restante_th) - d_parcouru_reel_ligne;
  // pour le dérivateur, au lieu de dériver l'erreur, on prend l'erreur en vitesse ce qui est pareil physiquement
  // Mais c'est mieux de prendre l'erreur en vitesse cf documentation
  float erreur_en_vitesse = v_actuelle_th - v_reelle_ligne;

  return KP_DIST * erreur + KD_DIST * erreur_en_vitesse;
}

float pid_angle_isr(){
  float erreur_angle = (cons.angle - angle_restant_th) - theta;
  // on convertit theta et theta_point qui sont en deg et deg/s en cm et cm/s
  float erreur_angle_cm = erreur_angle * DEG_VERS_RAD * ENTRAXE_ROUES_MOTRICE_CM/2.0;
  float erreur_angle_en_cm_s =  v_actuelle_th - theta_point * DEG_VERS_RAD * ENTRAXE_ROUES_MOTRICE_CM/2.0; 
  
  return KP_ANGLE * erreur_angle_cm + KD_ANGLE * erreur_angle_en_cm_s;
}

void isr(){
  // à l'intérieur de cette boucle, le temps est figé. 
  // Pas besoin de mettre noInterrupts() et interrupts() pour lire des variables (même globales) ici car le temps est figé et personne ne peut nous interrompre. 
  odom_isr();
  rampe_isr();
  if (nb_isr % PID_TOUS_LES_COMBIEN_D_ISR == 0){
    float v_correction_angle = pid_angle_isr();
    float v_correction_dist = pid_dist_isr();
    v_commande_odrive_g = v_actuelle_th + v_correction_dist - v_correction_angle;
    v_commande_odrive_d = v_actuelle_th + v_correction_dist + v_correction_angle;
  }
  nb_isr++; // pour compter le nombre d'isr qui passent vraiment 
}

void asserv_setup(){
  // pour setup l'odom
  ancienTicksG = -encGauche.read();
  ancienTicksD = encDroit.read();
  
  // pour pouvoir surveiller que les isr se déroulent à interval de temps fixe. 
  last_print_time=millis();

  // c'est ici qu'on démarre réellement le timer matériel. à partir d'ici il se lance automatiquement tous les INTERRUPT_INTERVAL_MICROS
  interruptTimer.begin(isr, INTERRUPT_INTERVAL_MICROS);
}

// permet de faire les prints qui doivent rester en dehors de l'ISR. 
void asserv_loop() {
  if (print_wanted) {
    noInterrupts();
    float copie_x = x;
    float copie_y = y;
    float copie_theta = theta;
    float copie_x_point = x_point;
    float copie_y_point = y_point;
    float copie_theta_point = theta_point;
    float copie_distG_tot = distG_tot;
    float copie_distD_tot = distD_tot;
    float copie_d_restante_th = d_restante_th;
    float copie_v_actuelle_th = v_actuelle_th;

    float copie_v_commande_odrive_g = v_commande_odrive_g;
    float copie_v_commande_odrive_d = v_commande_odrive_d;

    int copie_nb_isr = nb_isr;
    nb_isr = 0;
    interrupts();

    float nb_isr_moy =  (float) copie_nb_isr * 1000 / (millis() - last_print_time);
    last_print_time=millis();
    // Affichage pour debug
    if(DEBUG_ODOM){
      Serial.print("distG_tot: "); Serial.print(copie_distG_tot);
      Serial.print("|distD_tot: "); Serial.print(copie_distD_tot);
      Serial.print("\t x: "); Serial.print(copie_x);
      Serial.print("\t y: "); Serial.print(copie_y);
      Serial.print("\t theta: "); Serial.print(copie_theta);
      Serial.print("\t x_point: "); Serial.print(copie_x_point);
      Serial.print("\t y_point: "); Serial.print(copie_y_point);
      Serial.println("\t theta_point: "); Serial.print(copie_theta_point);
    }
    if (DEBUG_RAMPE){
      Serial.print("\t v_cmd_odrive_g: "); Serial.print(copie_v_commande_odrive_g);
      Serial.print("\t v_cmd_odrive_d: "); Serial.print(copie_v_commande_odrive_d);
      Serial.print("\t d_restante_th: "); Serial.print(copie_d_restante_th);
      Serial.print("\t cons.dist: "); Serial.print(cons.dist);
      Serial.print("\t v_actuelle_th: "); Serial.print(copie_v_actuelle_th);
      Serial.print("\t cons.vit: "); Serial.print(cons.vit);
      Serial.print("\t cons.accel: "); Serial.print(cons.accel);
      
    }
    
    Serial.print("|nb_isr_moy: "); Serial.print(nb_isr_moy); // en réalité on calcule le nombre d'isr depuis le dernier print
    Serial.println();
  }
}