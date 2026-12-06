# Roteiro de Teste Manual da UI (TUI Kanban)

Este roteiro valida as 7 telas/modais, as restricoes por papel (**Gestor** vs **Desenvolvedor**) e a adaptabilidade de terminal.

## 1. Preparacao
1. Compile o projeto com `cmake -B build && cmake --build build` (ou comando `g++` do `README.md`).
2. Execute `./build/kanban --teste` e confirme **42/42 PASSED**.
3. Execute `./build/kanban` em um diretorio limpo (ou remova `kanban_dados.txt*` antes de iniciar um teste do zero).

---

## 2. Testes por Tamanho de Terminal e Acessibilidade

| Caso | Condicao | Resultado Esperado |
|---|---|---|
| T-01 | Terminal `>= 80x24` (ex.: 80x24, 120x35) | Interface completa renderizada com cabecalho, corpo, barra de mensagem e rodape. |
| T-02 | Terminal `< 80x24` (ex.: 70x20) | Exibe apenas aviso para aumentar o terminal (`min. 80x24`); ao redimensionar para `>= 80x24`, restaura a UI sem perder estado. |
| T-03 | `NO_COLOR=1 ./build/kanban` | Interface legivel sem dependencia de cores; prioridades mantem simbolos (`▲`, `●`, `▼`). |
| T-04 | `LC_ALL=C ./build/kanban` | Bordas e simbolos usam fallback ASCII (`+-|`, `! A`, `= M`, `- B`) sem caracteres quebrados. |

---

## 3. Testes por Tela

### 3.1 Boas-vindas, Login e Cadastro
- [ ] Na tela inicial, navegar entre `[Entrar]`, `[Criar conta]`, `[Carregar demo]` e `[Sair]` com `↑`/`↓` e mouse.
- [ ] Pressionar `d` para carregar o projeto demo (`DEM001` / `QDR001` / `CRT001`–`CRT003`, `gestor@demo.com` / `demo1`).
- [ ] Criar conta com e-mail/senha/nome invalidos: erro exibido sob o campo ao sair (`Tab`) ou salvar; formulario nao fecha.
- [ ] Criar conta com e-mail ja existente: mensagem `E-mail ja cadastrado`.
- [ ] Login com senha errada: mensagem generica `E-mail ou senha incorretos.`
- [ ] Pressionar `T` na tela de boas-vindas: executa os 42 testes de fumaca.

### 3.2 Lista de Projetos
- [ ] Breadcrumb `Kanban > Projetos` e papel exibido no cabecalho (`@email · GESTOR` ou `DESENVOLVEDOR`).
- [ ] Estado vazio exibe dica adequada ao papel.
- [ ] **Gestor**: `n` abre modal `Novo projeto`; validar ID (`ABC123`), Nome (1–15 letras ASCII), Descricao (Maiuscula + `.`), datas opcionais e bloqueio de `termino < inicio`.
- [ ] **Gestor**: `e` edita projeto (ID travado); `x` pede confirmacao (foco inicial em `Cancelar`); excluir projeto com quadros falha com aviso.

### 3.3 Quadros do Projeto
- [ ] `Enter` em um projeto abre seus quadros.
- [ ] Barra WIP (`▰▰▱ 2/3`) exibida por quadro.
- [ ] **Gestor**: `n` cria quadro (limite 1–25); `e` edita quadro e bloqueia limite menor que WIP atual; `x` bloqueia exclusao de quadro com cartoes.

### 3.4 Quadro Kanban (3 Colunas)
- [ ] Colunas `A FAZER`, `FAZENDO` e `FEITO` exibem contadores e barra WIP no topo.
- [ ] Navegar entre colunas (`←`/`→`, `h`/`l`, clique) e entre cartoes (`↑`/`↓`, `k`/`j`).
- [ ] `m` ou `Espaco` (ou arraste) avanca cartao `A FAZER -> FAZENDO -> FEITO`.
- [ ] Tentar mover `A FAZER -> FAZENDO` com WIP cheio exibe aviso claro.
- [ ] Tentar mover cartao ja `FEITO` exibe aviso sem quebrar estado.
- [ ] `i` abre modal de metricas (WIP, ciclo medio e lead time medio; `—` quando nao ha cartoes `FEITO`).

### 3.5 Detalhe / Edicao do Cartao
- [ ] `Enter` no cartao abre o modal de detalhe.
- [ ] **Gestor**: pode editar Nome, Descricao, Prioridade e Tamanho (`Ctrl+S` salva preservando estado e timestamps) ou excluir (`x`).
- [ ] Cartoes em `A FAZER` nao mostram `Inicio`/`Termino` falsos (`—`). Cartoes em `FEITO` mostram Ciclo e Lead Time.

### 3.6 Gestao de Usuarios (`F2`)
- [ ] Lista de e-mails a esquerda; painel de perfil a direita.
- [ ] Selecionar outro usuario mostra apenas leitura (sem botoes de editar/excluir).
- [ ] **Gestor** pode alterar papel de outro usuario sem vinculos; bloqueia se houver projetos/cartoes vinculados.
- [ ] Excluir a propria conta sem vinculos encerra a sessao e retorna as Boas-vindas; com vinculos, bloqueia com mensagem.

### 3.7 Ajuda (`F1` / `?`), Tutorial (`F3`) e Persistencia
- [ ] `F1` ou `?` abre Ajuda e alterna entre abas `[ Atalhos ]` e `[ Glossario ]`; `Esc` fecha.
- [ ] `F3` abre Tutorial em 4 passos (`Proximo`, `Anterior`, `Pular`, `Carregar demo`); `Esc` fecha.
- [ ] Sair (`Ctrl+Q` com confirmacao) e reabrir `./build/kanban`: dados criados permanecem carregados de `kanban_dados.txt`.

---

## 4. Testes por Papel (Gestor vs Desenvolvedor)

| Funcionalidade | Gestor | Desenvolvedor |
|---|---|---|
| Rodapes de Projetos / Quadros / Quadro | Exibe `n novo · e editar · x excluir` | Oculta `n`, `e`, `x` |
| Atalhos `n`, `e`, `x` | Abrem modais de criacao/edicao/exclusao | Ignorados silenciosamente |
| Detalhe do cartao | Campos editaveis + `[Salvar]` + `[Excluir]` | Somente leitura + `[Mover]` + `[Fechar]` |
| Mover cartao (`m` / `Espaco`) | Permitido (`A FAZER -> FAZENDO -> FEITO`) | Permitido (`A FAZER -> FAZENDO -> FEITO`) |
| Meu perfil (`F2`) | Radio de Papel visivel (se sem vinculos) | Papel em somente leitura (nao pode se autopromover) |
| Excluir propria conta (`F2`) | Permitido se nao for gestor de projetos | Permitido se nao tiver cartoes atribuidos |

