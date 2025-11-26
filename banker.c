#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "banker.h"

/* Macro d’indexation plate */
static inline int IDX(BankerState *bk, int i, int r) {
    return i * bk->R + r;
}

/***************************************
 * INITIALISATION ET LIBÉRATION
 ***************************************/

BankerState *banker_init(int n, int R, int *total_resources) {
    if (n <= 0 || R <= 0 || !total_resources) return NULL;

    BankerState *bk = malloc(sizeof(BankerState));
    if (!bk) return NULL;

    bk->n = n;
    bk->R = R;

    bk->available = calloc(R, sizeof(int));
    bk->alloc     = calloc(n * R, sizeof(int));
    bk->need      = calloc(n * R, sizeof(int));
    bk->max       = calloc(n * R, sizeof(int));
    bk->active    = calloc(n, sizeof(int));

    // Vérification de toutes les allocations
    if (!bk->available || !bk->alloc || !bk->need || !bk->max || !bk->active) {
        banker_free(bk);
        return NULL;
    }

    /* Disponibles = ressources totales */
    for (int r = 0; r < R; r++) {
        bk->available[r] = total_resources[r];
    }

    /* Initialisation à zéro */
    memset(bk->alloc, 0, n * R * sizeof(int));
    memset(bk->need, 0, n * R * sizeof(int));
    memset(bk->max, 0, n * R * sizeof(int));
    memset(bk->active, 0, n * sizeof(int));

    return bk;
}

void banker_free(BankerState *bk) {
    if (!bk) return;
    free(bk->available);
    free(bk->alloc);
    free(bk->need);
    free(bk->max);
    free(bk->active);
    free(bk);
}

void banker_update_need(BankerState *bk) {
    if (!bk) return;
    for (int i = 0; i < bk->n; i++) {
        for (int r = 0; r < bk->R; r++) {
            int idx = IDX(bk, i, r);
            bk->need[idx] = bk->max[idx] - bk->alloc[idx];
            if (bk->need[idx] < 0) bk->need[idx] = 0; // Sécurité
        }
    }
}

/***************************************
 *       ALGORITHME DE SÉCURITÉ
 ***************************************/

int banker_is_safe(BankerState *bk) {
    if (!bk) return 0;

    int *work = malloc(sizeof(int) * bk->R);
    int *finish = calloc(bk->n, sizeof(int));
    
    if (!work || !finish) {
        free(work);
        free(finish);
        return 0;
    }

    /* Copie du disponible */
    for (int r = 0; r < bk->R; r++) {
        work[r] = bk->available[r];
    }

    int changed = 1;
    while (changed) {
        changed = 0;
        for (int i = 0; i < bk->n; i++) {
            // Ignorer les clients inactifs ou déjà terminés
            if (!bk->active[i] || finish[i]) continue;

            int ok = 1;
            /* Vérifie si ce client peut terminer */
            for (int r = 0; r < bk->R; r++) {
                if (bk->need[IDX(bk, i, r)] > work[r]) {
                    ok = 0;
                    break;
                }
            }

            if (ok) {
                finish[i] = 1;
                changed = 1;
                /* Simule la libération future */
                for (int r = 0; r < bk->R; r++) {
                    work[r] += bk->alloc[IDX(bk, i, r)];
                }
            }
        }
    }

    /* Vérification que tous les clients actifs peuvent terminer */
    int safe = 1;
    for (int i = 0; i < bk->n; i++) {
        if (bk->active[i] && !finish[i]) {
            safe = 0;
            break;
        }
    }

    free(work);
    free(finish);
    return safe;
}

/***************************************
 *          REQUEST (DEMANDE)
 ***************************************/

int banker_request(BankerState *bk, int i, int *req) {
    if (!bk || !req || i < 0 || i >= bk->n) return -1;
    
    // CORRECTION: Vérifier le bon client
    if (!bk->active[i]) return -1;  // ← CORRIGÉ: [i] au lieu de [0]

    /* Vérification statique : demandes valides */
    for (int r = 0; r < bk->R; r++) {
        int idx = IDX(bk, i, r);

        if (req[r] < 0) return -1;

        if (req[r] > bk->need[idx]) {
            return -1; /* demande invalide */
        }

        if (req[r] > bk->available[r]) {
            return 0; /* pas assez disponible */
        }
    }

    /* Application provisoire */
    for (int r = 0; r < bk->R; r++) {
        int idx = IDX(bk, i, r);
        bk->available[r] -= req[r];
        bk->alloc[idx]   += req[r];
        bk->need[idx]    -= req[r];
    }

    /* Vérification sécurité */
    if (banker_is_safe(bk)) {
        return 1;
    }

    /* Sinon → rollback */
    for (int r = 0; r < bk->R; r++) {
        int idx = IDX(bk, i, r);
        bk->available[r] += req[r];
        bk->alloc[idx]   -= req[r];
        bk->need[idx]    += req[r];
    }

    return 0;
}

/***************************************
 *          LIBERATION
 ***************************************/

void banker_release(BankerState *bk, int i, int *rel) {
    if (!bk || !rel || i < 0 || i >= bk->n) return;

    for (int r = 0; r < bk->R; r++) {
        int idx = IDX(bk, i, r);
        int give = rel[r];

        if (give < 0) continue;

        if (give > bk->alloc[idx]) {
            give = bk->alloc[idx];
        }

        bk->alloc[idx] -= give;
        bk->available[r] += give;
    }
    
    // Mettre à jour les besoins après libération
    banker_update_need(bk);
}

/***************************************
 *     DÉTECTION D'INTERBLOCAGES
 ***************************************/

int banker_detect_deadlock(BankerState *bk) {
    if (!bk) return 0;
    return banker_is_safe(bk) ? 0 : 1;
}

/**************************************
 * API UTILITAIRES
 **************************************/
 
int banker_set_max(BankerState *bk, int i, int *max_vec) {
    if (!bk || !max_vec || i < 0 || i >= bk->n) return -1;
    
    for (int r = 0; r < bk->R; r++) {
        int value = max_vec[r] < 0 ? 0 : max_vec[r];
        bk->max[IDX(bk, i, r)] = value;
    }
    
    banker_update_need(bk);
    return 0;
}

int banker_set_active(BankerState *bk, int i, int val) {
    if (!bk || i < 0 || i >= bk->n) return -1;
    bk->active[i] = val ? 1 : 0;
    return 0;
}

void banker_print_state(BankerState *bk) {
    if (!bk) return;
    
    printf("==== BANKER STATE ===\n");
    printf("Available: ");
    for (int r = 0; r < bk->R; r++) {
        printf("%d ", bk->available[r]);
    }
    printf("\n");
    
    for (int i = 0; i < bk->n; i++) {
        printf("Client %d (active=%d) max: ", i, bk->active[i]);
        for (int r = 0; r < bk->R; r++) {
            printf("%d ", bk->max[IDX(bk, i, r)]);
        }
        printf("alloc: ");
        for (int r = 0; r < bk->R; r++) {
            printf("%d ", bk->alloc[IDX(bk, i, r)]);
        }
        printf("need: ");
        for (int r = 0; r < bk->R; r++) {
            printf("%d ", bk->need[IDX(bk, i, r)]);
        }
        printf("\n");
    }
    printf("=====================\n");
}