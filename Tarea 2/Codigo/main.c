#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// estados
#define ESTADO_INIT_CONFIG 0
#define ESTADO_CERRANDO    1
#define ESTADO_ABRIENDO    2
#define ESTADO_ABIERTO     3
#define ESTADO_CERRADO     4
#define ESTADO_ERROR       5
#define ESTADO_PARADO      6

// errores
#define ERR_SYS_OK   0
#define ERR_SYS_DLSA 1 // los dos limit switch activos
#define ERR_SYS_RT   2 // tiempo de movimiento excedido

#define TIMER_CA_3min 600 // 50ms * 600 = 30s aprox

// sensores
#define LSA_ACTIVO    0
#define LSA_NO_ACTIVO 1
#define LSC_ACTIVO    1
#define FTC_ACTIVO    1

// lamparas
#define LAMPARA_OFF         0
#define LAMPARA_ERR         1
#define LAMPARA_MOVIMIENTO  3
#define LAMPARA_PARADA      4
#define LAMP_ERROR          1

// motores
#define MC_OFF 0
#define MC_ON  1
#define MA_OFF 0
#define MA_ON  1

// pulsador
#define PP_ACTIVO    1
#define PP_NO_ACTIVO 0

// pines (simulados)
#define PIN_LSA 4
#define PIN_LSC 5

// estructura io
struct IO
{
    unsigned int lsa:1;
    unsigned int lsc:1;
    unsigned int ma:1;
    unsigned int mc:1;
    unsigned int ca:1;
    unsigned int cc:1;
    unsigned int pp:1;
    unsigned int lamp:3;
} io = {0};

// variables globales
int EstadoActual    = ESTADO_INIT_CONFIG;
int EstadoSiguiente = ESTADO_INIT_CONFIG;
int EstadoAnterior  = ESTADO_INIT_CONFIG;
int cnt_tiempo_ca   = 0;
int error_code      = ERR_SYS_OK;

// prototipos
int Func_ESTADO_INIT_CONFIG();
int Func_ESTADO_CERRANDO();
int Func_ESTADO_CERRADO();
int Func_ESTADO_ABIERTO();
int Func_ESTADO_ABRIENDO();
int Func_ESTADO_PARADO();
int Func_ESTADO_ERROR();

// funciones de setup (simuladas)
void SetupIO(void) {}
void SetupTimer(void) {}
void SetupVariables(void) {}

// simulacion lectura gpio
int esp_gpio_getval(int pin) { return 0; }

// callback de timer
void TimerCallBack(void)
{
    cnt_tiempo_ca++;

    if(esp_gpio_getval(PIN_LSA) == LSA_ACTIVO)
        io.lsa = LSA_ACTIVO;
    else
        io.lsa = LSA_NO_ACTIVO;
}

// main
int main()
{
    while(1)
    {
        if(EstadoSiguiente == ESTADO_INIT_CONFIG)
            EstadoSiguiente = Func_ESTADO_INIT_CONFIG();
        if(EstadoSiguiente == ESTADO_ABIERTO)
            EstadoSiguiente = Func_ESTADO_ABIERTO();
        if(EstadoSiguiente == ESTADO_ABRIENDO)
            EstadoSiguiente = Func_ESTADO_ABRIENDO();
        if(EstadoSiguiente == ESTADO_CERRADO)
            EstadoSiguiente = Func_ESTADO_CERRADO();
        if(EstadoSiguiente == ESTADO_CERRANDO)
            EstadoSiguiente = Func_ESTADO_CERRANDO();
        if(EstadoSiguiente == ESTADO_ERROR)
            EstadoSiguiente = Func_ESTADO_ERROR();
        if(EstadoSiguiente == ESTADO_PARADO)
            EstadoSiguiente = Func_ESTADO_PARADO();
    }
    return 0;
}

// estados

