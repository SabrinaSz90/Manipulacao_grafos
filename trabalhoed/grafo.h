#ifndef GRAFO_H
#define GRAFO_H

#include <stdbool.h>
#include <stdio.h>

// Tipo de representacao do grafo
typedef enum {
    MATRIZ_ADJ,
    LISTA_ADJ
} Representacao;

// Estrutura do grafo (TAD)
typedef struct Grafo Grafo;

// Estrutura para resultados de busca
typedef struct {
    int* pai;
    int* nivel;
    int* ordem_visita;
    int num_vertices;
} ResultadoBusca;

// Estrutura para estatisticas do grafo
typedef struct {
    int num_vertices;
    int num_arestas;
    int grau_min;
    int grau_max;
    double grau_medio;
    double mediana_grau;
} EstatisticasGrafo;

// Estrutura para componentes conexas
typedef struct {
    int num_componentes;
    int* tamanhos;
    int** vertices_componente;
} ComponentesConexas;

// Estrutura para multiplos grafos
typedef struct {
    Grafo** grafos;
    int num_grafos;
    char** nomes_arquivos;
} ListaGrafos;

// ==================== FUNCOES DO TAD ====================

// Cria um grafo com n vertices e representacao escolhida
Grafo* grafo_criar(int num_vertices, Representacao rep);

// Libera memoria do grafo
void grafo_destruir(Grafo* g);

// Adiciona uma aresta ao grafo
bool grafo_adicionar_aresta(Grafo* g, int u, int v);

// Remove uma aresta do grafo
bool grafo_remover_aresta(Grafo* g, int u, int v);

// Verifica se existe aresta entre u e v
bool grafo_tem_aresta(Grafo* g, int u, int v);

// Retorna o grau do vertice v
int grafo_grau_vertice(Grafo* g, int v);

// Retorna o numero de vertices
int grafo_num_vertices(Grafo* g);

// Retorna o numero de arestas
int grafo_num_arestas(Grafo* g);

// Retorna a representacao atual
Representacao grafo_representacao(Grafo* g);

// Retorna o tamanho da memoria usada pelo grafo (em bytes)
size_t grafo_tamanho_memoria(Grafo* g);

// ==================== FUNCOES PARA MULTIPLOS GRAFOS ====================

// Carrega multiplos grafos de uma lista de arquivos
ListaGrafos* carregar_multiplos_grafos(const char** nomes_arquivos, int num_arquivos, Representacao rep);

// Libera memoria da lista de grafos
void destruir_lista_grafos(ListaGrafos* lista);

// Carrega grafo de um arquivo
Grafo* grafo_carregar_arquivo(const char* nome_arquivo, Representacao rep);

// Salva grafo em um arquivo
bool grafo_salvar_arquivo(Grafo* g, const char* nome_arquivo);

// ==================== ESTATISTICAS ====================

// Retorna estatisticas do grafo
EstatisticasGrafo grafo_estatisticas(Grafo* g);

// ==================== SALVAR RELATORIO COMPLETO ====================

// Salva relatorio completo do grafo em um unico arquivo
void grafo_salvar_relatorio(Grafo* g, const char* nome_arquivo);

// ==================== BUSCAS ====================

// Busca em Largura (BFS)
ResultadoBusca* grafo_bfs(Grafo* g, int inicio);

// Busca em Profundidade (DFS) - iterativa
ResultadoBusca* grafo_dfs(Grafo* g, int inicio);

// Salva arvore de busca em arquivo
void grafo_salvar_arvore_busca(ResultadoBusca* resultado, const char* nome_arquivo, int inicio);

// Libera memoria do resultado da busca
void grafo_destruir_resultado_busca(ResultadoBusca* r);

// ==================== DISTANCIAS E DIAMETRO ====================

// Distancia entre dois vertices usando BFS
int grafo_distancia(Grafo* g, int u, int v);

// Calcula o diametro do grafo (exato)
int grafo_diametro(Grafo* g);

// Calcula o diametro aproximado usando BFS duas vezes
int grafo_diametro_aproximado(Grafo* g);

// ==================== COMPONENTES CONEXAS ====================

// Encontra todas as componentes conexas
ComponentesConexas* grafo_componentes_conexas(Grafo* g);

// Libera memoria das componentes
void grafo_destruir_componentes(ComponentesConexas* comp);

#endif // GRAFO_H
