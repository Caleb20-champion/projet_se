#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "service.h"
#include "banker.h"

int process_client_step(Client *c, int client_id, BankerState *bk) {
    if (c == NULL || bk == NULL || c->remaining <= 0) {
        return 0;
    }

    int R = bk->R;
    int *req = malloc(R * sizeof(int));
    
    // STRATÉGIE SIMPLE : Demander 1 unité de chaque ressource nécessaire
    for (int r = 0; r < R; r++) {
        // Si on a encore besoin de cette ressource, on demande 1 unité
        if (bk->need[client_id * R + r] > 0) {
            req[r] = 1;
        } else {
            req[r] = 0;
        }
    }

    // Tentative de demande
    int ok = banker_request(bk, client_id, req);

    if (ok) {
        // SUCCÈS : Le client est servi
        c->remaining--;
        printf("    ✓ Client %d servi (%d→%d)\n", client_id, c->remaining+1, c->remaining);
        
        // Libération immédiate (simulation d'un service instantané)
        banker_release(bk, client_id, req);
    } else {
        printf("    ✗ Client %d bloqué\n", client_id);
    }

    free(req);
    return ok;
}