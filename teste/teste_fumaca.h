/**
 * @file teste_fumaca.h
 * @brief Declaracao da funcao de teste de fumaca do sistema Kanban
 *
 * Exercita as funcionalidades do sistema em ordem de dependencia:
 * criacao de pessoas e autenticacao, projetos, quadros e cartoes;
 * movimentacao; metricas (WIP, tempo de ciclo, lead time e medias);
 * atualizacao; exclusao; alem de casos de erro, permissoes por papel,
 * getters de relacao e persistencia em arquivo.
 */

#ifndef KANBAN_TESTE_FUMACA_H
#define KANBAN_TESTE_FUMACA_H

/**
 * @brief Executa a bateria completa de 42 testes de fumaca
 *
 * Instancia containers e controladoras de servico diretamente (sem cin/cout
 * interativo). Imprime "[OK] N - descricao" ou "[FALHA] N - descricao" para
 * cada caso, seguido do resumo final.
 * @return true se todos os casos passaram, false se houver alguma falha
 */
bool executarTesteFumaca();

#endif // KANBAN_TESTE_FUMACA_H
