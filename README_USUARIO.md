# Guia do Usuario — Sistema Kanban TP1

Bem-vindo ao **Sistema Kanban TP1**, uma aplicacao de terminal (TUI) para organizar projetos, quadros e cartoes de atividade com controle de limite WIP e metricas de fluxo.

---

## 1. Primeiros Passos

Ao abrir o programa, voce vera a tela inicial:

```text
+--------------------------------------------------+
| Kanban                                           |
+--------------------------------------------------+
|                                                  |
|          +----------------------------+          |
|          |         KANBAN TP1         |          |
|          | Gestao de projetos Kanban  |          |
|          |                            |          |
|          | >  Entrar                  |          |
|          |    Criar conta             |          |
|          |    Carregar projeto demo   |          |
|          |    Sair                    |          |
|          +----------------------------+          |
|                                                  |
+--------------------------------------------------+
| Setas escolher . Enter confirmar . d demo . F1   |
+--------------------------------------------------+
```

### Opcao rapida: Projeto Demo
Se quiser explorar o sistema imediatamente sem cadastrar nada:
1. Na tela inicial, selecione **Carregar projeto demo** (ou pressione `d`).
2. Entre com as credenciais de exemplo:
   - **Gestor:** `gestor@demo.com` / senha `demo1`
   - **Desenvolvedor:** `dev@demo.com` / senha `demo1`
3. O sistema cria o projeto `DEM001`, o quadro `QDR001` e 3 cartoes distribuidos nas colunas `A FAZER`, `FAZENDO` e `FEITO`.

### Tutorial interativo (`F3`)
No primeiro acesso como **Gestor** (sem projetos cadastrados), o sistema oferece o **Tutorial guiado**:
1. **Passo 1/4:** Criar um projeto (`n` na tela de Projetos).
2. **Passo 2/4:** Abrir o projeto (`Enter`) e criar um quadro (`n`).
3. **Passo 3/4:** Abrir o quadro (`Enter`) e criar um cartao (`n`).
4. **Passo 4/4:** Mover o cartao entre colunas (`m`, `Espaco` ou arraste com o mouse).

Voce pode **pular** ou **reabrir** o tutorial a qualquer momento pressionando **`F3`**.

---

## 2. Papeis de Usuario

| Papel | O que pode fazer |
|---|---|
| **Gestor** | Criar, editar e excluir projetos, quadros e cartoes; alterar seu proprio papel (se nao tiver projetos vinculados). |
| **Desenvolvedor** | Visualizar todos os projetos, quadros e cartoes; mover cartoes entre colunas; consultar metricas e editar seu perfil. |

---

## 3. Telas Principais

### 3.1 Lista de Projetos e Quadros
```text
+----------------------------------------------------------------------+
| Kanban > Projetos                          gestor@demo.com . GESTOR  |
+----------------------------------------------------------------------+
| > Tutorial (Passo 1/4): Criar Projeto              [F3: opcoes/pular]|
|   Na tela Projetos, pressione 'n' para criar seu primeiro projeto.   |
+----------------------------------------------------------------------+
|   ID        Nome               Inicio             Termino            |
| > DEM001    Projeto Demo       01-MAR-2026-08:00  30-MAR-2026-18:00  |
+----------------------------------------------------------------------+
| Enter abrir . n novo . e editar . x excluir . F3 tutorial . F1 ajuda |
+----------------------------------------------------------------------+
```

### 3.2 Quadro Kanban (3 Colunas)
```text
+----------------------------------------------------------------------+
| Kanban > DEM001 > QDR001 Quadro Demo       gestor@demo.com . GESTOR  |
+----------------------------------------------------------------------+
|  WIP: 1/3 [###.......]                                               |
|                                                                      |
| +- A FAZER (1) -------+ +- FAZENDO (1/3) -----+ +- FEITO (1) ------+ |
| | > CRT003            | |   CRT002            | |   CRT001         | |
| |   Revisar textos    | |   Criar prototipo   | |   Definir escopo | |
| |   [BAIXA] PEQUENO   | |   [MEDIA] GRANDE    | |   [ALTA] MEDIO   | |
| |   dev@demo.com      | |   dev@demo.com      | |   dev@demo.com   | |
| +---------------------+ +---------------------+ +------------------+ |
+----------------------------------------------------------------------+
| Setas nav . m mover . Enter abrir . n novo . i metricas . F1 ajuda   |
+----------------------------------------------------------------------+
```

