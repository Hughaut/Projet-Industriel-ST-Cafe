/**
  ******************************************************************************
  * @file    detection_cafe.cpp
  * @brief   Algorithme de detection du niveau de stock de cafe
  *          (valide en simulation sur PC avant integration)
  ******************************************************************************
  */
#include "detection_cafe.h"
#include <math.h>

/* ---- Etat de l'algorithme (ce dont il se "souvient" entre 2 lectures) ---- */
static float dernierPoids   = 0.0f;   // poids de la lecture precedente
static int   compteurStable = 0;      // nb de lectures stables d'affilee
static int   nbSachets      = -1;     // dernier nb de sachets valide (-1 = inconnu)
static bool  alerteEnCours  = false;  // true si l'alerte a deja ete envoyee

Decision traiterMesure(float poids)
{
    // 1) Un poids negatif n'a pas de sens (petite derive de la tare) -> 0
    if (poids < 0.0f) {
        poids = 0.0f;
    }

    // 2) Le poids est-il stable ? On le compare a la lecture precedente.
    if (fabsf(poids - dernierPoids) <= TOLERANCE_STABILITE) {
        compteurStable++;
    } else {
        compteurStable = 0;   // ca bouge : on recommence a compter
    }
    dernierPoids = poids;

    // Tant que le poids n'est pas stable assez longtemps, on ne decide rien
    if (compteurStable < NB_LECTURES_STABLES) {
        return RIEN;
    }

    // 3) Poids stable : on le convertit en nombre de sachets (arrondi)
    nbSachets = (int)(poids / POIDS_SACHET + 0.5f);

    // 4) Hysteresis : alerte une seule fois, rearmement apres recharge
    if (!alerteEnCours && nbSachets <= SEUIL_ALERTE) {
        alerteEnCours = true;
        return ENVOYER_ALERTE;
    }
    if (alerteEnCours && nbSachets >= SEUIL_REARMEMENT) {
        alerteEnCours = false;
        return FIN_ALERTE;
    }
    return RIEN;
}

int getNbSachets(void)
{
    return nbSachets;
}

bool isAlerteEnCours(void)
{
    return alerteEnCours;
}
