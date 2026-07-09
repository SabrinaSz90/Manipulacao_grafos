#include "grafo.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Definicao da estrutura interna do grafo
struct Grafo {
    int num_vertices;
    int num_arestas;
    Representacao rep;
    bool** matriz;
    int** lista;
    int* graus;
};

// ==================== FUNCOES AUXILIARES ====================

static int comparar_int(const void* a, const void* b) {
    return (*(int*)a - *(int*)b);
}

static void* malloc_safe(size_t size) {
    void* ptr = malloc(size);
    if (!ptr) {
        fprintf(stderr, "Erro: falha na alocacao de memoria\n");
        exit(EXIT_FAILURE);
    }
    return ptr;
}

// ==================== CRIACAO E DESTRUICAO ====================

Grafo* grafo_criar(int num_vertices, Representacao rep) {
    Grafo* g = malloc_safe(sizeof(Grafo));
    int i;
    
    g->num_vertices = num_vertices;
    g->num_arestas = 0;
    g->rep = rep;
    g->graus = calloc(num_vertices, sizeof(int));
    
    if (rep == MATRIZ_ADJ) {
        g->matriz = malloc_safe(num_vertices * sizeof(bool*));
        for (i = 0; i < num_vertices; i++) {
            g->matriz[i] = calloc(num_vertices, sizeof(bool));
        }
        g->lista = NULL;
    } else {
        g->lista = malloc_safe(num_vertices * sizeof(int*));
        for (i = 0; i < num_vertices; i++) {
            g->lista[i] = NULL;
        }
        g->matriz = NULL;
    }
    
    return g;
}

void grafo_destruir(Grafo* g) {
    int i;
    
    if (!g) return;
    
    if (g->rep == MATRIZ_ADJ) {
        for (i = 0; i < g->num_vertices; i++) {
            free(g->matriz[i]);
        }
        free(g->matriz);
    } else {
        for (i = 0; i < g->num_vertices; i++) {
            free(g->lista[i]);
        }
        free(g->lista);
    }
    
    free(g->graus);
    free(g);
}

Representacao grafo_representacao(Grafo* g) {
    return g->rep;
}

// ==================== FUNCAO DE MEDICAO DE MEMORIA ====================

size_t grafo_tamanho_memoria(Grafo* g) {
    int i;
    size_t total = 0;
    
    if (!g) return 0;
    
    total += sizeof(Grafo);
    total += g->num_vertices * sizeof(int);
    
    if (g->rep == MATRIZ_ADJ) {
        total += g->num_vertices * sizeof(bool*);
        for (i = 0; i < g->num_vertices; i++) {
            total += g->num_vertices * sizeof(bool);
        }
    } else {
        total += g->num_vertices * sizeof(int*);
        for (i = 0; i < g->num_vertices; i++) {
            if (g->lista[i]) {
                int tamanho = 0;
                while (g->lista[i][tamanho] != -1) tamanho++;
                total += (tamanho + 1) * sizeof(int);
            }
        }
    }
    
    return total;
}

// ==================== OPERACOES BASICAS ====================

bool grafo_adicionar_aresta(Grafo* g, int u, int v) {
    int i;
    int tamanho_atual;
    int* lista;
    
    if (u < 0 || u >= g->num_vertices || v < 0 || v >= g->num_vertices)
        return false;
    if (u == v) return false;
    
    if (g->rep == MATRIZ_ADJ) {
        if (g->matriz[u][v]) return false;
        g->matriz[u][v] = true;
        g->matriz[v][u] = true;
    } else {
        int* adj = g->lista[u];
        for (i = 0; adj && adj[i] != -1; i++) {
            if (adj[i] == v) return false;
        }
        
        tamanho_atual = 0;
        lista = g->lista[u];
        while (lista && lista[tamanho_atual] != -1) tamanho_atual++;
        
        g->lista[u] = realloc(g->lista[u], (tamanho_atual + 2) * sizeof(int));
        g->lista[u][tamanho_atual] = v;
        g->lista[u][tamanho_atual + 1] = -1;
        
        tamanho_atual = 0;
        lista = g->lista[v];
        while (lista && lista[tamanho_atual] != -1) tamanho_atual++;
        
        g->lista[v] = realloc(g->lista[v], (tamanho_atual + 2) * sizeof(int));
        g->lista[v][tamanho_atual] = u;
        g->lista[v][tamanho_atual + 1] = -1;
    }
    
    g->graus[u]++;
    g->graus[v]++;
    g->num_arestas++;
    return true;
}

