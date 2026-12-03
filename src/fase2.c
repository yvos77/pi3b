#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
#include "fase2.h"
#include "agm.h"
#include "clique.h"
#include "leitura.h"
#include "projecao.h"
#include "tempo.h"

typedef struct {
    int k, usuarios, produtos;
    const char *saida;
} Opcoes;

typedef struct {
    const char *algoritmo, *modo;
    int k, n, solicitado, componentes, arestas_agm, tamanho_clique;
    long m, memoria;
    long long peso_total;
    unsigned long long estados;
    double preparo_ms, tempo_ms;
} Medicao;

int fase2_eh_comando(const char *nome) {
    return nome != NULL && (strcmp(nome, "projecao") == 0 ||
           strcmp(nome, "agm") == 0 || strcmp(nome, "clique-exata") == 0 ||
           strcmp(nome, "clique-gulosa") == 0);
}

static int inteiro_positivo(const char *texto, int *valor) {
    char *fim;
    errno = 0;
    long numero = strtol(texto, &fim, 10);
    if (errno || texto == fim || *fim != '\0' || numero <= 0 || numero > INT_MAX) {
        return 0;
    }
    *valor = (int)numero;
    return 1;
}

static int ler_opcoes(int argc, char *argv[], Opcoes *o) {
    int clique = strncmp(argv[3], "clique-", 7) == 0;
    o->k = o->usuarios = o->produtos = 0;
    o->saida = "resultados/fase2";
    if ((strcmp(argv[2], "lista") != 0 && strcmp(argv[2], "matriz") != 0) ||
        strlen(argv[1]) > 200) {
        return 0;
    }
    for (int i = 4; i < argc; i += 2) {
        if (i + 1 >= argc) {
            return 0;
        }
        if (strcmp(argv[i], "--saida") == 0 && argv[i + 1][0] != '\0') {
            o->saida = argv[i + 1];
        } else if (clique && strcmp(argv[i], "--limiar") == 0 && o->k == 0) {
            if (!inteiro_positivo(argv[i + 1], &o->k)) return 0;
        } else if (clique && strcmp(argv[i], "--usuarios") == 0 && o->usuarios == 0) {
            if (!inteiro_positivo(argv[i + 1], &o->usuarios)) return 0;
        } else if (!clique && strcmp(argv[i], "--produtos") == 0 && o->produtos == 0) {
            if (!inteiro_positivo(argv[i + 1], &o->produtos)) return 0;
        } else {
            return 0;
        }
    }
    return strlen(o->saida) < 900;
}

static int criar_pasta(const char *pasta) {
#ifdef _WIN32
    int codigo = _mkdir(pasta);
#else
    int codigo = mkdir(pasta, 0777);
#endif
    return codigo == 0 || errno == EEXIST;
}

static int criar_diretorios(const char *pasta) {
    char caminho[1024];
    size_t tamanho = strlen(pasta);
    if (tamanho == 0 || tamanho >= sizeof(caminho)) return 0;
    memcpy(caminho, pasta, tamanho + 1);
    for (size_t i = 1; i < tamanho; i++) {
        if ((caminho[i] == '/' || caminho[i] == '\\') && caminho[i - 1] != ':') {
            char separador = caminho[i];
            caminho[i] = '\0';
            int sucesso = criar_pasta(caminho);
            caminho[i] = separador;
            if (!sucesso) return 0;
        }
    }
    return criar_pasta(caminho);
}

static GrafoPonderado *prefixo_produtos(GrafoPonderado *g, int limite) {
    if (limite == 0 || limite == g->n) return g;
    GrafoPonderado *subgrafo = grafo_ponderado_criar(limite);
    if (subgrafo == NULL) return NULL;
    for (int u = 0; u < limite; u++) {
        for (int v = u + 1; v < limite; v++) {
            int peso = grafo_ponderado_peso(g, u, v);
            if (peso > 0 && !grafo_ponderado_incrementar_peso(subgrafo, u, v, peso)) {
                grafo_ponderado_liberar(subgrafo);
                return NULL;
            }
        }
    }
    return subgrafo;
}

static GrafoSimilaridade *prefixo_usuarios(GrafoSimilaridade *g, int limite) {
    if (limite == 0 || limite == g->n) return g;
    GrafoSimilaridade *s = calloc(1, sizeof(GrafoSimilaridade));
    if (s == NULL) return NULL;
    s->n = limite;
    s->k = g->k;
    s->criterio = g->criterio;
    s->matriz = malloc((size_t)limite * limite);
    if (g->usuarios_originais != NULL) {
        s->usuarios_originais = malloc((size_t)limite * sizeof(int));
    }
    if (s->matriz == NULL ||
        (g->usuarios_originais != NULL && s->usuarios_originais == NULL)) {
        similaridade_liberar(s);
        return NULL;
    }
    for (int u = 0; u < limite; u++) {
        memcpy(s->matriz + (size_t)u * limite, g->matriz + (size_t)u * g->n,
               (size_t)limite);
        if (s->usuarios_originais != NULL) {
            s->usuarios_originais[u] = g->usuarios_originais[u];
        }
        for (int v = u + 1; v < limite; v++) {
            s->m += s->matriz[(size_t)u * limite + v] != 0;
        }
    }
    return s;
}

