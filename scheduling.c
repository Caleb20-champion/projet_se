#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include "scheduling.h"
#include "service.h"
#include "banker.h"

/* ==========================
   UTILITAIRES COMMUNS
   ========================== */

// Vérification d'allocation sécurisée
static void* safe_malloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr == NULL) {
        fprintf(stderr, "Erreur: Échec d'allocation mémoire dans scheduling.c\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

// Vérifie si tous les clients ont terminé
static int all_done(Client *c, int n) {
    for (int i = 0; i < n; i++)
        if (c[i].remaining > 0)
            return 0;
    return 1;
}

// Met à jour la liste des clients prêts
static void update_ready_list(int time, Client *clients, int n, int *ready, BankerState *bk) {
    for (int i = 0; i < n; i++) {
        if (clients[i].arrival <= time && clients[i].remaining > 0) {
            ready[i] = banker_request(bk, i, bk->need + i * bk->R) ? 1 : 0;
        } else {
            ready[i] = 0;
        }
    }
}

// Calcule les métriques pour un client
static void calculate_client_metrics(Client *client, int completion_time) {
    client->completion = completion_time;
    client->turnaround = client->completion - client->arrival;
    client->waiting = client->start - client->arrival;
    if (client->waiting < 0) client->waiting = 0;
}

/* ==========================
   FCFS
   ========================== */
void simulate_fcfs(Client *clients, int n, int K, BankerState *bk) {
    int time = 0;
    int *ready = safe_malloc(n * sizeof(int));
    int *server = safe_malloc(K * sizeof(int));
    
    for (int i = 0; i < K; i++) server[i] = -1;
    memset(ready, 0, n * sizeof(int));

    printf("Début simulation FCFS avec %d clients et %d caissiers\n", n, K);

    while (!all_done(clients, n)) {
        update_ready_list(time, clients, n, ready, bk);

        // Assigner les clients prêts aux caissiers libres
        for (int s = 0; s < K; s++) {
            if (server[s] != -1) continue;
            
            for (int i = 0; i < n; i++) {
                if (ready[i] && clients[i].start == -1) {
                    server[s] = i;
                    clients[i].start = time;
                    printf("Time %d: Client %d assigné au caissier %d\n", time, i, s);
                    break;
                }
            }
        }

        // Service pour chaque caissier
        for (int s = 0; s < K; s++) {
            int client_id = server[s];
            if (client_id == -1) continue;

            int ok = process_client_step(&clients[client_id], client_id, bk);

            if (ok && clients[client_id].remaining == 0) {
                calculate_client_metrics(&clients[client_id], time + 1);
                printf("Time %d: Client %d terminé (service: %d, attente: %d)\n", 
                       time, client_id, clients[client_id].service, clients[client_id].waiting);
                server[s] = -1;
            } else if (!ok) {
                printf("Time %d: Client %d bloqué - ressources insuffisantes\n", time, client_id);
                server[s] = -1;
            }
        }

        time++;
        
        // Sécurité pour éviter les boucles infinies
        if (time > 1000) {
            fprintf(stderr, "Erreur: Temps de simulation trop long\n");
            break;
        }
    }

    free(ready);
    free(server);
    printf("Simulation FCFS terminée en %d unités de temps\n", time);
}

/* ==========================
   SJF
   ========================== */
void simulate_sjf(Client *clients, int n, int K, BankerState *bk) {
    int time = 0;
    int *server = safe_malloc(K * sizeof(int));
    for (int s = 0; s < K; s++) server[s] = -1;

    printf("Début simulation SJF avec %d clients et %d caissiers\n", n, K);

    while (!all_done(clients, n)) {
        // Assigner les clients selon durée la plus courte
        for (int s = 0; s < K; s++) {
            if (server[s] != -1) continue;

            int best_client = -1;
            int best_service = INT_MAX;

            for (int i = 0; i < n; i++) {
                if (clients[i].arrival <= time && clients[i].remaining > 0 && 
                    clients[i].start == -1 && banker_request(bk, i, bk->need + i * bk->R)) {
                    
                    if (clients[i].service < best_service) {
                        best_service = clients[i].service;
                        best_client = i;
                    }
                }
            }

            if (best_client != -1) {
                server[s] = best_client;
                clients[best_client].start = time;
                printf("Time %d: Client %d (service=%d) assigné au caissier %d\n", 
                       time, best_client, best_service, s);
            }
        }

        // Service pour chaque caissier
        for (int s = 0; s < K; s++) {
            int client_id = server[s];
            if (client_id == -1) continue;

            int ok = process_client_step(&clients[client_id], client_id, bk);

            if (ok && clients[client_id].remaining == 0) {
                calculate_client_metrics(&clients[client_id], time + 1);
                printf("Time %d: Client %d terminé\n", time, client_id);
                server[s] = -1;
            } else if (!ok) {
                server[s] = -1;
            }
        }

        time++;
        
        if (time > 1000) {
            fprintf(stderr, "Erreur: Temps de simulation trop long\n");
            break;
        }
    }

    free(server);
    printf("Simulation SJF terminée en %d unités de temps\n", time);
}

/* ==========================
   ROUND ROBIN
   ========================== */
void simulate_rr(Client *clients, int n, int K, int quantum, BankerState *bk) {
    int time = 0;
    int *server = safe_malloc(K * sizeof(int));
    int *remaining_q = safe_malloc(K * sizeof(int));
    
    for (int s = 0; s < K; s++) {
        server[s] = -1;
        remaining_q[s] = quantum;
    }

    printf("Début simulation Round Robin (quantum=%d) avec %d clients et %d caissiers\n", 
           quantum, n, K);

    while (!all_done(clients, n)) {
        // Assigner les clients prêts aux caissiers libres
        for (int s = 0; s < K; s++) {
            if (server[s] == -1) {
                for (int i = 0; i < n; i++) {
                    if (clients[i].arrival <= time && clients[i].remaining > 0 && 
                        banker_request(bk, i, bk->need + i * bk->R)) {
                        
                        server[s] = i;
                        if (clients[i].start == -1) {
                            clients[i].start = time;
                        }
                        remaining_q[s] = quantum;
                        printf("Time %d: Client %d assigné au caissier %d (quantum reset)\n", 
                               time, i, s);
                        break;
                    }
                }
            }
        }

        // Service pour chaque caissier
        for (int s = 0; s < K; s++) {
            int client_id = server[s];
            if (client_id == -1) continue;

            int ok = process_client_step(&clients[client_id], client_id, bk);
            if (ok) remaining_q[s]--;

            if (clients[client_id].remaining == 0) {
                calculate_client_metrics(&clients[client_id], time + 1);
                printf("Time %d: Client %d terminé\n", time, client_id);
                server[s] = -1;
            } else if (remaining_q[s] == 0 || !ok) {
                printf("Time %d: Client %d préempté (quantum=%d)\n", 
                       time, client_id, remaining_q[s]);
                server[s] = -1;
            }
        }

        time++;
        
        if (time > 1000) {
            fprintf(stderr, "Erreur: Temps de simulation trop long\n");
            break;
        }
    }

    free(server);
    free(remaining_q);
    printf("Simulation RR terminée en %d unités de temps\n", time);
}

/* ==========================
   SRTF
   ========================== */
void simulate_srtf(Client *clients, int n, int K, BankerState *bk) {
    int time = 0;
    int *server = safe_malloc(K * sizeof(int));
    for (int s = 0; s < K; s++) server[s] = -1;

    printf("Début simulation SRTF avec %d clients et %d caissiers\n", n, K);

    while (!all_done(clients, n)) {
        // Choisir le client restant le plus court pour chaque caissier
        for (int s = 0; s < K; s++) {
            int best_client = -1;
            int best_remaining = INT_MAX;

            for (int i = 0; i < n; i++) {
                if (clients[i].arrival <= time && clients[i].remaining > 0 &&
                    banker_request(bk, i, bk->need + i * bk->R)) {
                    
                    if (clients[i].remaining < best_remaining) {
                        best_remaining = clients[i].remaining;
                        best_client = i;
                    }
                }
            }

            if (best_client != -1) {
                if (server[s] != best_client) {
                    server[s] = best_client;
                    if (clients[best_client].start == -1) {
                        clients[best_client].start = time;
                    }
                    printf("Time %d: Client %d (reste=%d) assigné au caissier %d\n", 
                           time, best_client, best_remaining, s);
                }
            }
        }

        // Service pour chaque caissier
        for (int s = 0; s < K; s++) {
            int client_id = server[s];
            if (client_id == -1) continue;

            int ok = process_client_step(&clients[client_id], client_id, bk);

            if (ok && clients[client_id].remaining == 0) {
                calculate_client_metrics(&clients[client_id], time + 1);
                printf("Time %d: Client %d terminé\n", time, client_id);
                server[s] = -1;
            } else if (!ok) {
                server[s] = -1;
            }
        }

        time++;
        
        if (time > 1000) {
            fprintf(stderr, "Erreur: Temps de simulation trop long\n");
            break;
        }
    }

    free(server);
    printf("Simulation SRTF terminée en %d unités de temps\n", time);
}