bool grafo_tem_aresta(Grafo* g, int u, int v) {
    int i;
    
    if (u < 0 || u >= g->num_vertices || v < 0 || v >= g->num_vertices)
        return false;
    
    if (g->rep == MATRIZ_ADJ) {
        return g->matriz[u][v];
    } else {
        int* adj = g->lista[u];
        for (i = 0; adj && adj[i] != -1; i++) {
            if (adj[i] == v) return true;
        }
        return false;
    }
}

int grafo_grau_vertice(Grafo* g, int v) {
    if (v < 0 || v >= g->num_vertices) return -1;
    return g->graus[v];
}

int grafo_num_vertices(Grafo* g) { return g->num_vertices; }
int grafo_num_arestas(Grafo* g) { return g->num_arestas; }

// ==================== CARREGAR ARQUIVO ====================

Grafo* grafo_carregar_arquivo(const char* nome_arquivo, Representacao rep) {
    FILE* arquivo = fopen(nome_arquivo, "r");
    if (!arquivo) {
        fprintf(stderr, "Erro: nao foi possivel abrir o arquivo %s\n", nome_arquivo);
        return NULL;
    }
    
    int num_vertices;
    if (fscanf(arquivo, "%d", &num_vertices) != 1) {
        fclose(arquivo);
        return NULL;
    }
    
    Grafo* g = grafo_criar(num_vertices, rep);
    
    int u, v;
    while (fscanf(arquivo, "%d %d", &u, &v) == 2) {
        u--; v--;
        grafo_adicionar_aresta(g, u, v);
    }
    
    fclose(arquivo);
    return g;
}

// ==================== FUNCOES PARA MULTIPLOS GRAFOS ====================

ListaGrafos* carregar_multiplos_grafos(const char** nomes_arquivos, int num_arquivos, Representacao rep) {
    int i;
    ListaGrafos* lista = malloc_safe(sizeof(ListaGrafos));
    
    lista->num_grafos = num_arquivos;
    lista->grafos = malloc_safe(num_arquivos * sizeof(Grafo*));
    lista->nomes_arquivos = malloc_safe(num_arquivos * sizeof(char*));
    
    for (i = 0; i < num_arquivos; i++) {
        lista->nomes_arquivos[i] = malloc_safe(strlen(nomes_arquivos[i]) + 1);
        strcpy(lista->nomes_arquivos[i], nomes_arquivos[i]);
        lista->grafos[i] = grafo_carregar_arquivo(nomes_arquivos[i], rep);
        
        if (!lista->grafos[i]) {
            fprintf(stderr, "Erro ao carregar %s\n", nomes_arquivos[i]);
        }
    }
    
    return lista;
}

void destruir_lista_grafos(ListaGrafos* lista) {
    int i;
    
    if (!lista) return;
    
    for (i = 0; i < lista->num_grafos; i++) {
        grafo_destruir(lista->grafos[i]);
        free(lista->nomes_arquivos[i]);
    }
    
    free(lista->grafos);
    free(lista->nomes_arquivos);
    free(lista);
}

// ==================== ESTATISTICAS ====================

EstatisticasGrafo grafo_estatisticas(Grafo* g) {
    EstatisticasGrafo est;
    int i;
    long long soma_graus = 0;
    
    est.num_vertices = g->num_vertices;
    est.num_arestas = g->num_arestas;
    
    if (g->num_vertices == 0) {
        est.grau_min = est.grau_max = 0;
        est.grau_medio = est.mediana_grau = 0;
        return est;
    }
    
    int* graus_ordenados = malloc_safe(g->num_vertices * sizeof(int));
    for (i = 0; i < g->num_vertices; i++) {
        graus_ordenados[i] = g->graus[i];
    }
    
    qsort(graus_ordenados, g->num_vertices, sizeof(int), comparar_int);
    
    est.grau_min = graus_ordenados[0];
    est.grau_max = graus_ordenados[g->num_vertices - 1];
    
    for (i = 0; i < g->num_vertices; i++) {
        soma_graus += graus_ordenados[i];
    }
    est.grau_medio = (double)soma_graus / g->num_vertices;
    
    if (g->num_vertices % 2 == 1) {
        est.mediana_grau = graus_ordenados[g->num_vertices / 2];
    } else {
        est.mediana_grau = (graus_ordenados[g->num_vertices / 2 - 1] + 
                           graus_ordenados[g->num_vertices / 2]) / 2.0;
    }
    
    free(graus_ordenados);
    return est;
}

