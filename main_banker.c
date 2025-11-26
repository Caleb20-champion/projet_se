#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "service.h"
#include "scheduling.h"
#include "banker.h"
#include "metrics.h"

#define MAX_SERVICE_TIME 8
#define MAX_ARRIVAL_TIME 10
#define QUANTUM 2

// Vérification d'allocation mémoire
void* safe_malloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr == NULL) {
        fprintf(stderr, "Erreur: Échec d'allocation mémoire\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

// GÉNÉRATION DYNAMIQUE RÉELLE DES CLIENTS
void generate_clients(Client *clients, int n, int R, BankerState *bk) {
    // Ressources totales du système - PLUS GÉNÉREUXES
    int total_resources[] = {5, 5, 5};  // 5 unités de chaque ressource
    
    printf("\n🎯 GÉNÉRATION DE %d CLIENTS...\n", n);
    
    for (int i = 0; i < n; i++) {
        // Initialisation du client
        clients[i].id = i;
        clients[i].arrival = rand() % MAX_ARRIVAL_TIME;  // Arrivée entre 0 et 9
        clients[i].service = 1 + rand() % MAX_SERVICE_TIME; // Service entre 1 et 8
        clients[i].remaining = clients[i].service;
        clients[i].start = -1;
        clients[i].completion = -1;
        clients[i].waiting = 0;
        clients[i].turnaround = 0;

        // Activer le client dans le banquier
        banker_set_active(bk, i, 1);
        
        // BESOINS MAXIMAUX RAISONNABLES - CRITIQUE !
        int max_needs[R];
        for (int r = 0; r < R; r++) {
            // Chaque client a besoin d'au maximum 2-3 unités de chaque ressource
            // Ça laisse de la marge pour que plusieurs clients puissent être servis
            max_needs[r] = 1 + rand() % 3;  // 1, 2 ou 3 unités
        }
        
        banker_set_max(bk, i, max_needs);
        
        printf("Client %d: arrivee=%d, service=%d, besoins=[%d,%d,%d]\n", 
               i, clients[i].arrival, clients[i].service, 
               max_needs[0], (R>1?max_needs[1]:0), (R>2?max_needs[2]:0));
    }
    
    printf("✅ Génération terminée. Ressources disponibles: [%d,%d,%d]\n", 
           total_resources[0], (R>1?total_resources[1]:0), (R>2?total_resources[2]:0));
}

// Copie sécurisée des clients
int copy_clients(Client *src, Client *dest, int n, BankerState *src_bk, BankerState *dest_bk) {
    if (src == NULL || dest == NULL || src_bk == NULL || dest_bk == NULL) {
        return -1;
    }
    
    for (int i = 0; i < n; i++) {
        dest[i] = src[i];
        dest[i].remaining = src[i].service;  // RESET du temps restant
        dest[i].start = -1;
        dest[i].completion = -1;
        dest[i].waiting = 0;
        dest[i].turnaround = 0;
        
        // Réactiver le client dans la nouvelle instance
        banker_set_active(dest_bk, i, 1);
        
        // Recopier les besoins maximaux
        int *max_src = &src_bk->max[i * src_bk->R];
        banker_set_max(dest_bk, i, max_src);
    }
    
    return 0;
}

// Affichage simplifié des clients
void print_clients(Client *clients, int n) {
    printf("\n📊 TABLEAU DES CLIENTS\n");
    printf("ID\tArrivée\tService\tDébut\tFin\tAttente\tSéjour\tTerminé\n");
    printf("--\t-------\t-------\t-----\t---\t-------\t-------\t--------\n");
    
    for (int i = 0; i < n; i++) {
        printf("%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n",
               clients[i].id,
               clients[i].arrival,
               clients[i].service,
               clients[i].start,
               clients[i].completion,
               clients[i].waiting,
               clients[i].turnaround,
               clients[i].remaining == 0 ? "✅" : "❌");
    }
}

int main() {
    srand(time(NULL));  // Initialisation random

    int n, K, R, mode;
    int chosen_strategy = 0;

    printf("=========================================\n");
    printf("   SYSTÈME INTELLIGENT DE GESTION BANCAIRE\n");
    printf("=========================================\n");
    
    // Paramètres dynamiques - CHOIX DE L'UTILISATEUR
    printf("\n🔧 CONFIGURATION DU SYSTÈME\n");
    printf("Nombre de clients (1-20) : ");
    if (scanf("%d", &n) != 1 || n <= 0 || n > 20) {
        printf("❌ Erreur: Nombre de clients invalide. Utilisation: 1-20\n");
        n = 5;  // Valeur par défaut
    }
    
    printf("Nombre de caissiers (1-5) : ");
    if (scanf("%d", &K) != 1 || K <= 0 || K > 5) {
        printf("❌ Erreur: Nombre de caissiers invalide. Utilisation: 1-5\n");
        K = 2;  // Valeur par défaut
    }
    
    printf("Nombre de types de ressources (1-3) : ");
    if (scanf("%d", &R) != 1 || R <= 0 || R > 3) {
        printf("❌ Erreur: Nombre de ressources invalide. Utilisation: 1-3\n");
        R = 2;  // Valeur par défaut
    }

    // Initialisation du banquier
    int total_resources[] = {5, 5, 5};  // Ressources généreuses
    BankerState *bk_template = banker_init(n, R, total_resources);
    if (!bk_template) {
        fprintf(stderr, "❌ Erreur: Impossible d'initialiser le banquier\n");
        return EXIT_FAILURE;
    }

    // GÉNÉRATION DYNAMIQUE DES CLIENTS
    Client *original_clients = safe_malloc(n * sizeof(Client));
    generate_clients(original_clients, n, R, bk_template);

    printf("\n🎮 MODE DE SIMULATION\n");
    printf("1 = Test unique, 2 = Comparaison : ");
    if (scanf("%d", &mode) != 1 || (mode != 1 && mode != 2)) {
        printf("❌ Mode invalide. Utilisation du mode comparatif.\n");
        mode = 2;
    }
    
    if (mode == 1) {
        printf("\n🎯 STRATÉGIE D'ORDONNANCEMENT\n");
        printf("0=FCFS, 1=SJF, 2=RR, 3=SRTF : ");
        if (scanf("%d", &chosen_strategy) != 1 || chosen_strategy < 0 || chosen_strategy > 3) {
            printf("❌ Stratégie invalide. Utilisation de FCFS.\n");
            chosen_strategy = 0;
        }

        // Préparation de la simulation
        Client *clients_sim = safe_malloc(n * sizeof(Client));
        BankerState *bk_sim = banker_init(n, R, total_resources);
        
        if (!bk_sim) {
            fprintf(stderr, "❌ Erreur: Impossible d'initialiser le banquier de simulation\n");
            return EXIT_FAILURE;
        }

        copy_clients(original_clients, clients_sim, n, bk_template, bk_sim);

        // EXÉCUTION DE LA STRATÉGIE CHOISIE
        const char* strategy_name;
        printf("\n🚀 LANCEMENT DE LA SIMULATION...\n");
        
        switch(chosen_strategy) {
            case 0: 
                simulate_fcfs(clients_sim, n, K, bk_sim); 
                strategy_name = "FCFS";
                break;
            case 1: 
                simulate_sjf(clients_sim, n, K, bk_sim); 
                strategy_name = "SJF";
                break;
            case 2: 
                simulate_rr(clients_sim, n, K, QUANTUM, bk_sim); 
                strategy_name = "RR";
                break;
            case 3: 
                simulate_srtf(clients_sim, n, K, bk_sim); 
                strategy_name = "SRTF";
                break;
        }

        // AFFICHAGE DES RÉSULTATS
        printf("\n📈 RÉSULTATS - %s\n", strategy_name);
        print_clients(clients_sim, n);
        
        // CALCUL DES MÉTRIQUES
        Metrics metrics = calculate_metrics(clients_sim, n, K);
        print_metrics(metrics);

        free(clients_sim);
        banker_free(bk_sim);
        
    } else {
        // MODE COMPARATIF
        printf("\n🔍 COMPARAISON DES 4 STRATÉGIES...\n");
        
        const int num_strategies = 4;
        const char *strategies[] = {"FCFS", "SJF", "RR", "SRTF"};
        Client *all_clients = safe_malloc(sizeof(Client) * n * num_strategies);
        Metrics all_metrics[num_strategies];

        for (int s = 0; s < num_strategies; s++) {
            printf("\n--- Test %s ---\n", strategies[s]);
            
            Client *clients_sim = &all_clients[s * n];
            BankerState *bk_sim = banker_init(n, R, total_resources);
            
            if (!bk_sim) {
                fprintf(stderr, "❌ Erreur avec %s\n", strategies[s]);
                continue;
            }

            copy_clients(original_clients, clients_sim, n, bk_template, bk_sim);

            switch(s) {
                case 0: simulate_fcfs(clients_sim, n, K, bk_sim); break;
                case 1: simulate_sjf(clients_sim, n, K, bk_sim); break;
                case 2: simulate_rr(clients_sim, n, K, QUANTUM, bk_sim); break;
                case 3: simulate_srtf(clients_sim, n, K, bk_sim); break;
            }

            // Calcul des métriques
            all_metrics[s] = calculate_metrics(clients_sim, n, K);
            banker_free(bk_sim);
        }

        // AFFICHAGE COMPARATIF
        printf("\n📊 COMPARAISON DES STRATÉGIES\n");
        print_comparative_metrics(all_metrics, strategies, num_strategies);

        free(all_clients);
    }

    // NETTOYAGE
    free(original_clients);
    banker_free(bk_template);

    printf("\n✅ SIMULATION TERMINÉE AVEC SUCCÈS\n");
    printf("=========================================\n");
    
    return 0;
}