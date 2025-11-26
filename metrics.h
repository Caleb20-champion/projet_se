#ifndef METRICS_H
#define METRICS_H

// SUPPRIMER cette ligne problématique :
// #include "metrics.h"  ← RETIRÉ !

// À la place, inclure les dépendances nécessaires
#include "service.h"  // Pour la structure Client

typedef struct {
    double avg_waiting_time;
    double avg_turnaround_time;
    double resource_utilization;
    double immediate_service_rate;
    double throughput;
    int total_clients_served;
} Metrics;

// Prototypes des fonctions
Metrics calculate_metrics(Client *clients, int n, int K);
void print_metrics(Metrics metrics);
void print_comparative_metrics(Metrics *metrics, const char **strategies, int num_strategies);
void save_metrics_to_json(Metrics metrics, const char *strategy, const char *filename);
void save_comparative_metrics_to_json(Metrics *metrics, const char **strategies, int num_strategies, const char *filename);

#endif