static int somar_memoria(size_t grafo, size_t algoritmo, long *total) {
    if (grafo > SIZE_MAX - algoritmo ||
        (uintmax_t)(grafo + algoritmo) > (uintmax_t)LONG_MAX) {
        return 0;
    }
    *total = (long)(grafo + algoritmo);
    return 1;
}

static int gravar_medicao(const Opcoes *o, const Medicao *m, const char *repr,
                         const GrafoSimilaridade *g, const ResultadoClique *r) {
    char caminho[1024], tempos[1024];
    int a = snprintf(caminho, sizeof(caminho), "%s/execucoes.csv", o->saida);
    int b = snprintf(tempos, sizeof(tempos), "%s/tempos.csv", o->saida);
    if (a < 0 || (size_t)a >= sizeof(caminho) || b < 0 ||
        (size_t)b >= sizeof(tempos) || !criar_diretorios(o->saida)) {
        return 0;
    }
    FILE *f = fopen(caminho, "a+");
    if (f == NULL) return 0;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return 0;
    }
    long tamanho = ftell(f);
    if (tamanho < 0) {
        fclose(f);
        return 0;
    }
    if (tamanho == 0) {
        fprintf(f, "algoritmo,modo,k,n_solicitado,v,e,densidade,tempo_preparo_ms,"
                   "tempo_ms,memoria_bytes,componentes,arestas_agm,peso_total,"
                   "clique,estados,vertices_originais\n");
    }
    double densidade = m->n > 1 ? 2.0 * m->m / ((double)m->n * (m->n - 1)) : 0.0;
    fprintf(f, "%s,%s,%d,%d,%d,%ld,%.12f,%.6f,%.6f,%ld,%d,%d,%lld,%d,%llu,\"",
            m->algoritmo, m->modo, m->k, m->solicitado, m->n, m->m, densidade,
            m->preparo_ms, m->tempo_ms, m->memoria, m->componentes,
            m->arestas_agm, m->peso_total, m->tamanho_clique, m->estados);
    if (r != NULL) {
        for (int i = 0; i < r->tamanho; i++) {
            fprintf(f, "%s%d", i == 0 ? "" : " ",
                    similaridade_usuario_original(g, r->vertices[i]));
        }
    }
    fprintf(f, "\"\n");
    int sucesso = !ferror(f);
    if (fclose(f) != 0) sucesso = 0;
    if (sucesso) {
        registrar(tempos, m->algoritmo, repr, m->n, m->m, m->tempo_ms, m->memoria);
    }
    return sucesso;
}

static int executar_produtos(Grafo *original, const Opcoes *o, Medicao *m,
                             const char *repr) {
    if (o->produtos > original->n_produtos) {
        fprintf(stderr, "erro: limite excede os %d produtos do dataset\n", original->n_produtos);
        return 1;
    }
    double inicio = agora_ms();
    GrafoPonderado *completo = projetar_produtos(original);
    if (completo == NULL) return 1;
    GrafoPonderado *g = prefixo_produtos(completo, o->produtos);
    if (g != completo) grafo_ponderado_liberar(completo);
    if (g == NULL) return 1;
    m->n = g->n;
    m->m = g->m;
    m->solicitado = o->produtos > 0 ? o->produtos : g->n;
    m->modo = "produtos";
    m->preparo_ms = agora_ms() - inicio;
    m->memoria = grafo_ponderado_memoria_bytes(g);
    ResultadoAGM *agm = NULL;
    int sucesso = 1;
    if (strcmp(m->algoritmo, "agm") == 0) {
        inicio = agora_ms();
        agm = agm_maxima(g);
        m->tempo_ms = agora_ms() - inicio;
        if (agm == NULL) {
            grafo_ponderado_liberar(g);
            return 1;
        }
        m->componentes = agm->n_componentes;
        m->arestas_agm = agm->n_arestas;
        m->peso_total = agm->peso_total;
        size_t n = (size_t)g->n;
        size_t auxiliar = sizeof(ResultadoAGM) + (n > 0 ? n * (2 * sizeof(int) + 1) : 0)
                        + (n > 1 ? (n - 1) * sizeof(ArestaAGM) : 0);
        sucesso = somar_memoria((size_t)m->memoria, auxiliar, &m->memoria);
    } else {
        m->tempo_ms = m->preparo_ms;
        m->preparo_ms = 0.0;
    }
    if (sucesso) {
        printf("modo: produtos\nvertices: %d   arestas: %ld\n", m->n, m->m);
        if (agm != NULL) {
            printf("componentes: %d   arestas_agm: %d   peso_total: %lld\n",
                   m->componentes, m->arestas_agm, m->peso_total);
        }
        printf("tempo_ms: %.6f   preparo_ms: %.6f   memoria_bytes: %ld\n",
               m->tempo_ms, m->preparo_ms, m->memoria);
        sucesso = gravar_medicao(o, m, repr, NULL, NULL);
    }
    agm_liberar(agm);
    grafo_ponderado_liberar(g);
    return sucesso ? 0 : 1;
}

