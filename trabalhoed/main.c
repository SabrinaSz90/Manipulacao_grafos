#include "grafo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include <dirent.h>
#include <ctype.h>
#include <unistd.h>

// ==================== FUNCOES AUXILIARES ====================

long long tempo_atual_us() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000000 + tv.tv_usec;
}

// ==================== FUNCOES DE ANALISE ====================

void analisar_grafo_completo(Grafo* g, const char* nome_arquivo, const char* nome_saida) {
    printf("\n=== ANALISE DO GRAFO: %s ===\n", nome_arquivo);
    printf("Representacao: %s\n", grafo_representacao(g) == MATRIZ_ADJ ? "Matriz" : "Lista");
    printf("Vertices: %d\n", grafo_num_vertices(g));
    printf("Arestas: %d\n", grafo_num_arestas(g));
    
    // Salva relatorio completo em um unico arquivo
    printf("\nGerando relatorio...\n");
    grafo_salvar_relatorio(g, nome_saida);
    printf("Saida salva em: %s\n", nome_saida);
}

void comparar_representacoes(const char* nome_arquivo) {
    int i;
    int num_execucoes = 100;
    
    printf("\n=== COMPARACAO DE REPRESENTACOES: %s ===\n", nome_arquivo);
    
    Grafo* g_matriz = grafo_carregar_arquivo(nome_arquivo, MATRIZ_ADJ);
    Grafo* g_lista = grafo_carregar_arquivo(nome_arquivo, LISTA_ADJ);
    
    if (!g_matriz || !g_lista) {
        printf("Erro ao carregar o grafo\n");
        return;
    }
    
    int num_vertices = grafo_num_vertices(g_matriz);
    
    // Medicao de memoria
    printf("\n1. MEMORIA:\n");
    size_t mem_matriz = grafo_tamanho_memoria(g_matriz);
    size_t mem_lista = grafo_tamanho_memoria(g_lista);
    
    printf("  Matriz de adjacencia: %.2f MB (%.2f KB)\n", 
           mem_matriz / (1024.0 * 1024.0), mem_matriz / 1024.0);
    printf("  Lista de adjacencia: %.2f MB (%.2f KB)\n", 
           mem_lista / (1024.0 * 1024.0), mem_lista / 1024.0);
    printf("  Diferenca: %.2f MB (%.2f KB)\n", 
           (mem_matriz - mem_lista) / (1024.0 * 1024.0), 
           (mem_matriz - mem_lista) / 1024.0);
    
    // Medicao de tempo - BFS
    printf("\n2. BFS - Tempo medio (%d execucoes):\n", num_execucoes);
    
    int* vertices_teste = malloc(num_vertices * sizeof(int));
    for (i = 0; i < num_vertices; i++) vertices_teste[i] = i;
    
    for (i = num_vertices - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = vertices_teste[i];
        vertices_teste[i] = vertices_teste[j];
        vertices_teste[j] = temp;
    }
    
    int testes = num_vertices < num_execucoes ? num_vertices : num_execucoes;
    long long total_matriz = 0, total_lista = 0;
    
    for (i = 0; i < testes; i++) {
        int inicio = vertices_teste[i];
        
        long long start = tempo_atual_us();
        ResultadoBusca* bfs = grafo_bfs(g_matriz, inicio);
        long long end = tempo_atual_us();
        total_matriz += (end - start);
        grafo_destruir_resultado_busca(bfs);
        
        start = tempo_atual_us();
        bfs = grafo_bfs(g_lista, inicio);
        end = tempo_atual_us();
        total_lista += (end - start);
        grafo_destruir_resultado_busca(bfs);
    }
    
    printf("  Matriz: %.3f ms\n", (total_matriz / testes) / 1000.0);
    printf("  Lista: %.3f ms\n", (total_lista / testes) / 1000.0);
    printf("  Razo: %.2fx\n", (double)total_matriz / total_lista);
    
    // Medicao de tempo - DFS
    printf("\n3. DFS - Tempo medio (%d execucoes):\n", num_execucoes);
    
    total_matriz = 0;
    total_lista = 0;
    
    for (i = 0; i < testes; i++) {
        int inicio = vertices_teste[i];
        
        long long start = tempo_atual_us();
        ResultadoBusca* dfs = grafo_dfs(g_matriz, inicio);
        long long end = tempo_atual_us();
        total_matriz += (end - start);
        grafo_destruir_resultado_busca(dfs);
        
        start = tempo_atual_us();
        dfs = grafo_dfs(g_lista, inicio);
        end = tempo_atual_us();
        total_lista += (end - start);
        grafo_destruir_resultado_busca(dfs);
    }
    
    printf("  Matriz: %.3f ms\n", (total_matriz / testes) / 1000.0);
    printf("  Lista: %.3f ms\n", (total_lista / testes) / 1000.0);
    printf("  Razo: %.2fx\n", (double)total_matriz / total_lista);
    
    free(vertices_teste);
    grafo_destruir(g_matriz);
    grafo_destruir(g_lista);
}

// ==================== FUNCOES DE LISTAGEM DE ARQUIVOS ====================

