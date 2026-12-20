# Graph Report - kanban  (2026-12-07)

## Corpus Check
- 489 files · ~205,058 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 243 file(s) not represented in the graph (top: .md5 120, .map 119, (none) 2)
- WARNING: 243 of 732 files seen (33%) have no supported extractor and are missing from this graph entirely. It may look complete while representing only part of the codebase.

## Summary
- 1142 nodes · 2959 edges · 121 communities (33 shown, 88 thin omitted)
- Extraction: 73% EXTRACTED · 27% INFERRED · 0% AMBIGUOUS · INFERRED: 795 edges (avg confidence: 0.85)
- Token cost: 0 input · 0 output

## Community Hubs (Navigation)
- Community 0
- Community 1
- Community 2
- Community 3
- Community 4
- Community 5
- Community 6
- Community 7
- Community 8
- Community 9
- Community 10
- Community 11
- Community 12
- Community 13
- Community 14
- Community 16
- Community 17
- Community 18
- Community 19
- Community 20
- Community 21
- Community 22
- Community 23
- Community 24
- Community 25
- Community 26
- Community 27
- Community 28
- Community 29
- Community 30
- Community 31
- Community 32
- Community 33
- Community 34
- Community 35
- Community 36
- Community 37
- Community 38
- Community 39

## God Nodes (most connected - your core abstractions)
1. `TuiApp` - 235 edges
2. `executarTesteFumaca()` - 88 edges
3. `Identificador` - 63 edges
4. `Email` - 54 edges
5. `CartaoDeAtividade` - 54 edges
6. `Tema` - 52 edges
7. `carregarProjetoDemo()` - 45 edges
8. `Persistencia::salvar()` - 41 edges
9. `ContainerCartoes` - 33 edges
10. `Projeto` - 30 edges

## Surprising Connections (you probably didn't know these)
- `lerLimite()` --calls--> `paraInt()`  [INFERRED]
  apresentacao/apresentacao_quadros.cpp → utilitarios/utilitarios.cpp
- `TuiApp::submeterProjeto()` --calls--> `timestampParaMinutos()`  [INFERRED]
  apresentacao/tui_app.cpp → utilitarios/utilitarios.cpp
- `TuiApp::rodarTesteFumaca()` --calls--> `executarTesteFumaca()`  [INFERRED]
  apresentacao/tui_app.cpp → teste/teste_fumaca.cpp
- `main()` --references--> `TuiApp`  [INFERRED]
  main.cpp → apresentacao/tui_app.h
- `main()` --references--> `Persistencia`  [INFERRED]
  main.cpp → servicos/persistencia.h

## Import Cycles
- None detected.

## Communities (121 total, 88 thin omitted)

### Community 0 - "Community 0"
Cohesion: 0.02
Nodes (127): TuiApp, abaAjuda, arrastando, arrasteCol, arrasteIdx, boxesCartoes, boxesColunas, boxesProjetos (+119 more)

### Community 1 - "Community 1"
Cohesion: 0.07
Nodes (38): CntrIUCartaoDeAtividade::ler(), TuiApp::renderProjetos(), Estado, estado, OPCOES, Identificador, valor, Timestamp (+30 more)

### Community 2 - "Community 2"
Cohesion: 0.06
Nodes (39): CntrIUPessoas, cntrServicos, CntrIUPessoas::cadastrar(), CntrIUPessoas::listar(), lerEmail(), lerLinha(), lerNome(), lerPapel() (+31 more)

### Community 3 - "Community 3"
Cohesion: 0.05
Nodes (34): CntrIUCartaoDeAtividade, cntrServicos, CntrIUCartaoDeAtividade::lerLeadTime(), CntrIUCartaoDeAtividade::lerLeadTimeMedio(), CntrIUCartaoDeAtividade::lerTempoCiclo(), CntrIUCartaoDeAtividade::lerTempoCicloMedio(), CntrIUCartaoDeAtividade::lerWip(), CntrIUCartaoDeAtividade::listar() (+26 more)