static int executar_clique(Grafo *original, const Opcoes *o, Medicao *m,
                           const char *repr) {
    double inicio = agora_ms();
    GrafoSimilaridade *completo = o->k > 0 ? construir_similaridade_limiar(original, o->k)
                                          : construir_similaridade_exata_10(original);
    if (completo == NULL) return 1;
    if (o->usuarios > completo->n) {
        fprintf(stderr, "erro: limite excede os %d vertices deste modo\n", completo->n);
        similaridade_liberar(completo);
        return 1;
    }
    GrafoSimilaridade *g = prefixo_usuarios(completo, o->usuarios);
    if (g != completo) similaridade_liberar(completo);
    if (g == NULL) return 1;
    m->preparo_ms = agora_ms() - inicio;
    ResultadoClique *r = strcmp(m->algoritmo, "clique-exata") == 0
                       ? clique_maxima_exata(g) : clique_gulosa(g);
    if (r == NULL) {
        similaridade_liberar(g);
        return 1;
    }
    m->n = g->n;
    m->m = g->m;
    m->k = g->k;
    m->modo = o->k > 0 ? "auxiliar_limiar" : "oficial_exato_10";
    m->solicitado = o->usuarios > 0 ? o->usuarios : g->n;
    m->tempo_ms = r->tempo_ms;
    m->tamanho_clique = r->tamanho;
    m->estados = r->estados;
    size_t n = (size_t)g->n;
    size_t memoria = sizeof(GrafoSimilaridade) + n * n;
    if (g->usuarios_originais != NULL) memoria += n * sizeof(int);
    int sucesso = somar_memoria(memoria, (size_t)r->memoria_bytes, &m->memoria);
    if (sucesso) {
        printf("modo: %s   k: %d\nvertices: %d   arestas: %ld   densidade: %.12f\n",
               m->modo, m->k, g->n, g->m, similaridade_densidade(g));
        printf("clique: %d   estados: %llu\nusuarios_originais:", r->tamanho, r->estados);
        for (int i = 0; i < r->tamanho; i++) {
            printf(" %d", similaridade_usuario_original(g, r->vertices[i]));
        }
        printf("\ntempo_ms: %.6f   preparo_ms: %.6f   memoria_bytes: %ld\n",
               m->tempo_ms, m->preparo_ms, m->memoria);
        sucesso = gravar_medicao(o, m, repr, g, r);
    }
    clique_liberar(r);
    similaridade_liberar(g);
    return sucesso ? 0 : 1;
}

int fase2_executar(int argc, char *argv[]) {
    Opcoes opcoes;
    if (argc < 4 || !ler_opcoes(argc, argv, &opcoes)) {
        fprintf(stderr, "erro: opcoes invalidas da Fase II\n"
                "projecao/agm: [--produtos N] [--saida PASTA]\n"
                "clique-exata/clique-gulosa: [--limiar K] [--usuarios N] [--saida PASTA]\n"
                "Clique sem --limiar usa o criterio oficial: cesta identica de exatamente 10.\n");
        return 1;
    }
    int tipo = strcmp(argv[2], "matriz") == 0 ? MATRIZ : LISTA;
    Grafo *original = ler_dataset(argv[1], tipo);
    if (original == NULL) {
        fprintf(stderr, "erro ao ler o dataset em %s\n", argv[1]);
        return 1;
    }
    Medicao medicao = {0};
    medicao.algoritmo = argv[3];
    medicao.componentes = medicao.arestas_agm = medicao.tamanho_clique = -1;
    medicao.peso_total = -1;
    int codigo = strncmp(argv[3], "clique-", 7) == 0
               ? executar_clique(original, &opcoes, &medicao, argv[2])
               : executar_produtos(original, &opcoes, &medicao, argv[2]);
    grafo_liberar(original);
    if (codigo != 0) {
        fprintf(stderr, "erro ao executar ou registrar %s\n", argv[3]);
    }
    return codigo;
}
