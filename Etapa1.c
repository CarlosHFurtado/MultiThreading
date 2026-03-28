#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define NUM_RESTAURANTES 10
#define NUM_VETERANOS 4
#define NUM_NOVATOS 4

pthread_mutex_t pedidos[NUM_RESTAURANTES];
pthread_mutex_t motos[NUM_RESTAURANTES];

int dono_moto[NUM_RESTAURANTES];
int dono_pedido[NUM_RESTAURANTES];

void* veterano(void* arg) {
    int id = *((int*)arg);
    unsigned int seed = time(NULL) ^ (unsigned long)pthread_self();

    while (1) {

        seed = seed * 1103515245 + 12345;
        int i = (seed / 65536) % NUM_RESTAURANTES;

        printf("[Veterano %d] Escolheu restaurante %d\n", id, i);

        pthread_mutex_lock(&motos[i]);
        printf("[Veterano %d] Pegou a moto do restaurante %d\n", id, i);
        dono_moto[i] = id;

        sleep(1);

        if (pthread_mutex_trylock(&pedidos[i]) != 0) {
            printf("Deadlock detectado no restaurante %d. Veterano %d aguardando liberação.\n", i, id);

            while (pthread_mutex_trylock(&pedidos[i]) != 0) {
                usleep(100000);
            }
        }

        dono_pedido[i] = id;

        printf("[Veterano %d] Pegou o pedido do restaurante %d\n", id, i);
        printf("[Veterano %d] Entregando pedido %d\n", id, i);
        sleep(2);

        pthread_mutex_unlock(&pedidos[i]);
        pthread_mutex_unlock(&motos[i]);

        dono_moto[i] = -1;
        dono_pedido[i] = -1;

        sleep(1);
    }
}

void* novato(void* arg) {
    int id = *((int*)arg);
    unsigned int seed = time(NULL) ^ (unsigned long)pthread_self();

    while (1) {

        seed = seed * 1103515245 + 12345;
        int i = (seed / 65536) % NUM_RESTAURANTES;

        printf("[Novato %d] Escolheu restaurante %d\n", id, i);

        pthread_mutex_lock(&pedidos[i]);
        printf("[Novato %d] Pegou o pedido do restaurante %d\n", id, i);

        sleep(1);

        if (pthread_mutex_trylock(&motos[i]) != 0) {

            if (dono_moto[i] != -1) {
                printf("Deadlock no restaurante %d. Veterano %d tem prioridade. "
                    "Novato %d liberando pedido.\n",
                    i, dono_moto[i], id);

                pthread_mutex_unlock(&pedidos[i]);
                dono_pedido[i] = -1;

                sleep(1);
                continue;
            }
        }

        printf("[Novato %d] Pegou a moto do restaurante %d\n", id, i);

        printf("[Novato %d] Entregando pedido %d\n", id, i);
        sleep(2);

        pthread_mutex_unlock(&motos[i]);
        pthread_mutex_unlock(&pedidos[i]);

        sleep(1);
    }
}

int main() {
    srand(time(NULL));

    for (int i = 0; i < NUM_RESTAURANTES; i++) {
        pthread_mutex_init(&pedidos[i], NULL);
        pthread_mutex_init(&motos[i], NULL);
    }

    pthread_t vets[NUM_VETERANOS];
    pthread_t novs[NUM_NOVATOS];

    int ids_vet[NUM_VETERANOS];
    int ids_nov[NUM_NOVATOS];

    for (int i = 0; i < NUM_VETERANOS; i++) {
        ids_vet[i] = i;
        pthread_create(&vets[i], NULL, veterano, &ids_vet[i]);
    }

    for (int i = 0; i < NUM_NOVATOS; i++) {
        ids_nov[i] = i;
        pthread_create(&novs[i], NULL, novato, &ids_nov[i]);
    }

    for (int i = 0; i < NUM_VETERANOS; i++)
        pthread_join(vets[i], NULL);

    for (int i = 0; i < NUM_NOVATOS; i++)
        pthread_join(novs[i], NULL);

    return 0;
}