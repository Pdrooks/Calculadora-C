#include "calculadora.h"
#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct
{
    float dados[512];
    int topo;
} PilhaVal;

typedef struct
{
    char str[512];
    int prio;
} ElementoStr;

typedef struct
{
    ElementoStr dados[512];
    int topo;
} PilhaStr;

static void empilhaVal(PilhaVal *p, float v)
{
    p->dados[++(p->topo)] = v;
}

static float desempilhaVal(PilhaVal *p)
{
    return p->dados[(p->topo)--];
}

static void empilhaStr(PilhaStr *p, const char *s, int prio)
{
    p->topo++;
    strcpy(p->dados[p->topo].str, s);
    p->dados[p->topo].prio = prio;
}

static ElementoStr desempilhaStr(PilhaStr *p)
{
    return p->dados[(p->topo)--];
}

static bool temValores(const PilhaVal *p, int n)
{
    return p->topo >= n - 1;
}

static bool temElementos(const PilhaStr *p, int n)
{
    return p->topo >= n - 1;
}

static int obterPrioridade(const char *op, bool ehFunc)
{
    if (ehFunc)
        return 4;
    if (strcmp(op, "^") == 0)
        return 3;
    if (strcmp(op, "*") == 0 || strcmp(op, "/") == 0)
        return 2;
    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0)
        return 1;
    return 0;
}

static bool ehNumero(const char *token)
{
    char *fim = NULL;
    strtod(token, &fim);
    return fim != token && fim != NULL && *fim == '\0';
}

static bool ehOperador(const char *token)
{
    return strlen(token) == 1 && (strchr("+-*/^", token[0]) != NULL);
}

static bool ehOperadorChar(char c)
{
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '^';
}

static bool ehFunc(const char *token)
{
    return strcmp(token, "raiz") == 0 || strcmp(token, "sen") == 0 || strcmp(token, "cos") == 0 || strcmp(token, "tg") == 0 || strcmp(token, "log") == 0;
}

static bool appendToken(char *dest, int *len, const char *token)
{
    int tLen = (int)strlen(token);
    if (*len + tLen + 1 >= 512)
        return false;
    if (*len > 0)
        dest[(*len)++] = ' ';
    memcpy(dest + *len, token, tLen);
    *len += tLen;
    dest[*len] = '\0';
    return true;
}

float getValorPosFixa(char *StrPosFixa)
{
    PilhaVal p;
    p.topo = -1;
    char copia[512];
    strncpy(copia, StrPosFixa, sizeof(copia));
    copia[sizeof(copia) - 1] = '\0';

    char *token = strtok(copia, " ");
    while (token != NULL)
    {
        if (ehNumero(token))
        {
            empilhaVal(&p, (float)strtod(token, NULL));
        }
        else if (ehFunc(token))
        {
            if (!temValores(&p, 1))
                return NAN;
            float v = desempilhaVal(&p);
            if (strcmp(token, "raiz") == 0)
                empilhaVal(&p, v < 0 ? NAN : sqrtf(v));
            else if (strcmp(token, "sen") == 0)
                empilhaVal(&p, sinf((float)(v * M_PI / 180.0f)));
            else if (strcmp(token, "cos") == 0)
                empilhaVal(&p, cosf((float)(v * M_PI / 180.0f)));
            else if (strcmp(token, "tg") == 0)
                empilhaVal(&p, tanf((float)(v * M_PI / 180.0f)));
            else if (strcmp(token, "log") == 0)
                empilhaVal(&p, v <= 0 ? NAN : log10f(v));
        }
        else if (ehOperador(token))
        {
            if (!temValores(&p, 2))
                return NAN;
            float v2 = desempilhaVal(&p);
            float v1 = desempilhaVal(&p);
            if (strcmp(token, "+") == 0)
                empilhaVal(&p, v1 + v2);
            else if (strcmp(token, "-") == 0)
                empilhaVal(&p, v1 - v2);
            else if (strcmp(token, "*") == 0)
                empilhaVal(&p, v1 * v2);
            else if (strcmp(token, "/") == 0)
                empilhaVal(&p, v2 == 0 ? NAN : v1 / v2);
            else if (strcmp(token, "^") == 0)
                empilhaVal(&p, powf(v1, v2));
        }
        else
        {
            return NAN;
        }
        token = strtok(NULL, " ");
    }

    if (p.topo != 0)
        return NAN;

    return desempilhaVal(&p);
}

