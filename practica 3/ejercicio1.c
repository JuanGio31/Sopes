#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <unistd.h>

// variables globales
int turno = 1;                    // 1 = Sucursal 1, 2 = Sucursal 2
bool s1_en_mantenimiento = false; // bandera para controlar el mantenimiento
int total_ciclos = 0;             // numero de ciclos de pedido
int ciclo_mantenimiento = 0;      // ciclo en el que la Sucursal 1 entra en mantenimiento

// funcion para validar que la entrada sea un entero positivo
int leerEnteroValidado(const char *mensaje)
{
    int valor;
    char buffer[100];
    bool valido = false;

    while (!valido)
    {
        printf("%s", mensaje);
        if (fgets(buffer, sizeof(buffer), stdin) != NULL)
        {
            if (sscanf(buffer, "%d", &valor) == 1 && valor >= 0)
            {
                valido = true;
            }
            else
            {
                printf("[!] Error: Ingrese un numero entero positivo valido.\n");
            }
        }
    }
    return valor;
}

// proceso de la Sucursal 1
void *sucursal_1(void *arg)
{
    for (int i = 1; i <= total_ciclos; i++)
    {
        // Si la S1 entra en mantenimiento, la S2 nunca recibira el turno = 2
        if (i == ciclo_mantenimiento)
        {
            printf("\n[!] SUCURSAL 1: Entrando en mantenimiento temporal en el ciclo %d...\n", i);
            printf("[!] SUCURSAL 1: Operaciones suspendidas. No cederé más el turno.\n");
            s1_en_mantenimiento = true;
            break;
        }

        printf("Sucursal 1: Esperando para entrar... (Ciclo %d)\n", i);

        // ESPERA ACTIVA, esperando a que la S2 cede el turno
        while (turno != 1){}

        // --- REGIÓN CRÍTICA (Haciendo pedido a bodega) ---
        printf("\n[O] SUCURSAL 1: Tiene el turno. Accediendo a bodega...\n");
        printf("[O] SUCURSAL 1: Trabajando en el inventario...\n");
        sleep(1); // simular el tiempo que tarda en hacer el pedido
        printf("[O] SUCURSAL 1: Saliendo. Transfiriendo prioridad a Sucursal 2.\n\n");

        turno = 2; // ceder la prioridad a la Sucursal 2
    }

    printf("===============================================\n");
    printf("= SUCURSAL 1: Terminó su ejecución / Inactiva =\n");
    printf("===============================================\n");

    return NULL;
}

// proceso de la Sucursal 2
void *sucursal_2(void *arg)
{
    bool bloqueo_notificado = false;

    for (int i = 1; i <= total_ciclos; i++)
    {
        printf("Sucursal 2: Esperando para entrar... (Ciclo %d)\n", i);

        // ESPERA ACTIVA
        while (turno != 2)
        {
            // Si la S1 entra en mantenimiento, la S2 nunca recibira el turno = 2
            if (s1_en_mantenimiento && !bloqueo_notificado)
            {
                printf("\n[XXX] FALLA CRÍTICA DETECTADA  [XXX]\n");
                printf("SUCURSAL 2: ¡BLOQUEADA INDEFINIDAMENTE!\n");
                printf("Motivo: La Sucursal 1 dejó de operar y el turno quedó en %d.\n", turno);
                printf("Como nadie más cambiará la variable 'turno', quedo en un bucle infinito.\n");
                printf("[XXX]=========================================[XXX]\n\n");
                bloqueo_notificado = true;

                // salir del bucle infinito de forma forzosa
                return NULL;
            }
        }

        // --- REGIÓN CRÍTICA (Haciendo pedido a bodega) ---
        printf("\n[O] SUCURSAL 2: Tiene el turno. Accediendo a bodega...\n");
        printf("[O] SUCURSAL 2: Trabajando en el inventario...\n");
        sleep(1);
        printf("[O] SUCURSAL 2: Saliendo. Transfiriendo prioridad a Sucursal 1.\n\n");

        turno = 1; // Cede la prioridad a la Sucursal 1
        // --------------------------------------------------
    }

    printf("=============================================\n");
    printf("=SUCURSAL 2: ¡TERMINÓ TODAS SUS OPERACIONES!=\n");
    printf("=============================================\n");

    return NULL;
}

int main()
{
    printf("========================================\n");
    printf("==== SIMULACION - SISTEMA DE BODEGA ====\n");
    printf("========================================\n");
    printf("* Ingrese los siguientes parámetros:\n");

    total_ciclos = leerEnteroValidado("1. ¿Cuantos ciclos de pedidos debe hacer cada sucursal?: ");

    printf("\n* Para ver el escenario donde todo funciona (Sincronizacion Exitosa),\n");
    printf("  ingrese un numero de mantenimiento MAYOR a los ciclos (Ej: %d).\n", total_ciclos + 1);
    printf("* Para ver el bloqueo por falla de diseno, ingrese un ciclo intermedio (Ej: 2).\n");

    ciclo_mantenimiento = leerEnteroValidado("2. ¿En que ciclo entrara la Sucursal 1 en mantenimiento?: ");

    printf("\nIniciando hilos...\n\n");

    pthread_t hilo1, hilo2;

    // crear los hilos de las Sucursales
    pthread_create(&hilo1, NULL, sucursal_1, NULL);
    pthread_create(&hilo2, NULL, sucursal_2, NULL);

    // esperar a que terminen los hilos
    pthread_join(hilo1, NULL);
    pthread_join(hilo2, NULL);

    printf("\nSimulacion finalizada.\n");
    return 0;
}