int Func_ESTADO_INIT_CONFIG()
{
    // init
    EstadoAnterior = EstadoActual;
    EstadoActual = ESTADO_INIT_CONFIG;
    SetupIO();
    SetupTimer();
    SetupVariables();

    if((io.lsa == LSA_ACTIVO) && (io.lsc == LSC_ACTIVO))
        return ESTADO_ERROR;
    if(io.lsc == LSC_ACTIVO)
        return ESTADO_CERRADO;
    if(io.lsa == LSA_ACTIVO)
        return ESTADO_ABIERTO;

    return ESTADO_ABIERTO;
}

int Func_ESTADO_CERRADO()
{
    // estado cerrado
    EstadoAnterior = EstadoActual;
    EstadoActual = ESTADO_CERRADO;
    io.mc = MC_OFF;
    io.ma = MC_OFF;
    io.lamp = LAMPARA_OFF;

    while(1)
    {
        if(io.pp == PP_ACTIVO)
        {
            io.pp = PP_NO_ACTIVO;
            return ESTADO_ABRIENDO;
        }
    }
}

int Func_ESTADO_CERRANDO()
{
    // estado cerrando
    EstadoAnterior = EstadoActual;
    EstadoActual = ESTADO_CERRANDO;

    io.ma = MC_OFF;
    io.mc = MC_ON;
    io.lamp = LAMPARA_MOVIMIENTO;
    cnt_tiempo_ca = 0;

    while(1)
    {
        if(cnt_tiempo_ca > TIMER_CA_3min)
        {
            error_code = ERR_SYS_RT;
            return ESTADO_ERROR;
        }
        if(io.lsc == LSC_ACTIVO)
            return ESTADO_CERRADO;
        if(io.pp == PP_ACTIVO)
        {
            io.pp = PP_NO_ACTIVO;
            return ESTADO_PARADO;
        }
    }
}

int Func_ESTADO_ABRIENDO()
{
    // estado abriendo
    EstadoAnterior = EstadoActual;
    EstadoActual = ESTADO_ABRIENDO;

    io.mc = MC_OFF;
    io.ma = MC_ON;
    io.lamp = LAMPARA_MOVIMIENTO;
    cnt_tiempo_ca = 0;

    while(1)
    {
        if(cnt_tiempo_ca > TIMER_CA_3min)
        {
            error_code = ERR_SYS_RT;
            return ESTADO_ERROR;
        }
        if(io.lsa == LSA_ACTIVO)
            return ESTADO_ABIERTO;
        if(io.pp == PP_ACTIVO)
        {
            io.pp = PP_NO_ACTIVO;
            return ESTADO_PARADO;
        }
    }
}

int Func_ESTADO_ABIERTO()
{
    // estado abierto
    EstadoAnterior = EstadoActual;
    EstadoActual = ESTADO_ABIERTO;

    if(io.ftc == FTC_ACTIVO)
        cnt_tiempo_ca = 0;

    if(cnt_tiempo_ca > TIMER_CA_3min)
    {
        error_code = ERR_SYS_RT;
        return ESTADO_ERROR;
    }

    return ESTADO_ABIERTO; // queda abierto si no hay errores
}

int Func_ESTADO_ERROR()
{
    // estado error
    EstadoAnterior = EstadoActual;
    EstadoActual = ESTADO_ERROR;

    while(true)
    {
        if(error_code == ERR_SYS_RT)
        {
            io.lamp = LAMP_ERROR;
            while(1); // error grave
        }

        if(error_code == ERR_SYS_DLSA)
        {
            io.lamp = LAMP_ERROR;
            while(io.lsa == LSA_ACTIVO && io.lsc == LSC_ACTIVO);
            return ESTADO_INIT_CONFIG;
        }
    }
}

int Func_ESTADO_PARADO()
{
    // estado parado
    EstadoAnterior = EstadoActual;
    EstadoActual = ESTADO_PARADO;

    io.ma = MC_OFF;
    io.mc = MC_OFF;
    io.lamp = LAMPARA_PARADA;

    while(1)
    {
        if(io.pp == PP_ACTIVO)
        {
            io.pp = PP_NO_ACTIVO;

            if(io.lsa == LSA_ACTIVO)
                return ESTADO_ABIERTO;
            if(io.lsc == LSC_ACTIVO)
                return ESTADO_CERRADO;

            return ESTADO_ABRIENDO;
        }
    }
}