---

## 4. Atalhos de Teclado e Mouse

### Navegacao Geral
- `Setas` ou `h/j/k/l`: mover selecao entre itens e colunas
- `Enter`: abrir projeto, quadro ou detalhes do cartao
- `Esc`: voltar para a tela anterior ou fechar modal
- `Tab`: avancar entre campos de formulario ou abas
- `F1` ou `?`: abrir **Ajuda contextual e Glossario**
- `F2`: abrir tela de **Usuarios** (apos login)
- `F3`: abrir, pular ou reiniciar o **Tutorial interativo**
- `r`: atualizar a lista atual
- `Ctrl+L`: sair da conta (deslogar)
- `Ctrl+Q`: sair do programa

### Acoes no Quadro e Gestao
- `m` ou `Espaco`: mover o cartao selecionado para a proxima coluna (`A FAZER` -> `FAZENDO` -> `FEITO`)
- `i`: abrir janela de **Metricas do Quadro** (WIP, tempo de ciclo medio e lead time medio)
- `n`: criar novo projeto, quadro ou cartao (apenas Gestor)
- `e`: editar item selecionado (apenas Gestor)
- `x` ou `Del`: excluir item selecionado (apenas Gestor; exige confirmacao)
- `Ctrl+S`: salvar formulario ou perfil

### Mouse
- **Clique simples:** seleciona item, coluna ou aba
- **Duplo clique:** abre projeto, quadro ou detalhes do cartao
- **Arrastar e soltar:** arrasta um cartao para a proxima coluna no quadro Kanban

---

## 5. Formatos Aceitos nos Formularios

| Campo | Regra | Exemplo valido |
|---|---|---|
| **ID (Identificador)** | 3 letras maiusculas + 3 digitos | `PRJ001`, `QDR001`, `CRT001` |
| **Nome** | 1 a 15 letras e espacos simples, sem acentos nem numeros | `Projeto Demo` |
| **Descricao (Texto)** | 1 a 30 caracteres, inicia com maiuscula e termina com `.` | `Revisar textos.` |
| **Data/Hora** | `DD-MES-AAAA-HH:MM` (mes em 3 letras maiusculas) | `05-MAR-2026-08:00` |
| **Limite WIP** | Numero inteiro de `1` a `25` | `3` |
| **E-mail** | Letras minusculas, numeros, ponto e hifen | `ana@empresa.com` |
| **Senha** | Exatamente 5 caracteres, com ao menos 1 letra e 1 numero | `demo1` |

---

## 6. Glossario

- **Projeto:** Agrupa os quadros de uma iniciativa, com data de inicio e termino.
- **Quadro:** Espaco que organiza cartoes nas 3 colunas (`A FAZER`, `FAZENDO`, `FEITO`) com um limite WIP.
- **Cartao:** Unidade de trabalho com titulo, descricao, prioridade, tamanho e desenvolvedor responsavel.
- **WIP (Work In Progress):** Limite maximo de cartoes permitidos ao mesmo tempo na coluna `FAZENDO`.
- **Prioridade:** Nivel de urgencia do cartao: `BAIXA`, `MEDIA` ou `ALTA`.
- **Tempo de Ciclo e Lead Time:** Tempo de Ciclo mede de `FAZENDO` ate `FEITO`; Lead Time mede da criacao (`A FAZER`) ate `FEITO`.

---

## 7. Solucao de Problemas Comuns

- **"Cadastre um desenvolvedor antes de criar cartoes."**: Todo cartao precisa de um desenvolvedor responsavel. Crie uma conta com papel `Desenvolvedor` (ou carregue o projeto demo).
- **"Limite WIP atingido"**: A coluna `FAZENDO` esta cheia. Conclua um cartao (mova-o para `FEITO`) ou aumente o limite do quadro (`e` na tela de Quadros).
- **"Exclua antes os quadros deste projeto" / "Exclua antes os cartoes"**: Por seguranca, o sistema nao apaga itens com dependentes. Exclua de dentro para fora (cartoes -> quadros -> projeto).
- **Terminal pequeno**: O sistema exige no minimo `80x24` colunas/linhas para exibir o quadro sem cortes.
