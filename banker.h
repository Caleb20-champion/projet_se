#ifndef BANKER_H
#define BANKER_H

#include <stdio.h>  // AJOUTÉ pour printf dans banker_print_state

/*
 * Implémentation de l'algorithme du banquier
 * pour la simulation d'un système de ressources
 * (ex : argent disponible, caissiers, etc.).
 *
 * Le banquier garantit :
 *   → aucun interblocage
 *   → allocations sûres
 *   → possibilité d'accords partiels (géré ailleurs)
 *
 * Les matrices sont plates (1D) :
 *   index(i,r) = i * R + r
 */

typedef struct BankerState {
    int n;          // nombre total de clients
    int R;          // nombre de types de ressources

    int *available; // available[r] : ressources libres
    int *alloc;     // alloc[i*R+r] : ressources allouées
    int *need;      // need[i*R+r]  : besoin restant
    int *max;       // max[i*R+r]   : besoin maximal

    int *active;    // active[i] : 0 = client non-present, 1 = présent/à considérer
} BankerState;

/* Allocation / libération des structures */
BankerState *banker_init(int n, int R, int *total_resources);
void banker_free(BankerState *bk);

/* Mise à jour de need = max - alloc */
void banker_update_need(BankerState *bk);

/* Vérification état sûr (ne considère que les clients actifs) */
int banker_is_safe(BankerState *bk);

/* Demande de ressources par le client i :
 * -1 = erreur (paramètres invalides)
 *  0 = refus (unsafe)
 *  1 = accord
 */
int banker_request(BankerState *bk, int i, int *req);

/* Libération de ressources (le client i libère la rel[r]) */
void banker_release(BankerState *bk, int i, int *rel);

/* Détection d'interblocage : 1 = deadlock, 0 = pas de deadlock */
int banker_detect_deadlock(BankerState *bk);

/* API utilitaires */
int banker_set_max(BankerState *bk, int i, int *max_vec);
int banker_set_active(BankerState *bk, int i, int val);
void banker_print_state(BankerState *bk);

#endif /* BANKER_H */