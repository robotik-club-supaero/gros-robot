#ifndef CONSTANTES_HPP
#define CONSTANTES_HPP

// pour le main
constexpr int PRINT_INTERVAL_MS = 100; //valable pour tous les bouts de code !
constexpr int ODRIVE_SEND_INTERVAL_MS = 200;
constexpr float INTERRUPT_INTERVAL_MICROS = 2000.0; // en microsec, toutes les 2 ms ie à 500 Hz
constexpr int PID_TOUS_LES_COMBIEN_D_ISR = 5; // donc fréquence de 100Hz pour le PID. 

// pour le debug
constexpr bool DEBUG_CMD_ODRIVE     = false;
constexpr bool DEBUG_ODOM           = true;
constexpr bool DEBUG_RAMPE          = false;

// Utilitaires
constexpr float DEG_VERS_RAD = M_PI / 180.0;
constexpr float RAD_VERS_DEG = 180.0 / M_PI;

// Odométrie du robot
// regarder la doc pour les régler. Les formules approximatives sont données ici. 
constexpr float TICKS_PAR_CM = 514.9039070749735;   // Formule : résolution encodeur / (pi * diamètre roue codeuse)
constexpr float ENTRAXE_CM   = 11.35;  // Distance entre les 2 roues codeuses (en cm)
constexpr float RATIO_G_D    = 1.0020293330873535;    // A ajuster, permet de prendre en compte qu'une roue soit un tout petit peu plus grande qu'une autre

// pour cmd_odrive, à régler en envoyant une vitesse donnée, et regarder que le x_point correspond bien. 
// si trop lent, diminuer le diamètre, sinon augmenter
constexpr float CM_PAR_TOUR_G = M_PI*5.5; // cm parcourus pour 1 tour de la roue de propulsion gauche
constexpr float CM_PAR_TOUR_D = M_PI*5.5; // cm parcourus pour 1 tour de la roue de propulsion droite
constexpr float ENTRAXE_ROUES_MOTRICE_CM = 16.0;// todo : à régler

// Constantes du PD distance
constexpr float KP_DIST = 3.0;
constexpr float KD_DIST = 0.00;

// Constantes du PD angle
constexpr float KP_ANGLE = 10.0;
constexpr float KD_ANGLE = 0.01;

#endif