char *getFormaInFixa(char *Str)
{
    static char resultado[512];
    PilhaStr p;
    p.topo = -1;
    char copia[512];
    strncpy(copia, Str, sizeof(copia));
    copia[sizeof(copia) - 1] = '\0';

    char *token = strtok(copia, " ");
    while (token != NULL)
    {
        if (ehNumero(token))
        {
            empilhaStr(&p, token, 10);
        }
        else if (ehFunc(token))
        {
            if (!temElementos(&p, 1))
                return NULL;
            ElementoStr v = desempilhaStr(&p);
            char buf[512];
            snprintf(buf, sizeof(buf), "%s(%s)", token, v.str);
            empilhaStr(&p, buf, 10);
        }
        else if (ehOperador(token))
        {
            if (!temElementos(&p, 2))
                return NULL;
            ElementoStr v2 = desempilhaStr(&p);
            ElementoStr v1 = desempilhaStr(&p);
            int pr = obterPrioridade(token, false);
            char t1[512], t2[512];
            strcpy(t1, v1.str);
            strcpy(t2, v2.str);

            if (v1.prio < pr || (v1.prio == pr && strcmp(token, "^") == 0))
            {
                char temp[512];
                snprintf(temp, sizeof(temp), "(%s)", t1);
                strcpy(t1, temp);
            }
            if (v2.prio < pr || (v2.prio == pr && (strcmp(token, "-") == 0 || strcmp(token, "/") == 0)))
            {
                char temp[512];
                snprintf(temp, sizeof(temp), "(%s)", t2);
                strcpy(t2, temp);
            }

            char buf[512];
            snprintf(buf, sizeof(buf), "%s%s%s", t1, token, t2);
            empilhaStr(&p, buf, pr);
        }
        else
        {
            return NULL;
        }
        token = strtok(NULL, " ");
    }

    if (p.topo != 0)
        return NULL;

    strcpy(resultado, p.dados[p.topo].str);
    return resultado;
}

char *getFormaPosFixa(char *Str)
{
    static char saida[512];
    PilhaStr ops;
    ops.topo = -1;
    int lenOut = 0;
    size_t i = 0;
    size_t n = strlen(Str);
    enum
    {
        PT_NENHUM,
        PT_OPERANDO,
        PT_OPERADOR,
        PT_PARENTESE_ABRE
    } prev = PT_NENHUM;

    while (i < n)
    {
        char c = Str[i];
        if (isspace((unsigned char)c))
        {
            i++;
            continue;
        }

        bool esperandoOperando = (prev == PT_NENHUM || prev == PT_OPERADOR || prev == PT_PARENTESE_ABRE);

        if (c == '-' && esperandoOperando && (i + 1 < n) && (isdigit((unsigned char)Str[i + 1]) || Str[i + 1] == '.'))
        {
            size_t inicio = i;
            i++; // consome '-'
            while (i < n && (isdigit((unsigned char)Str[i]) || Str[i] == '.'))
                i++;
            char numero[64];
            size_t tam = i - inicio;
            if (tam >= sizeof(numero))
                return NULL;
            memcpy(numero, &Str[inicio], tam);
            numero[tam] = '\0';
            if (!appendToken(saida, &lenOut, numero))
                return NULL;
            prev = PT_OPERANDO;
            continue;
        }

        if (isdigit((unsigned char)c) || c == '.')
        {
            size_t inicio = i;
            while (i < n && (isdigit((unsigned char)Str[i]) || Str[i] == '.'))
                i++;
            char numero[64];
            size_t tam = i - inicio;
            if (tam >= sizeof(numero))
                return NULL;
            memcpy(numero, &Str[inicio], tam);
            numero[tam] = '\0';
            if (!appendToken(saida, &lenOut, numero))
                return NULL;
            prev = PT_OPERANDO;
            continue;
        }

        if (isalpha((unsigned char)c))
        {
            size_t inicio = i;
            while (i < n && isalpha((unsigned char)Str[i]))
                i++;
            char func[16];
            size_t tam = i - inicio;
            if (tam >= sizeof(func))
                return NULL;
            memcpy(func, &Str[inicio], tam);
            func[tam] = '\0';
            if (!ehFunc(func))
                return NULL;
            empilhaStr(&ops, func, obterPrioridade(func, true));
            prev = PT_OPERADOR;
            continue;
        }

        if (c == '(')
        {
            empilhaStr(&ops, "(", 0);
            i++;
            prev = PT_PARENTESE_ABRE;
            continue;
        }

        if (c == ')')
        {
            while (ops.topo >= 0 && strcmp(ops.dados[ops.topo].str, "(") != 0)
            {
                if (!appendToken(saida, &lenOut, desempilhaStr(&ops).str))
                    return NULL;
            }
            if (ops.topo < 0)
                return NULL; // parênteses desencontrados
            desempilhaStr(&ops); // remove "("
            if (ops.topo >= 0 && ehFunc(ops.dados[ops.topo].str))
            {
                if (!appendToken(saida, &lenOut, desempilhaStr(&ops).str))
                    return NULL;
            }
            i++;
            prev = PT_OPERANDO;
            continue;
        }

        if (ehOperadorChar(c))
        {
            char op[2] = {c, '\0'};
            int pr = obterPrioridade(op, false);
            while (ops.topo >= 0 && strcmp(ops.dados[ops.topo].str, "(") != 0)
            {
                int topoPr = ops.dados[ops.topo].prio;
                bool direitaAssoc = (c == '^');
                if (topoPr > pr || (!direitaAssoc && topoPr == pr))
                {
                    if (!appendToken(saida, &lenOut, desempilhaStr(&ops).str))
                        return NULL;
                }
                else
                {
                    break;
                }
            }
            empilhaStr(&ops, op, pr);
            i++;
            prev = PT_OPERADOR;
            continue;
        }

        return NULL; // caractere inválido
    }

    while (ops.topo >= 0)
    {
        if (strcmp(ops.dados[ops.topo].str, "(") == 0)
            return NULL;
        if (!appendToken(saida, &lenOut, desempilhaStr(&ops).str))
            return NULL;
    }

    return lenOut == 0 ? NULL : saida;
}