// ==================== SALVAR RELATORIO COMPLETO ====================

void grafo_salvar_relatorio(Grafo* g, const char* nome_arquivo) {
    int i, j;
    FILE* arquivo = fopen(nome_arquivo, "w");
    if (!arquivo) {
        fprintf(stderr, "Erro: nao foi possivel criar o arquivo %s\n", nome_arquivo);
        return;
    }
    
    // Cabecalho
    fprintf(arquivo, "============================================================\n");
    fprintf(arquivo, "RELATORIO COMPLETO DO GRAFO\n");
    fprintf(arquivo, "============================================================\n\n");
    
    // ============ 1. INFORMACOES BASICAS ============
    fprintf(arquivo, "1. INFORMACOES BASICAS\n");
    fprintf(arquivo, "------------------------------------------------------------\n");
    fprintf(arquivo, "Numero de vertices: %d\n", g->num_vertices);
    fprintf(arquivo, "Numero de arestas: %d\n", g->num_arestas);
    fprintf(arquivo, "Representacao: %s\n", 
            g->rep == MATRIZ_ADJ ? "Matriz de Adjacencia" : "Lista de Adjacencia");
    fprintf(arquivo, "Memoria utilizada: %.2f MB (%.2f KB)\n", 
            grafo_tamanho_memoria(g) / (1024.0 * 1024.0),
            grafo_tamanho_memoria(g) / 1024.0);
    
    // ============ 2. GRAUS ============
    fprintf(arquivo, "\n2. GRAUS\n");
    fprintf(arquivo, "------------------------------------------------------------\n");
    EstatisticasGrafo est = grafo_estatisticas(g);
    fprintf(arquivo, "Grau minimo: %d\n", est.grau_min);
    fprintf(arquivo, "Grau maximo: %d\n", est.grau_max);
    fprintf(arquivo, "Grau medio: %.2f\n", est.grau_medio);
    fprintf(arquivo, "Mediana do grau: %.2f\n", est.mediana_grau);
    
    // Lista de graus de cada vertice
    fprintf(arquivo, "\nGraus por vertice:\n");
    for (i = 0; i < g->num_vertices; i++) {
        fprintf(arquivo, "  Vertice %d: grau %d\n", i + 1, g->graus[i]);
    }
    
    // ============ 3. COMPONENTES CONEXAS ============
    fprintf(arquivo, "\n3. COMPONENTES CONEXAS\n");
    fprintf(arquivo, "------------------------------------------------------------\n");
    
    ComponentesConexas* comp = grafo_componentes_conexas(g);
    fprintf(arquivo, "Numero de componentes: %d\n", comp->num_componentes);
    
    if (comp->num_componentes > 0) {
        fprintf(arquivo, "Maior componente: %d vertices\n", comp->tamanhos[0]);
        fprintf(arquivo, "Menor componente: %d vertices\n", comp->tamanhos[comp->num_componentes - 1]);
    }
    
    fprintf(arquivo, "\nLista de componentes (ordenadas por tamanho):\n");
    for (i = 0; i < comp->num_componentes; i++) {
        fprintf(arquivo, "\nComponente %d (tamanho = %d vertices):\n", i + 1, comp->tamanhos[i]);
        fprintf(arquivo, "  Vertices: ");
        for (j = 0; j < comp->tamanhos[i]; j++) {
            fprintf(arquivo, "%d ", comp->vertices_componente[i][j] + 1);
        }
        fprintf(arquivo, "\n");
    }
    
    // ============ 4. DIAMETRO ============
    fprintf(arquivo, "\n4. DIAMETRO\n");
    fprintf(arquivo, "------------------------------------------------------------\n");
    int diametro_exato = grafo_diametro(g);
    int diametro_aprox = grafo_diametro_aproximado(g);
    fprintf(arquivo, "Diametro exato: %d\n", diametro_exato);
    fprintf(arquivo, "Diametro aproximado: %d\n", diametro_aprox);
    
    // ============ 5. ARVORES DE BUSCA ============
    fprintf(arquivo, "\n5. ARVORES DE BUSCA\n");
    fprintf(arquivo, "------------------------------------------------------------\n");
    
    int vertices_especificos[] = {9, 19, 29};
    int inicios[] = {0, 1, 2};
    const char* nomes_inicio[] = {"1", "2", "3"};
    const char* nomes_vertice[] = {"10", "20", "30"};
    
    fprintf(arquivo, "Pais dos vertices 10, 20, 30 nas arvores de busca:\n\n");
    
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (vertices_especificos[i] < g->num_vertices && 
                inicios[j] < g->num_vertices) {
                
                ResultadoBusca* bfs = grafo_bfs(g, inicios[j]);
                ResultadoBusca* dfs = grafo_dfs(g, inicios[j]);
                
                fprintf(arquivo, "Raiz = %s:\n", nomes_inicio[j]);
                fprintf(arquivo, "  Vertice %s: pai na BFS = %d, pai na DFS = %d\n",
                        nomes_vertice[i],
                        bfs->pai[vertices_especificos[i]] + 1,
                        dfs->pai[vertices_especificos[i]] + 1);
                
                grafo_destruir_resultado_busca(bfs);
                grafo_destruir_resultado_busca(dfs);
            }
        }
    }
    
    // ============ 6. DISTANCIAS ============
    fprintf(arquivo, "\n6. DISTANCIAS\n");
    fprintf(arquivo, "------------------------------------------------------------\n");
    
    int pares[][2] = {{9, 19}, {9, 29}, {19, 29}};
    for (i = 0; i < 3; i++) {
        if (pares[i][0] < g->num_vertices && pares[i][1] < g->num_vertices) {
            int dist = grafo_distancia(g, pares[i][0], pares[i][1]);
            fprintf(arquivo, "Distancia entre %d e %d: %d\n", 
                    pares[i][0] + 1, pares[i][1] + 1, dist);
        }
    }
    fclose(arquivo);
    grafo_destruir_componentes(comp);
}

