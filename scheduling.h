#ifndef SCHEDULING_H
#define SCHEDULING_H

#include "service.h"
#include "banker.h"

// Déclaration des algorithmes d'ordonnancement
void simulate_fcfs(Client *clients, int n, int K, BankerState *bk);
void simulate_sjf(Client *clients, int n, int K, BankerState *bk);
void simulate_rr(Client *clients, int n, int K, int quantum, BankerState *bk);
void simulate_srtf(Client *clients, int n, int K, BankerState *bk);

#endif