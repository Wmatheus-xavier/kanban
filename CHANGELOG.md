# Changelog — Sistema Kanban TP1

Todas as mudancas relevantes do projeto sao documentadas neste arquivo.

## [2.0.0] - 2026-12-06 (branch `evolucao-ui`)

### Adicionado
- **Interface TUI em FTXUI v5.0.0** (`apresentacao/tui_app.{h,cpp}`, `apresentacao/tema.h`, `apresentacao/componentes.h`):
  - 7 telas/modais navegaveis por teclado e mouse: Boas-vindas, Login/Cadastro, Lista de Projetos, Quadros do Projeto, Quadro Kanban 3 colunas (`A FAZER`, `FAZENDO`, `FEITO`), Detalhe/Edicao de Cartao e Gestao de Usuarios.
  - Cores por prioridade com simbolos (`▲ ALTA`, `● MEDIA`, `▼ BAIXA`), barra de WIP, metricas de ciclo/lead time, fallback sem UTF-8 (`LC_ALL=C`), suporte `NO_COLOR=1` e aviso automatico abaixo de `80x24`.
- **Persistencia local em arquivo** (`servicos/persistencia.{h,cpp}`):
  - Gravacao atomica via `.tmp` + `.bak`, recuperacao automatica de backup e isolamento de arquivo corrompido em `.corrompido`.
- **Onboarding e ajuda contextual** (`apresentacao/onboarding.{h,cpp}`, `README_USUARIO.md`):
  - Tutorial interativo em 4 passos (`F3`), ajuda contextual (`F1` / `?`) com abas Atalhos e Glossario, e carregamento de projeto demo (`d` na tela de Boas-vindas).
- **Novos metodos nas interfaces de servico** (`interfaces/interfaces.h`):
  - `IServicosPessoas::atualizarPapel`, `IServicosProjetos::lerGestor`, `IServicosQuadros::lerProjeto` e `listarPorProjeto`, `IServicosCartaoDeAtividade::moverComMotivo`, `lerQuadro`, `lerDesenvolvedor`, `listarPorQuadro`, `listarPorQuadroEEstado`, `listarPorDesenvolvedor` e `lerContagem`.
- **Suite de testes ampliada** (`teste/teste_fumaca.{h,cpp}`):
  - Expandida de 26 para 42 casos cobrindo permissoes por papel, anti-autopromocao, validacoes de datas/WIP, exclusoes restritivas, `moverComMotivo` e persistencia/backup.
- **Execucao automatizada via CLI**: flag `--teste` / `--smoke` em `main.cpp`.
- **Build via CMake** (`CMakeLists.txt`): FetchContent do FTXUI v5.0.0 e flags `-Wall -Wextra`.

### Corrigido
- Bloqueio de autopromocao de `DESENVOLVEDOR` para `GESTOR` via `atualizar()` e validacao de papel nas criacoes de projeto/cartao.
- Bloqueio de `termino < inicio` na criacao/atualizacao de projetos.
- Documentacao de build (`README.md`, `README.txt`, `checklist_compilacao.txt`, `kanban.cbp`) atualizada para a estrutura real em subpastas.
- Avisos do Doxygen zerados (0 avisos).

## [1.0.0] - 2026-11-21 (tag `tp1-entregue`)

### Lancamento inicial
- Sistema Kanban em C++17 com arquitetura em camadas (Apresentacao, Interfaces, Servico, Dominio, Entidades).
- Interface de terminal classica (`cin`/`cout`) e 26 testes de fumaca em memoria.