// ==================== BUSCA EM LARGURA (BFS) ====================

ResultadoBusca* grafo_bfs(Grafo* g, int inicio) {
    int i;
    int frente, tras, ordem;
    int u, v;
    
    if (inicio < 0 || inicio >= g->num_vertices) return NULL;
    
    ResultadoBusca* r = malloc_safe(sizeof(ResultadoBusca));
    r->num_vertices = g->num_vertices;
    r->pai = malloc_safe(g->num_vertices * sizeof(int));
    r->nivel = malloc_safe(g->num_vertices * sizeof(int));
    r->ordem_visita = malloc_safe(g->num_vertices * sizeof(int));
    
    for (i = 0; i < g->num_vertices; i++) {
        r->pai[i] = -1;
        r->nivel[i] = -1;
        r->ordem_visita[i] = -1;
    }
    
    int* fila = malloc_safe(g->num_vertices * sizeof(int));
    frente = 0;
    tras = 0;
    ordem = 0;
    
    r->nivel[inicio] = 0;
    r->pai[inicio] = inicio;
    fila[tras++] = inicio;
    r->ordem_visita[ordem++] = inicio;
    
    while (frente < tras) {
        u = fila[frente++];
        
        if (g->rep == MATRIZ_ADJ) {
            for (v = 0; v < g->num_vertices; v++) {
                if (g->matriz[u][v] && r->nivel[v] == -1) {
                    r->nivel[v] = r->nivel[u] + 1;
                    r->pai[v] = u;
                    fila[tras++] = v;
                    r->ordem_visita[ordem++] = v;
                }
            }
        } else {
            int* adj = g->lista[u];
            for (i = 0; adj && adj[i] != -1; i++) {
                v = adj[i];
                if (r->nivel[v] == -1) {
                    r->nivel[v] = r->nivel[u] + 1;
                    r->pai[v] = u;
                    fila[tras++] = v;
                    r->ordem_visita[ordem++] = v;
                }
            }
        }
    }
    
    free(fila);
    return r;
}

// ==================== BUSCA EM PROFUNDIDADE (DFS) ====================

