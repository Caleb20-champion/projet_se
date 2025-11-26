#ifndef SERVICE_H
#define SERVICE_H

// On retire l'inclusion circulaire problématique
// #include "banker.h"  // ← RETIRÉ

// Déclaration anticipée pour éviter l'inclusion circulaire
typedef struct BankerState BankerState;

typedef struct {
    int id;          // AJOUTÉ: Identifiant unique du client
    int arrival;     // tick d'arrivée du client
    int service;     // durée totale requise pour le client
    int remaining;   // temps restant à servir
    int start;       // tick du premier service
    int completion;  // tick de fin du service
    int turnaround;  // temps de réponse = completion - arrival
    int waiting;     // temps d'attente = start - arrival
} Client;

/**
 * Simule une unité de service pour un client.
 */
int process_client_step(Client *c, int i, BankerState *bk);

/**
 * Affiche les informations d'un client
 */
void print_client(const Client *c);

/**
 * Initialise un client
 */
void init_client(Client *c, int id, int arrival, int service);

#endif