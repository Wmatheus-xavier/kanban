# Sistema Kanban TP1 (v2.0.0)

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![FTXUI](https://img.shields.io/badge/UI-FTXUI%20v5.0.0-brightgreen)
![Testes](https://img.shields.io/badge/Testes-42%2F42%20PASSED-success)
![Documentação](https://img.shields.io/badge/Docs-Doxygen%200%20avisos-informational)
![Plataforma](https://img.shields.io/badge/Plataforma-Linux%20%7C%20Windows%20%7C%20macOS-lightgrey)

Gerenciador de projetos e tarefas no estilo **Kanban** em **C++17**, com interface interativa de terminal (**TUI** via **FTXUI v5.0.0**), persistência atômica em arquivo local e suíte automatizada de testes.  
Desenvolvido como Trabalho Prático de **Técnicas de Programação 1 (TP1)** — Universidade de Brasília (UnB).

> **Guia completo da interface:** consulte [`README_USUARIO.md`](README_USUARIO.md) para tutorial passo a passo, atalhos por tela e glossário.

---

## Visão Geral e Novidades da v2.0.0

- **Quadro Kanban visual de 3 colunas (`A FAZER`, `FAZENDO`, `FEITO`):** cartões coloridos por prioridade (`ALTA`, `MEDIA`, `BAIXA`), barra de progresso de **WIP** (*Work In Progress*), suporte a **teclado e mouse** (clique, duplo clique, roda do mouse e arrastar/mover).
- **Métricas automáticas:** cálculo de **Cycle Time** (`FAZENDO → FEITO`), **Lead Time** (`entrada → FEITO`) e médias por quadro.
- **Persistência atômica em arquivo (`kanban_dados.txt`):** salvamento automático via escrita em `.tmp` + `rename`, cópia de segurança `.bak`, isolamento de arquivo inválido em `.corrompido` e permissão `0600`.
- **Onboarding integrado:** tutorial interativo no 1º acesso (`F3`), ajuda contextual + glossário (`F1` ou `?`) e carregamento de **Projeto Demo** com um clique/tecla (`d` na tela inicial → `DEM001`).
- **Validação inline e controle de papéis:** validação em tempo real usando os **Domínios** do núcleo e separação estrita entre **`GESTOR`** e **`DESENVOLVEDOR`** tanto na UI quanto nos serviços (`atualizarPapel` restrito a gestor sem vínculos).
- **Acessibilidade e portabilidade:** suporte a Truecolor, 16 cores, `NO_COLOR=1`, fallback ASCII (`LC_ALL=C`), guarda de tamanho mínimo (`80×24`) e execução não-interativa (`--teste`).

---

## Prévia Visual da Interface

```text
+--------------------------------------------------------------------------------+
| KANBAN  Projeto: Sistema Demo (DEM001) | Quadro: Sprint 1 (QDR001) | Papel: G  |
+------------------------+---------------------------+---------------------------+
| A FAZER  [1/3]         | FAZENDO  [1/3]            | FEITO  [1]                |
| [###.......] 33% WIP   | [###.......] 33% WIP      |                           |
|------------------------+---------------------------+---------------------------|
| +--------------------+ | +-----------------------+ | +-----------------------+ |
| | [!] ALTA  #CRT001  | | | [~] MEDIA   #CRT002   | | | [.] BAIXA   #CRT003   | |
| | Configurar banco.  | | | Criar tela login.     | | | Documentar API.       | |
| | Dev: dev@demo.com  | | | Dev: dev@demo.com     | | | Ciclo: 120m Lead: 240 | |
| +--------------------+ | +-----------------------+ | +-----------------------+ |
+------------------------+---------------------------+---------------------------+
| [N] Novo  [M] Mover  [Enter] Detalhes  [E] Editar  [F1/?] Ajuda  [F3] Tutorial |
+--------------------------------------------------------------------------------+
```

---

## Arquitetura em Camadas

```text
+------------------------------------------------------------------+
| Apresentação (apresentacao/)                                     |
|  TuiApp (FTXUI v5.0.0) · Tema · Componentes · Onboarding (F1/F3) |
+------------------------------------------------------------------+
                                |  IServicos* (interfaces/interfaces.h)
                                v
+------------------------------------------------------------------+
| Serviços (servicos/)                                             |
|  CntrServicosUsuarios · Projetos · Quadros · Cartões             |
|  Container* (std::map)  <--->  Persistencia (kanban_dados.txt)   |
+------------------------------------------------------------------+
                                |
                                v
+------------------------------------------------------------------+
| Entidades (entidades/) & Domínios (dominio/)                     |
|  Pessoa · Projeto · Quadro · CartaoDeAtividade                   |
|  11 tipos de domínio com invariantes e exceções em pt-BR         |
+------------------------------------------------------------------+
```

A camada de apresentação comunica-se exclusivamente com os contratos abstratos de `interfaces/interfaces.h` e reutiliza os tipos de `dominio/dominios.h` para validação inline antes do envio ao serviço.

---

## Estrutura de Diretórios

```text
kanban/
├── main.cpp                          # Ponto de entrada: Persistencia, TuiApp e flag --teste
├── CMakeLists.txt                    # Build CMake (C++17, -Wall -Wextra, FetchContent FTXUI v5.0.0)
├── kanban.cbp                        # Projeto Code::Blocks (Windows / MinGW)
├── Doxyfile                          # Configuração Doxygen (0 avisos)
│
├── dominio/
│   └── dominios.h / .cpp             # 11 tipos de domínio validados
├── entidades/
│   └── entidades.h / .cpp            # Pessoa, Projeto, Quadro e CartaoDeAtividade
├── interfaces/
│   └── interfaces.h                  # Contratos IServicos* e IU*
├── utilitarios/
│   └── utilitarios.h / .cpp          # Conversão e carimbo de timestamps
├── servicos/
│   ├── servicos_usuarios.h / .cpp    # Autenticação, Pessoas e atualizarPapel()
│   ├── servicos_projetos.h / .cpp    # CRUD de projetos e lerGestor()
│   ├── servicos_quadros.h / .cpp     # CRUD de quadros, lerProjeto() e listarPorProjeto()
│   ├── servicos_cartoes.h / .cpp     # CRUD, moverComMotivo(), consultas ordenadas e métricas
│   └── persistencia.h / .cpp         # Gravação atômica (.tmp/.bak/.corrompido)
├── apresentacao/
│   ├── tui_app.h / .cpp              # Aplicação TUI principal (7 telas e modais)
│   ├── tema.h                        # Paletas Truecolor/16 cores, NO_COLOR e fallback ASCII
│   ├── componentes.h                 # Inputs validados, barra WIP, cartões e rodapés
│   ├── onboarding.h / .cpp           # Tutorial (F3), Ajuda + Glossário (F1/?) e Projeto Demo
│   └── apresentacao_*.h / .cpp       # Controladoras clássicas de referência
├── teste/
│   └── teste_fumaca.h / .cpp         # Suíte automatizada com 42 casos de teste
│
├── docs/html/                        # Documentação HTML gerada pelo Doxygen
├── README.md                         # Documentação principal
├── README_USUARIO.md                 # Guia do usuário final da TUI
├── README.txt                        # Notas de arquitetura e histórico
├── ROTEIRO_TESTES_UI.md              # Roteiro de verificação manual da UI
├── CHANGELOG.md                      # Histórico de versões (v2.0.0)
└── checklist_compilacao.txt          # Checklist de build e validação
```

---

## Como Compilar

### Opção 1 — CMake (Recomendado: Linux, macOS e Windows MinGW)

Requer `cmake` >= 3.14, compilador C++17 e acesso ao GitHub na primeira configuração para o `FetchContent` baixar o **FTXUI v5.0.0**:

```bash
# Linux / macOS
cmake -B build
cmake --build build
./build/kanban
```

```bat
:: Windows (MinGW-w64)
cmake -B build -G "MinGW Makefiles"
cmake --build build
build\kanban.exe
```

### Opção 2 — Compilação Direta com `g++` (Sem CMake)

1. **Baixe e compile as bibliotecas estáticas do FTXUI v5.0.0 uma única vez** (exemplo em `/tmp`):

```bash
git clone --depth 1 --branch v5.0.0 https://github.com/ArthurSonzogni/FTXUI.git /tmp/ftxui
mkdir -p /tmp/ftxui-build/obj
for f in $(find /tmp/ftxui/src/ftxui/screen -name '*.cpp'); do
  g++ -std=c++17 -O2 -pthread -I/tmp/ftxui/include -I/tmp/ftxui/src -c "$f" -o "/tmp/ftxui-build/obj/$(basename "$f" .cpp)_scr.o"
done
for f in $(find /tmp/ftxui/src/ftxui/dom -name '*.cpp'); do
  g++ -std=c++17 -O2 -pthread -I/tmp/ftxui/include -I/tmp/ftxui/src -c "$f" -o "/tmp/ftxui-build/obj/$(basename "$f" .cpp)_dom.o"
done
for f in $(find /tmp/ftxui/src/ftxui/component -name '*.cpp'); do
  g++ -std=c++17 -O2 -pthread -I/tmp/ftxui/include -I/tmp/ftxui/src -c "$f" -o "/tmp/ftxui-build/obj/$(basename "$f" .cpp)_cmp.o"
done
ar rcs /tmp/ftxui-build/libftxui-screen.a /tmp/ftxui-build/obj/*_scr.o
ar rcs /tmp/ftxui-build/libftxui-dom.a /tmp/ftxui-build/obj/*_dom.o
ar rcs /tmp/ftxui-build/libftxui-component.a /tmp/ftxui-build/obj/*_cmp.o
```

2. **Compile o projeto Kanban:**

```bash
g++ -std=c++17 -Wall -Wextra -I. -I/tmp/ftxui/include \
    main.cpp dominio/*.cpp entidades/*.cpp utilitarios/*.cpp \
    servicos/*.cpp apresentacao/*.cpp teste/*.cpp \
    /tmp/ftxui-build/libftxui-component.a \
    /tmp/ftxui-build/libftxui-dom.a \
    /tmp/ftxui-build/libftxui-screen.a \
    -pthread -o kanban
```

### Opção 3 — Code::Blocks (`kanban.cbp`)