char** listar_arquivos_txt(const char* diretorio, int* num_arquivos) {
    DIR* dir;
    struct dirent* entrada;
    char** arquivos = NULL;
    int count = 0;
    
    dir = opendir(diretorio);
    if (!dir) {
        printf("Erro ao abrir diretorio: %s\n", diretorio);
        *num_arquivos = 0;
        return NULL;
    }
    
    while ((entrada = readdir(dir)) != NULL) {
        if (strstr(entrada->d_name, ".txt") || strstr(entrada->d_name, ".TXT")) {
            arquivos = realloc(arquivos, (count + 1) * sizeof(char*));
            arquivos[count] = malloc(strlen(entrada->d_name) + strlen(diretorio) + 2);
            sprintf(arquivos[count], "%s/%s", diretorio, entrada->d_name);
            count++;
        }
    }
    
    closedir(dir);
    *num_arquivos = count;
    return arquivos;
}

// ==================== FUNCAO PRINCIPAL ====================

int main() {
    int opcao;
    int i, num_arquivos;
    char diretorio[256];
    char** arquivos;
    Representacao rep;
    char escolha_rep[10];
    
    srand(time(NULL));
    
    printf("========================================\n");
    printf("  BIBLIOTECA DE GRAFOS - ANALISE\n");
    printf("========================================\n\n");
    
    while (1) {
        printf("\nMENU PRINCIPAL:\n");
        printf("1. Analisar um unico grafo\n");
        printf("2. Analisar todos os grafos de um diretorio\n");
        printf("3. Comparar representacoes (matriz vs lista) para um grafo\n");
        printf("4. Sair\n");
        printf("Escolha uma opcao: ");
        scanf("%d", &opcao);
        getchar();
        
        switch (opcao) {
            case 1: {
                char nome_arquivo[256];
                char nome_saida[256];
                
                printf("Digite o nome do arquivo de entrada: ");
                fgets(nome_arquivo, sizeof(nome_arquivo), stdin);
                nome_arquivo[strcspn(nome_arquivo, "\n")] = '\0';
                
                printf("Digite o nome do arquivo de saida (ex: saida_grafo_1.txt): ");
                fgets(nome_saida, sizeof(nome_saida), stdin);
                nome_saida[strcspn(nome_saida, "\n")] = '\0';
                
                printf("Escolha a representacao (matriz/lista): ");
                fgets(escolha_rep, sizeof(escolha_rep), stdin);
                escolha_rep[strcspn(escolha_rep, "\n")] = '\0';
                
                rep = (strcmp(escolha_rep, "matriz") == 0) ? MATRIZ_ADJ : LISTA_ADJ;
                
                Grafo* g = grafo_carregar_arquivo(nome_arquivo, rep);
                if (g) {
                    analisar_grafo_completo(g, nome_arquivo, nome_saida);
                    grafo_destruir(g);
                }
                break;
            }
            
            case 2: {
                printf("Digite o diretorio com os arquivos: ");
                fgets(diretorio, sizeof(diretorio), stdin);
                diretorio[strcspn(diretorio, "\n")] = '\0';
                
                arquivos = listar_arquivos_txt(diretorio, &num_arquivos);
                
                if (num_arquivos == 0) {
                    printf("Nenhum arquivo .txt encontrado em %s\n", diretorio);
                    free(arquivos);
                    break;
                }
                
                printf("Encontrados %d arquivos.\n", num_arquivos);
                printf("Escolha a representacao (matriz/lista): ");
                fgets(escolha_rep, sizeof(escolha_rep), stdin);
                escolha_rep[strcspn(escolha_rep, "\n")] = '\0';
                
                rep = (strcmp(escolha_rep, "matriz") == 0) ? MATRIZ_ADJ : LISTA_ADJ;
                
                for (i = 0; i < num_arquivos; i++) {
                    char nome_saida[256];
                    
                    // Extrai o nome base do arquivo sem extensao
                    char* nome_base = strrchr(arquivos[i], '/');
                    if (nome_base) {
                        nome_base++;
                        char* ext = strrchr(nome_base, '.');
                        if (ext) {
                            int len = ext - nome_base;
                            strncpy(nome_saida, nome_base, len);
                            nome_saida[len] = '\0';
                        } else {
                            strcpy(nome_saida, nome_base);
                        }
                    } else {
                        strcpy(nome_saida, "relatorio");
                    }
                    strcat(nome_saida, ".txt");
                    
                    Grafo* g = grafo_carregar_arquivo(arquivos[i], rep);
                    if (g) {
                        analisar_grafo_completo(g, arquivos[i], nome_saida);
                        grafo_destruir(g);
                    }
                    printf("\nPressione ENTER para continuar...");
                    getchar();
                }
                
                for (i = 0; i < num_arquivos; i++) {
                    free(arquivos[i]);
                }
                free(arquivos);
                break;
            }
            
            case 3: {
                char nome_arquivo[256];
                printf("Digite o nome do arquivo: ");
                fgets(nome_arquivo, sizeof(nome_arquivo), stdin);
                nome_arquivo[strcspn(nome_arquivo, "\n")] = '\0';
                
                comparar_representacoes(nome_arquivo);
                break;
            }
            
            case 4:
                printf("Encerrando programa...\n");
                return 0;
                
            default:
                printf("Opcao invalida!\n");
        }
    }
    
    return 0;
}
