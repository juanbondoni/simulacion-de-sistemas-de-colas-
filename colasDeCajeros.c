#include <stdio.h>
#include <stdlib.h>

typedef struct Persona
{
    char nombre[30];
} Persona;
typedef struct nodo
{
    Persona cliente;
    struct nodo* sig;
}nodo;

typedef nodo *Cola;
typedef char string[30];

Persona crearPersona();
char* obtenerNombre();
void simulacion(Cola cajeros[],int cantidadClientes[]);
void asignarCajero(Cola cajeros[], nodo* nuevoNodo,int cantidadClientes[]);
int TerminarCliente(Cola cajeros[], int num_cajero);
void mostrarCajeros(int cantidadClientes[]);
void actualizarcantidadDeCajasEnFuncion(int cantidadClientes[]);
int MAX_CAJEROS=3; //variable global para la cantidad de cajeros


int main()
{   
    Cola cajeros[10]={NULL}; //10 cajeros
    int cantidadClientes[10]={0};//vector paralelo de cantidad de clientes por cajero
    simulacion(cajeros, cantidadClientes);
    return 0;
}

void simulacion(Cola cajeros[],int cantidadClientes[])
{
    int tiempo=0,numPersonas,num_cajero,esperar,cantActualPersonas=0,intentos,x;
    double P=0.2; //probabilidad de que se genere un entrada masiva de clientes
    Persona cliente;
    printf("cuantos minutos quiere simular? (max 60 minutos): ");
    scanf("%d",&x);

    while(tiempo<60*x) //simular por 2 minutos
    {
        if((double)(rand()/(double)RAND_MAX)<P) //entrada masiva de clientes
            numPersonas= rand()%50+20; //entre 20 y 69 personas llegan en este minuto
        else
            numPersonas= rand()%20;
        //entre 0 y 19 personas llegan en este minuto
        cantActualPersonas += numPersonas; 
        for(int i=0;i<numPersonas;i++)
        {
            cliente=crearPersona();
            nodo* nuevoNodo= (nodo*)malloc(sizeof(nodo));
            nuevoNodo->cliente=cliente;
            nuevoNodo->sig=NULL;

            asignarCajero(cajeros, nuevoNodo, cantidadClientes);
        }
        esperar= rand()%10;//esperar entre 0 y 9 segundos
        sleep(esperar);
        mostrarCajeros(cantidadClientes);
        actualizarcantidadDeCajasEnFuncion(cantidadClientes);

        intentos= rand()%cantActualPersonas;
        for(int i=0; i<intentos; i++)
        {
            num_cajero= rand()%MAX_CAJEROS;
            if (TerminarCliente(cajeros, num_cajero)) {
                cantActualPersonas--;
                cantidadClientes[num_cajero]--;
            }
        }
        mostrarCajeros(cantidadClientes);
        tiempo+=esperar;
    }
}

void actualizarcantidadDeCajasEnFuncion(int cantidadClientes[])
{
    int i=0,condicion=0;
    while (i<MAX_CAJEROS && condicion==0)
    {
        if(cantidadClientes[i]>5)
            condicion=1;
        else
            i++;
    }
    if(condicion==1)
        MAX_CAJEROS=5;
    else
        MAX_CAJEROS=3;
}

void mostrarCajeros(int cantidadClientes[])
{
    for(int i=0;i<MAX_CAJEROS;i++)
        printf("cajero %d cant_clientes %d\n",i+1, cantidadClientes[i]);
    printf("\n");
}

int TerminarCliente(Cola cajeros[], int num_cajero)
{
    if(cajeros[num_cajero]!=NULL) // si hay almenos un cliente en la cola
    {
        nodo* aux=cajeros[num_cajero];
        cajeros[num_cajero]=cajeros[num_cajero]->sig;
        free(aux);
        return 1; //cliente atendido
    }
    else
    {
        return 0; //no hay clientes en la cola
    }
}

void asignarCajero(Cola cajeros[], nodo* nuevoNodo,int cantidadClientes[])
{//los clientes se asignan al cajero con menos clientes en la cola
    int min=cantidadClientes[0],num_cajero=0;
    for(int i=1;i<MAX_CAJEROS;i++)
    {
        if(cantidadClientes[i]<min)
        {
            min=cantidadClientes[i];
            num_cajero=i;
        }
    }
    if(cajeros[num_cajero]==NULL)
    {
        cajeros[num_cajero]=nuevoNodo;
    }
    else
    {
        nodo* aux=cajeros[num_cajero];//copinado la cabecera de la lista(cajero)
        while(aux->sig!=NULL)
        {
            aux=aux->sig;
        }
        aux->sig=nuevoNodo;
    }
    cantidadClientes[num_cajero]++;
}


Persona crearPersona()
{
    Persona p;
    char* nombre= obtenerNombre();
    snprintf(p.nombre, sizeof(p.nombre), "%s", nombre);
    return p;
}

char* obtenerNombre()
{
    string nombres[40]={"Ana","Luis","Carlos","Marta","Sofia","Jorge","Lucia","Pedro","Elena","Diego",
                        "Carmen","Alberto","Isabel","Rafael","Laura","Fernando","Sara","Miguel",
                        "Paula","Andres","Julia","Manuel","Nuria","Jose","Teresa","David",
                        "Clara","Antonio","Rosa","Javier","Miriam","Sergio","Beatriz",
                        "Pablo","Silvia","Victor","Angela","Adrian","Irene"};
    int indice= rand()%40;
    return nombres[indice];
}



