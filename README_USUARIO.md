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