### Community 4 - "Community 4"
Cohesion: 0.07
Nodes (21): ehLetraMinuscula(), Limite, LIMITE_MAX, LIMITE_MIN, valor, Nome, nome, NOME_MAX (+13 more)

### Community 5 - "Community 5"
Cohesion: 0.06
Nodes (39): Persistencia::ativarAutoSalvar(), Persistencia::carregar(), Persistencia::getCaminho(), Persistencia::ultimoErro(), Dados, Cartao, cartao, dev (+31 more)

### Community 6 - "Community 6"
Cohesion: 0.09
Nodes (20): CntrIUQuadros::ler(), ItemQuadro, aFazer, fazendo, feito, quadro, Quadro, identificador (+12 more)

### Community 7 - "Community 7"
Cohesion: 0.10
Nodes (17): Projeto, descricao, identificador, inicio, nome, termino, CntrServicosProjetos, cntrPessoas (+9 more)

### Community 8 - "Community 8"
Cohesion: 0.12
Nodes (8): convertToId(), createResults(), getXPos(), getYPos(), SearchBox(), SearchResults(), setClassAttr(), setKeyActions()

### Community 9 - "Community 9"
Cohesion: 0.06
Nodes (35): Tema, aviso, borda, colAFazer, colFazendo, colFeito, desabilitado, erro (+27 more)

### Community 10 - "Community 10"
Cohesion: 0.07
Nodes (15): at(), getEventsNS(), getViewportDimensions(), initMouseDetection(), initTracking(), isTouchEvent(), lt(), p() (+7 more)

### Community 11 - "Community 11"
Cohesion: 0.14
Nodes (17): contemPonto(), TuiApp::abrirCadastro(), TuiApp::abrirLogin(), TuiApp::abrirTutorial(), TuiApp::acaoCarregarDemo(), TuiApp::atualizarExpiracaoMensagem(), TuiApp::carregarUsuarios(), TuiApp::ehGestor() (+9 more)

### Community 12 - "Community 12"
Cohesion: 0.15
Nodes (18): badgeTamanho(), formatarMinutos(), renderBarraMensagem(), renderBarraWip(), renderCabecalho(), renderCampoForm(), renderCartao(), renderRodape() (+10 more)

### Community 13 - "Community 13"
Cohesion: 0.14
Nodes (16): EstadoTutorial, ativo, passo, primeiraVezOferecido, instrucaoPassoTutorial(), PassoTutorial, CONCLUIDO, CRIAR_CARTAO (+8 more)

### Community 14 - "Community 14"
Cohesion: 0.12
Nodes (7): bordaModal(), bordaPadrao(), TuiApp::renderBoasVindas(), TuiApp::renderModalAtual(), TuiApp::renderModalTesteFumaca(), TuiApp::renderQuadros(), TuiApp::renderTelaAtual()

### Community 17 - "Community 17"
Cohesion: 0.21
Nodes (14): A(), ce(), Ee(), je(), le(), n(), Oe(), S() (+6 more)

### Community 18 - "Community 18"
Cohesion: 0.17
Nodes (6): CntrIUAutenticacao, cntrServicos, IServicosAutenticacao, IUAutenticacao, CntrServicosAutenticacao, cntrPessoas

### Community 19 - "Community 19"
Cohesion: 0.28
Nodes (13): countFlags(), CSSCoordinates(), getTooltipContent(), getViewportCollisions(), isMouseOver(), TooltipController(), beginShowTip(), closeDesyncedTip() (+5 more)

### Community 20 - "Community 20"
Cohesion: 0.18
Nodes (3): TuiApp::carregarQuadros(), IServicosQuadros, main()

### Community 21 - "Community 21"
Cohesion: 0.39
Nodes (4): lerIdentificador(), lerLimite(), lerLinha(), lerNome()

### Community 22 - "Community 22"
Cohesion: 0.17
Nodes (12): Modal, AJUDA, CADASTRO, CONFIRMAR, FORM_CARTAO, FORM_PROJETO, FORM_QUADRO, LOGIN (+4 more)

