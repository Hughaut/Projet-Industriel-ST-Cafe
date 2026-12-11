/**
  ******************************************************************************
  * @file    detection_cafe.h
  * @brief   Algorithme de detection du niveau de stock de cafe
  *
  * A appeler a chaque nouvelle lecture de la balance avec traiterMesure().
  * L'algorithme attend que le poids soit stable, le convertit en nombre
  * de sachets, et signale l'alerte une seule fois (hysteresis).
  ******************************************************************************
  */
#ifndef DETECTION_CAFE_H
#define DETECTION_CAFE_H

/* ---- Parametres de l'algorithme (a ajuster avec les vraies mesures) ---- */
#define POIDS_SACHET          10.0f  // poids d'un sachet en grammes (provisoire)
#define TOLERANCE_STABILITE    2.0f  // variation max (g) entre 2 lectures pour dire "stable"
#define NB_LECTURES_STABLES       4  // nb de lectures stables d'affilee (4 x 500 ms = 2 s)
#define SEUIL_ALERTE              2  // alerte si nb de sachets <= ce seuil
#define SEUIL_REARMEMENT          4  // l'alerte se rearme si nb de sachets >= ce seuil

/* ---- Ce que l'algorithme demande au reste du programme de faire ---- */
enum Decision {
    RIEN,            // rien de nouveau
    ENVOYER_ALERTE,  // le stock vient de passer sous le seuil
    FIN_ALERTE       // la balance vient d'etre rechargee
};

/* ---- Fonctions ---- */
Decision traiterMesure(float poids);  // a appeler a chaque lecture
int      getNbSachets(void);          // dernier nb de sachets valide (-1 = inconnu)
bool     isAlerteEnCours(void);       // true si l'alerte est active

#endif /* DETECTION_CAFE_H */