ResultadoBusca* grafo_dfs(Grafo* g, int inicio) {
    int i;
    int topo, ordem;
    int u, v;
    int encontrou;
    
    if (inicio < 0 || inicio >= g->num_vertices) return NULL;
    
    ResultadoBusca* r = malloc_safe(sizeof(ResultadoBusca));
    r->num_vertices = g->num_vertices;
    r->pai = malloc_safe(g->num_vertices * sizeof(int));
    r->nivel = malloc_safe(g->num_vertices * sizeof(int));
    r->ordem_visita = malloc_safe(g->num_vertices * sizeof(int));
    
    for (i = 0; i < g->num_vertices; i++) {
        r->pai[i] = -1;
        r->nivel[i] = -1;
        r->ordem_visita[i] = -1;
    }
    
    int* pilha = malloc_safe(g->num_vertices * sizeof(int));
    int* iterator_idx = malloc_safe(g->num_vertices * sizeof(int));
    topo = 0;
    ordem = 0;
    
    pilha[topo++] = inicio;
    r->pai[inicio] = inicio;
    r->nivel[inicio] = 0;
    r->ordem_visita[ordem++] = inicio;
    
    for (i = 0; i < g->num_vertices; i++) {
        iterator_idx[i] = 0;
    }
    
    while (topo > 0) {
        u = pilha[topo - 1];
        v = -1;
        encontrou = 0;
        
        if (g->rep == MATRIZ_ADJ) {
            while (iterator_idx[u] < g->num_vertices) {
                if (g->matriz[u][iterator_idx[u]] && r->pai[iterator_idx[u]] == -1) {
                    v = iterator_idx[u];
                    encontrou = 1;
                    iterator_idx[u]++;
                    break;
                }
                iterator_idx[u]++;
            }
        } else {
            int* adj = g->lista[u];
            while (adj && adj[iterator_idx[u]] != -1) {
                int candidato = adj[iterator_idx[u]];
                if (r->pai[candidato] == -1) {
                    v = candidato;
                    encontrou = 1;
                    iterator_idx[u]++;
                    break;
                }
                iterator_idx[u]++;
            }
        }
        
        if (encontrou) {
            r->pai[v] = u;
            r->nivel[v] = r->nivel[u] + 1;
            r->ordem_visita[ordem++] = v;
            pilha[topo++] = v;
        } else {
            topo--;
        }
    }
    
    free(pilha);
    free(iterator_idx);
    return r;
}

// ==================== FUNCOES DE SALVAMENTO ====================

void grafo_salvar_arvore_busca(ResultadoBusca* resultado, const char* nome_arquivo, int inicio) {
    int i;
    FILE* arquivo = fopen(nome_arquivo, "w");
    if (!arquivo) {
        fprintf(stderr, "Erro: nao foi possivel criar o arquivo %s\n", nome_arquivo);
        return;
    }
    
    fprintf(arquivo, "Arvore de Busca (raiz = %d)\n", inicio + 1);
    fprintf(arquivo, "Vertice\tPai\tNivel\n");
    
    for (i = 0; i < resultado->num_vertices; i++) {
        fprintf(arquivo, "%d\t%d\t%d\n", i + 1, resultado->pai[i] + 1, resultado->nivel[i]);
    }
    
    fclose(arquivo);
}

// ==================== DISTANCIAS E DIAMETRO ====================

int grafo_distancia(Grafo* g, int u, int v) {
    ResultadoBusca* bfs = grafo_bfs(g, u);
    int dist = bfs->nivel[v];
    grafo_destruir_resultado_busca(bfs);
    return dist;
}

int grafo_diametro(Grafo* g) {
    int i, j;
    int diametro = 0;
    
    for (i = 0; i < g->num_vertices; i++) {
        ResultadoBusca* bfs = grafo_bfs(g, i);
        for (j = 0; j < g->num_vertices; j++) {
            if (bfs->nivel[j] > diametro) {
                diametro = bfs->nivel[j];
            }
        }
        grafo_destruir_resultado_busca(bfs);
    }
    
    return diametro;
}