### Community 23 - "Community 23"
Cohesion: 0.18
Nodes (4): CntrIUQuadros, cntrServicos, CntrIUQuadros::listar(), IUQuadros

### Community 24 - "Community 24"
Cohesion: 0.18
Nodes (10): ItemCartao, cartao, cicloMin, emailDev, leadMin, temCiclo, temLead, ItemProjeto (+2 more)

### Community 25 - "Community 25"
Cohesion: 0.22
Nodes (3): AbaAjuda, ATALHOS, GLOSSARIO

### Community 26 - "Community 26"
Cohesion: 0.27
Nodes (10): e(), fe(), H(), I(), l(), M(), R(), t() (+2 more)

### Community 27 - "Community 27"
Cohesion: 0.28
Nodes (3): toggleFolder(), toggleLevel(), updateStripes()

### Community 28 - "Community 28"
Cohesion: 0.39
Nodes (4): contemCaseInsensitive(), detectarTema(), terminalUtf8(), truncarTexto()

### Community 29 - "Community 29"
Cohesion: 0.25
Nodes (8): AcaoConfirmar, DESLOGAR, EXCLUIR_CARTAO, EXCLUIR_CONTA, EXCLUIR_PROJETO, EXCLUIR_QUADRO, NENHUMA, SAIR_PROGRAMA

### Community 30 - "Community 30"
Cohesion: 0.54
Nodes (7): DisplayController(), cancelClose(), cancelTimer(), checkForIntent(), closeAnyDelayed(), closeTooltip(), openTooltip()

### Community 31 - "Community 31"
Cohesion: 0.29
Nodes (5): TipoMensagem, AVISO, ERRO, NENHUMA, SUCESSO

### Community 32 - "Community 32"
Cohesion: 0.33
Nodes (6): Tela, BOAS_VINDAS, KANBAN, PROJETOS, QUADROS, USUARIOS

### Community 33 - "Community 33"
Cohesion: 0.33
Nodes (6): b(), be(), f(), he(), k(), qe()

### Community 34 - "Community 34"
Cohesion: 0.47
Nodes (5): isSvgElement(), PlacementCalculator(), computePlacementCoords(), getHtmlPlacement(), getSvgPlacement()

## Knowledge Gaps
- **294 isolated node(s):** `cntrServicos`, `cntrServicos`, `cntrServicos`, `cntrServicos`, `cntrServicos` (+289 more)
  These have ≤1 connection - possible missing edges. (Counts symbols only; 481 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **88 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `TuiApp` connect `Community 0` to `Community 32`, `Community 1`, `Community 2`, `Community 3`, `Community 6`, `Community 9`, `Community 11`, `Community 12`, `Community 13`, `Community 14`, `Community 16`, `Community 18`, `Community 20`, `Community 22`, `Community 24`, `Community 25`, `Community 29`, `Community 31`?**
  _High betweenness centrality (0.342) - this node is a cross-community bridge._
- **Are the 86 inferred relationships involving `executarTesteFumaca()` (e.g. with `TuiApp::rodarTesteFumaca()` and `main()`) actually correct?**
  _`executarTesteFumaca()` has 86 INFERRED edges - model-reasoned connections that need verification._
- **What connects `cntrServicos`, `cntrServicos`, `cntrServicos` to the rest of the system?**
  _294 weakly-connected nodes found - possible missing edges._
- **Should `Community 0` be split into smaller, more focused modules?**
  _Cohesion score 0.015151515151515152 - nodes in this community are weakly interconnected._
- **Why does `Tema` connect `Community 9` to `Community 0`, `Community 12`, `Community 13`, `Community 14`, `Community 28`?**
  _High betweenness centrality (0.062) - this node is a cross-community bridge._
- **Should `Community 1` be split into smaller, more focused modules?**
  _Cohesion score 0.06923076923076923 - nodes in this community are weakly interconnected._
- **Why does `Email` connect `Community 2` to `Community 0`, `Community 1`, `Community 3`, `Community 4`, `Community 5`, `Community 7`, `Community 21`?**
  _High betweenness centrality (0.054) - this node is a cross-community bridge._