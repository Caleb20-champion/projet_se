#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "metrics.h"

// Vérification d'allocation sécurisée
static void* safe_malloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr == NULL) {
        fprintf(stderr, "Erreur: Échec d'allocation mémoire dans metrics.c\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

Metrics calculate_metrics(Client *clients, int n, int K) {
    Metrics metrics = {0};
    
    if (clients == NULL || n <= 0) {
        fprintf(stderr, "Erreur: Paramètres invalides pour calculate_metrics\n");
        return metrics;
    }

    double total_waiting = 0.0;
    double total_turnaround = 0.0;
    int clients_served_immediately = 0;
    int total_clients_served = 0;
    int max_completion_time = 0;

    for (int i = 0; i < n; i++) {
        if (clients[i].completion != -1) {
            total_clients_served++;
            total_waiting += clients[i].waiting;
            total_turnaround += clients[i].turnaround;
            
            if (clients[i].waiting == 0) {
                clients_served_immediately++;
            }
            
            if (clients[i].completion > max_completion_time) {
                max_completion_time = clients[i].completion;
            }
        }
    }

    if (total_clients_served > 0) {
        metrics.avg_waiting_time = total_waiting / total_clients_served;
        metrics.avg_turnaround_time = total_turnaround / total_clients_served;
        metrics.immediate_service_rate = (clients_served_immediately * 100.0) / total_clients_served;
    }

    // Calcul de l'utilisation des ressources (simplifié)
    if (max_completion_time > 0) {
        double total_service_time = 0.0;
        for (int i = 0; i < n; i++) {
            if (clients[i].completion != -1 && clients[i].start != -1) {
                total_service_time += (clients[i].completion - clients[i].start);
            }
        }
        metrics.resource_utilization = (total_service_time * 100.0) / (max_completion_time * K);
    }

    // Calcul du débit
    if (max_completion_time > 0) {
        metrics.throughput = (double)total_clients_served / max_completion_time;
    }

    metrics.total_clients_served = total_clients_served;

    return metrics;
}

void print_metrics(Metrics metrics) {
    printf("\n=== METRIQUES DE PERFORMANCE ===\n");
    printf("Temps d'attente moyen: %.2f min\n", metrics.avg_waiting_time);
    printf("Temps de séjour moyen: %.2f min\n", metrics.avg_turnaround_time);
    printf("Utilisation des ressources: %.1f%%\n", metrics.resource_utilization);
    printf("Taux de service immédiat: %.1f%%\n", metrics.immediate_service_rate);
    printf("Débit: %.2f clients/min\n", metrics.throughput);
    printf("Clients servis: %d/%d\n", metrics.total_clients_served, metrics.total_clients_served);
}

void print_comparative_metrics(Metrics *metrics, const char **strategies, int num_strategies) {
    printf("\n=== COMPARAISON DES METRIQUES ===\n");
    printf("Strategie\tAttente\tSéjour\tUtilisation\tService Immediat\tDébit\n");
    printf("---------\t-------\t-------\t-----------\t---------------\t-----\n");
    
    for (int i = 0; i < num_strategies; i++) {
        printf("%-8s\t%6.2f\t%6.2f\t%10.1f%%\t%15.1f%%\t%5.2f\n",
               strategies[i],
               metrics[i].avg_waiting_time,
               metrics[i].avg_turnaround_time,
               metrics[i].resource_utilization,
               metrics[i].immediate_service_rate,
               metrics[i].throughput);
    }
}