int grafo_diametro_aproximado(Grafo* g) {
    int i;
    int mais_distante = 0;
    
    if (g->num_vertices == 0) return 0;
    
    ResultadoBusca* bfs1 = grafo_bfs(g, 0);
    for (i = 1; i < g->num_vertices; i++) {
        if (bfs1->nivel[i] > bfs1->nivel[mais_distante]) {
            mais_distante = i;
        }
    }
    grafo_destruir_resultado_busca(bfs1);
    
    ResultadoBusca* bfs2 = grafo_bfs(g, mais_distante);
    int diametro = 0;
    for (i = 0; i < g->num_vertices; i++) {
        if (bfs2->nivel[i] > diametro) {
            diametro = bfs2->nivel[i];
        }
    }
    grafo_destruir_resultado_busca(bfs2);
    
    return diametro;
}

// ==================== COMPONENTES CONEXAS ====================

ComponentesConexas* grafo_componentes_conexas(Grafo* g) {
    int i, j;
    int frente, tras;
    int u, v;
    
    ComponentesConexas* comp = malloc_safe(sizeof(ComponentesConexas));
    comp->num_componentes = 0;
    
    bool* visitado = calloc(g->num_vertices, sizeof(bool));
    int* comp_id = malloc_safe(g->num_vertices * sizeof(int));
    
    for (i = 0; i < g->num_vertices; i++) {
        if (!visitado[i]) {
            int* fila = malloc_safe(g->num_vertices * sizeof(int));
            frente = 0;
            tras = 0;
            
            fila[tras++] = i;
            visitado[i] = true;
            comp_id[i] = comp->num_componentes;
            
            while (frente < tras) {
                u = fila[frente++];
                
                if (g->rep == MATRIZ_ADJ) {
                    for (v = 0; v < g->num_vertices; v++) {
                        if (g->matriz[u][v] && !visitado[v]) {
                            visitado[v] = true;
                            comp_id[v] = comp->num_componentes;
                            fila[tras++] = v;
                        }
                    }
                } else {
                    int* adj = g->lista[u];
                    for (j = 0; adj && adj[j] != -1; j++) {
                        v = adj[j];
                        if (!visitado[v]) {
                            visitado[v] = true;
                            comp_id[v] = comp->num_componentes;
                            fila[tras++] = v;
                        }
                    }
                }
            }
            
            free(fila);
            comp->num_componentes++;
        }
    }
    
    int* tamanhos = calloc(comp->num_componentes, sizeof(int));
    for (i = 0; i < g->num_vertices; i++) {
        tamanhos[comp_id[i]]++;
    }
    
    comp->tamanhos = malloc_safe(comp->num_componentes * sizeof(int));
    comp->vertices_componente = malloc_safe(comp->num_componentes * sizeof(int*));
    
    int* contador = calloc(comp->num_componentes, sizeof(int));
    
    for (i = 0; i < comp->num_componentes; i++) {
        comp->tamanhos[i] = tamanhos[i];
        comp->vertices_componente[i] = malloc_safe(tamanhos[i] * sizeof(int));
        contador[i] = 0;
    }
    
    for (i = 0; i < g->num_vertices; i++) {
        int c = comp_id[i];
        comp->vertices_componente[c][contador[c]++] = i;
    }
    
    for (i = 0; i < comp->num_componentes - 1; i++) {
        for (j = i + 1; j < comp->num_componentes; j++) {
            if (comp->tamanhos[i] < comp->tamanhos[j]) {
                int temp_tam = comp->tamanhos[i];
                comp->tamanhos[i] = comp->tamanhos[j];
                comp->tamanhos[j] = temp_tam;
                
                int* temp_vertices = comp->vertices_componente[i];
                comp->vertices_componente[i] = comp->vertices_componente[j];
                comp->vertices_componente[j] = temp_vertices;
            }
        }
    }
    
    free(visitado);
    free(comp_id);
    free(tamanhos);
    free(contador);
    
    return comp;
}

// ==================== DESTRUICAO DE RESULTADOS ====================

void grafo_destruir_resultado_busca(ResultadoBusca* r) {
    if (!r) return;
    free(r->pai);
    free(r->nivel);
    free(r->ordem_visita);
    free(r);
}

void grafo_destruir_componentes(ComponentesConexas* comp) {
    int i;
    
    if (!comp) return;
    for (i = 0; i < comp->num_componentes; i++) {
        free(comp->vertices_componente[i]);
    }
    free(comp->vertices_componente);
    free(comp->tamanhos);
    free(comp);
}
