#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define NUM_MATERIALES 3
#define NUM_PRODUCTORES 3
#define NUM_CONSUMIDORES 6
#define ITERACIONES 10

const char *MATERIALES[] = {"Trigo", "Carne", "Frutas y Verduras"};

// --- ESTRUCTURA DE LA BÓVEDA ---
typedef struct
{
    int capacidades[NUM_MATERIALES];
    int stock[NUM_MATERIALES];

    int total_producido[NUM_MATERIALES];
    int total_consumido[NUM_MATERIALES];
    int eventos_lleno[NUM_MATERIALES];
    int eventos_vacio[NUM_MATERIALES];

    pthread_mutex_t lock;
} Boveda;

// Estructura para pasar argumentos a los hilos
typedef struct
{
    int id_hilo;
    int indice_material;
    Boveda *boveda;
} ArgsHilo;

void depositar(Boveda *b, int mat_idx, int cantidad, int id_prod)
{
    int exito = 0;
    int nuevo_stock = 0;

    // bloquear mutex para acceso exclusivo de la bodega
    pthread_mutex_lock(&b->lock);

    int espacio = b->capacidades[mat_idx] - b->stock[mat_idx];

    if (cantidad <= espacio)
    {
        b->stock[mat_idx] += cantidad;
        b->total_producido[mat_idx] += cantidad;
        nuevo_stock = b->stock[mat_idx];
        exito = 1;
    }
    else
    {
        b->eventos_lleno[mat_idx]++;
    }

    // desbloquear mutex para que otros hilos puedan acceder.
    pthread_mutex_unlock(&b->lock);

    if (exito)
    {
        printf("[PROD-%d] + Deposito %d de %s. Stock: %d\n",
               id_prod, cantidad, MATERIALES[mat_idx], nuevo_stock);
    }
    else
    {
        printf("[ALERTA] Bodega LLENA para %s. Prod %d no pudo depositar %d.\n",
               MATERIALES[mat_idx], id_prod, cantidad);
    }
}

void retirar(Boveda *b, int mat_idx, int cantidad, int id_cons)
{
    // bloquear mutex para acceso exclusivo de la bodega
    pthread_mutex_lock(&b->lock);

    if (b->stock[mat_idx] >= cantidad)
    {
        b->stock[mat_idx] -= cantidad;
        b->total_consumido[mat_idx] += cantidad;
        printf("[CONS-%d] - Retiro %d de %s. Stock: %d\n",
               id_cons, cantidad, MATERIALES[mat_idx], b->stock[mat_idx]);
    }
    else
    {
        b->eventos_vacio[mat_idx]++;
        printf("[ALERTA] Stock INSUFICIENTE de %s. Cons %d no pudo retirar %d.\n",
               MATERIALES[mat_idx], id_cons, cantidad);
    }

    // desbloquear mutex para que otros hilos puedan acceder.
    pthread_mutex_unlock(&b->lock);
}

// --- FUNCIONES DE LOS HILOS ---

void *hilo_productor(void *arg)
{
    ArgsHilo *datos = (ArgsHilo *)arg;

    for (int i = 0; i < ITERACIONES; i++)
    {
        int cantidad = (rand() % 11) + 5;
        depositar(datos->boveda, datos->indice_material, cantidad, datos->id_hilo);
        usleep((rand() % 400000) + 100000); // Sleep en (0.1s - 0.5s)
    }
    return NULL;
}

void *hilo_consumidor(void *arg)
{
    ArgsHilo *datos = (ArgsHilo *)arg;

    for (int i = 0; i < ITERACIONES; i++)
    {
        int cantidad = (rand() % 11) + 5; // Aleatorio entre 5 y 15
        retirar(datos->boveda, datos->indice_material, cantidad, datos->id_hilo);
        usleep((rand() % 400000) + 100000); // Sleep en microsegundos
    }
    return NULL;
}

void generar_reporte(Boveda *b)
{
    printf("\n===============================================================================\n");
    printf("REPORTE FINAL DE EJECUCION\n");
    printf("===============================================================================\n");
    printf("%-20s | %-12s | %-12s | %-12s | %-12s\n", "Material", "Prod. Total", "Cons. Total", "Veces Lleno", "Veces Vacio");
    printf("-------------------------------------------------------------------------------\n");
    for (int i = 0; i < NUM_MATERIALES; i++)
    {
        printf("%-20s | %-12d | %-12d | %-12d | %-12d\n",
               MATERIALES[i],
               b->total_producido[i],
               b->total_consumido[i],
               b->eventos_lleno[i],
               b->eventos_vacio[i]);
    }
    printf("===============================================================================\n");
}

int main()
{
    srand(time(NULL));

    // Inicializacion de la Boveda en 0
    Boveda boveda = {0};
    pthread_mutex_init(&boveda.lock, NULL);

    printf("--- Configuracion Inicial de la Boveda ---\n");
    for (int i = 0; i < NUM_MATERIALES; i++)
    {
        while (1)
        {
            printf("Ingrese capacidad maxima para %s: ", MATERIALES[i]);

            if (scanf("%d", &boveda.capacidades[i]) != 1)
            {
                printf("Entrada invalida. Debe ingresar un numero.\n");

                // Limpiar buffer
                while (getchar() != '\n')
                    ;
                continue;
            }

            if (boveda.capacidades[i] <= 0)
            {
                printf("La capacidad debe ser mayor a 0.\n");
                continue;
            }
            break;
        }
    }

    pthread_t productores[NUM_PRODUCTORES];
    pthread_t consumidores[NUM_CONSUMIDORES];

    // Arreglos para mantener los argumentos en memoria
    ArgsHilo args_prod[NUM_PRODUCTORES];
    ArgsHilo args_cons[NUM_CONSUMIDORES];

    printf("\nIniciando simulacion...\n");

    // 1. Crear Productores
    for (int i = 0; i < NUM_PRODUCTORES; i++)
    {
        args_prod[i].id_hilo = i + 1;
        args_prod[i].indice_material = i; // 0:Trigo, 1:Carne, 2:Frutas
        args_prod[i].boveda = &boveda;
        pthread_create(&productores[i], NULL, hilo_productor, &args_prod[i]);
    }

    // 2. Crear Consumidores
    // Consumidores 0 y 1 -> Material 0
    // Consumidores 2 y 3 -> Material 1
    // Consumidores 4 y 5 -> Material 2
    for (int i = 0; i < NUM_CONSUMIDORES; i++)
    {
        args_cons[i].id_hilo = i + 1;
        args_cons[i].indice_material = i / 2;
        args_cons[i].boveda = &boveda;
        pthread_create(&consumidores[i], NULL, hilo_consumidor, &args_cons[i]);
    }

    // 3. Esperar a que terminen
    for (int i = 0; i < NUM_PRODUCTORES; i++)
    {
        pthread_join(productores[i], NULL);
    }
    for (int i = 0; i < NUM_CONSUMIDORES; i++)
    {
        pthread_join(consumidores[i], NULL);
    }

    // 4. Reporte y Limpieza
    generar_reporte(&boveda);
    pthread_mutex_destroy(&boveda.lock);

    return 0;
}