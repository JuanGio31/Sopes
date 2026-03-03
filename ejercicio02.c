#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

// --- CONFIGURACIÓN ---
#define NUM_CAJEROS 4
#define TRANSACCIONES 20

double saldo = 100.0;
pthread_mutex_t lock;

// --- ESTRUCTURA PARA EL CAJERO ---
typedef struct
{
    int id_cajero;
    int cantidad;
    int es_deposito;
} CajeroArgs;

// --- FUNCIONES DE TRANSACCIONES ---
void realizar_deposito(double cantidad, int id)
{
    pthread_mutex_lock(&lock);

    double saldo_temp = saldo;
    saldo_temp += cantidad;
    saldo = saldo_temp;

    printf("[Cajero %d] Depósito Q%.2f -> Saldo: Q%.2f\n", id, cantidad, saldo);

    pthread_mutex_unlock(&lock);
}

void realizar_retiro(double cantidad, int id)
{
    pthread_mutex_lock(&lock);

    double saldo_temp = saldo;

    if (saldo_temp >= cantidad)
    {
        saldo_temp -= cantidad;
        saldo = saldo_temp;
        printf("[Cajero %d] Retiro Q%.2f -> Saldo: Q%.2f\n", id, cantidad, saldo);
    }
    else
    {
        printf("[Cajero %d] RETIRO FALLIDO Q%.2f -> Saldo insuficiente Q%.2f\n", id, cantidad, saldo);
    }

    pthread_mutex_unlock(&lock);
}

// --- FUNCIÓN DEL HILO CAJERO ---
void *cajero_func(void *args)
{
    CajeroArgs *c = (CajeroArgs *)args;
    for (int i = 0; i < TRANSACCIONES; i++)
    {
        // Dormir un tiempo entre 0.1s y 0.5s
        usleep((rand() % 400000) + 100000);

        if (c->es_deposito)
            realizar_deposito(c->cantidad, c->id_cajero);
        else
            realizar_retiro(c->cantidad, c->id_cajero);
    }
    return NULL;
}

int main()
{
    srand(time(NULL));

    pthread_t cajeros[NUM_CAJEROS];
    CajeroArgs args[NUM_CAJEROS];

    pthread_mutex_init(&lock, NULL);

    // Configurar cajeros 201930457
    args[0].id_cajero = 1;
    args[0].cantidad = 3;
    args[0].es_deposito = 1;
    args[1].id_cajero = 2;
    args[1].cantidad = 2;
    args[1].es_deposito = 1;
    args[2].id_cajero = 3;
    args[2].cantidad = 4;
    args[2].es_deposito = 0;
    args[3].id_cajero = 4;
    args[3].cantidad = 5;
    args[3].es_deposito = 0;

    // Crear hilos
    for (int i = 0; i < NUM_CAJEROS; i++)
        pthread_create(&cajeros[i], NULL, cajero_func, &args[i]);

    // Esperar a que terminen
    for (int i = 0; i < NUM_CAJEROS; i++)
        pthread_join(cajeros[i], NULL);

    // Reporte final
    printf("\n--- SALDO FINAL ---\n");
    printf("Saldo total en cuenta: Q%.2f\n", saldo);

    pthread_mutex_destroy(&lock);
    return 0;
}