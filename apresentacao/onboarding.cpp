/**
 * @file onboarding.cpp
 * @brief Implementacao do tutorial interativo, ajuda contextual, glossario e projeto demo
 */

#include "apresentacao/onboarding.h"

#include <algorithm>
#include <vector>
#include "apresentacao/componentes.h"
#include "utilitarios/utilitarios.h"

using namespace std;

string tituloPassoTutorial(PassoTutorial passo) {
    switch (passo) {
        case PassoTutorial::CRIAR_PROJETO: return "Tutorial (Passo 1/4): Criar Projeto";
        case PassoTutorial::CRIAR_QUADRO:  return "Tutorial (Passo 2/4): Criar Quadro";
        case PassoTutorial::CRIAR_CARTAO:  return "Tutorial (Passo 3/4): Criar Cartao";
        case PassoTutorial::MOVER_CARTAO:  return "Tutorial (Passo 4/4): Mover Cartao";
        case PassoTutorial::CONCLUIDO:     return "Tutorial concluido!";
        case PassoTutorial::INATIVO:       return "";
    }
    return "";
}

string instrucaoPassoTutorial(PassoTutorial passo, bool ehGestor) {
    switch (passo) {
        case PassoTutorial::CRIAR_PROJETO:
            return ehGestor
                ? "Na tela Projetos, pressione 'n' para criar seu primeiro projeto (ex.: ID PRJ001)."
                : "Entre como Gestor para criar projetos, ou abra um projeto existente com Enter.";
        case PassoTutorial::CRIAR_QUADRO:
            return "Abra o projeto com Enter e pressione 'n' para criar um quadro (ex.: ID QDR001, limite 3).";
        case PassoTutorial::CRIAR_CARTAO:
            return "Abra o quadro com Enter e pressione 'n' para criar um cartao (ex.: ID CRT001).";
        case PassoTutorial::MOVER_CARTAO:
            return "Selecione um cartao e pressione 'm' ou Espaco (ou arraste) para move-lo de coluna.";
        case PassoTutorial::CONCLUIDO:
            return "Voce criou seu primeiro fluxo Kanban! Pressione F3 se quiser rever o tutorial.";
        case PassoTutorial::INATIVO:
            return "";
    }
    return "";
}

ftxui::Element renderBannerTutorial(const EstadoTutorial& estado,
                                    bool ehGestor,
                                    const Tema& tema) {
    using namespace ftxui;
    if (!estado.ativo || estado.passo == PassoTutorial::INATIVO) {
        return text("");
    }

    return vbox({
        hbox({
            text(" " + tema.symSetaDir + " " + tituloPassoTutorial(estado.passo)) | bold | color(tema.foco),
            text("  [F3: opcoes/pular] ") | color(tema.textoSuave) | align_right | flex
        }),
        text("   " + instrucaoPassoTutorial(estado.passo, ehGestor)) | color(tema.texto),
        separator() | color(tema.bordaSuave)
    }) | bgcolor(tema.superficieHeader);
}

ftxui::Element renderModalTutorial(const EstadoTutorial& estado,
                                   bool ehGestor,
                                   ftxui::Component botoes,
                                   int larguraMax,
                                   const Tema& tema) {
    using namespace ftxui;
    int larg = min(64, max(48, larguraMax - 6));

    Elements corpo;
    corpo.push_back(text(" " + tema.symLogo + " Bem-vindo ao Kanban TP1 ") | bold | color(tema.foco) | center);
    corpo.push_back(separator() | color(tema.bordaSuave));
    if (estado.ativo && estado.passo != PassoTutorial::INATIVO) {
        corpo.push_back(text(" Tutorial em andamento: " + tituloPassoTutorial(estado.passo)) | bold | color(tema.texto));
        corpo.push_back(text(" " + instrucaoPassoTutorial(estado.passo, ehGestor)) | color(tema.textoSuave));
    } else {
        corpo.push_back(text(" Novo por aqui? Escolha como comecar:") | bold | color(tema.texto));
        corpo.push_back(text(" - Tutorial guiado: cria projeto, quadro, cartao e move.") | color(tema.textoSuave));
        corpo.push_back(text(" - Projeto demo: carrega exemplos prontos para explorar.") | color(tema.textoSuave));
    }
    corpo.push_back(text(""));
    corpo.push_back(text(" Dica: pressione F1 ou '?' a qualquer momento para ajuda.") | color(tema.textoSuave));
    corpo.push_back(text(""));
    corpo.push_back(botoes->Render() | center);

    return bordaModal(vbox(std::move(corpo)) | size(WIDTH, EQUAL, larg), tema) |
           color(tema.foco) | bgcolor(tema.fundoModal);
}

ftxui::Element renderModalAjudaContextual(int telaIdx,
                                          bool ehGestor,
                                          bool logado,
                                          AbaAjuda aba,
                                          ftxui::Component btnAtalhos,
                                          ftxui::Component btnGloss,
                                          ftxui::Component btnFechar,
                                          int larguraMax,
                                          const Tema& tema) {
    using namespace ftxui;
    auto sec = [&](const string& titulo, const string& corpo, bool destaque) {
        return hbox({
            text(titulo) | size(WIDTH, EQUAL, 13) | bold | color(destaque ? tema.foco : tema.texto),
            text(corpo) | color(destaque ? tema.texto : tema.textoSuave) | flex
        });
    };

    Elements linhas;
    linhas.push_back(hbox({
        btnAtalhos->Render(),
        text(" "),
        btnGloss->Render()
    }) | center);
    linhas.push_back(separator() | color(tema.bordaSuave));

    if (aba == AbaAjuda::ATALHOS) {
        // telaIdx: 0=BOAS_VINDAS, 1=PROJETOS, 2=QUADROS, 3=KANBAN, 4=USUARIOS
        linhas.push_back(sec("NAVEGACAO", "Setas/hjkl mover . Tab proximo . Enter abrir . Esc voltar",
                             telaIdx == 0 || telaIdx == 1));
        linhas.push_back(sec("CARTAO", "m ou Espaco avancar coluna . i metricas do quadro",
                             telaIdx == 3));
        if (ehGestor || !logado) {
            linhas.push_back(sec("GESTOR", "n novo . e editar . x ou Del excluir",
                                 telaIdx == 1 || telaIdx == 2));
        }
        linhas.push_back(sec("GERAL", "F1/? ajuda . F2 usuarios . F3 tutorial . r atualizar",
                             telaIdx == 4));
        linhas.push_back(sec("SESSAO", "Ctrl+L sair da conta . Ctrl+Q sair do programa", false));
        linhas.push_back(sec("MOUSE", "clique seleciona . duplo clique abre . arraste move", false));
        linhas.push_back(text(""));
        linhas.push_back(sec("FORMATOS", "ID: 3 letras e 3 numeros (ex.: ABC123)", false));
        linhas.push_back(sec("", "Nome: 1 a 15 letras sem acentos (ex.: Quadro Um)", false));
        linhas.push_back(sec("", "Texto: 1 a 30 chars, Maiuscula...ponto final.", false));
        linhas.push_back(sec("", "Data: DD-MES-AAAA-HH:MM (ex.: 05-MAR-2026-08:00)", false));
        linhas.push_back(sec("", "Limite WIP: 1 a 25 . Senha: 5 chars (letra + numero)", false));
    } else {
        linhas.push_back(sec("PROJETO", "Agrupa os quadros de uma iniciativa (inicio e termino).", true));
        linhas.push_back(sec("QUADRO", "Organiza cartoes em A FAZER, FAZENDO e FEITO.", false));
        linhas.push_back(sec("CARTAO", "Tarefa com prioridade, tamanho e desenvolvedor.", false));
        linhas.push_back(sec("WIP", "Limite maximo de cartoes simultaneos em FAZENDO.", true));
        linhas.push_back(sec("PRIORIDADE", "Urgencia do cartao: BAIXA, MEDIA ou ALTA.", false));
        linhas.push_back(sec("METRICAS", "Ciclo (FAZENDO->FEITO) e Lead (criacao->FEITO).", false));
        linhas.push_back(text(""));
        linhas.push_back(text(" Dica: cartoes so avancam de coluna (A FAZER -> FAZENDO -> FEITO).") |
                         color(tema.textoSuave));
    }

    linhas.push_back(text(""));
    linhas.push_back(btnFechar->Render() | center);

    int larg = min(70, max(54, larguraMax - 6));
    return bordaModal(vbox({
        text(" " + tema.symLogo + " Ajuda e Glossario ") | bold | color(tema.foco) | center,
        separator() | color(tema.bordaSuave),
        vbox(std::move(linhas))
    }) | size(WIDTH, EQUAL, larg), tema) | color(tema.foco) | bgcolor(tema.fundoModal);
}

bool carregarProjetoDemo(IServicosPessoas* svcPessoas,
                         IServicosProjetos* svcProjetos,
                         IServicosQuadros* svcQuadros,
                         IServicosCartaoDeAtividade* svcCartoes,
                         const Email* gestorPreferencial,
                         string& outMensagem) {
    if (!svcPessoas || !svcProjetos || !svcQuadros || !svcCartoes) {
        outMensagem = "Servicos indisponiveis para carregar o projeto demo.";
        return false;
    }

    try {
        Identificador idProj;
        idProj.setValor("DEM001");
        Projeto projCheck;
        projCheck.setIdentificador(idProj);
        if (svcProjetos->ler(&projCheck)) {
            outMensagem = "O projeto demo (DEM001) ja esta carregado.";
            return false;
        }

        // 1. Garantir gestor
        Email emailGestor;
        if (gestorPreferencial != nullptr) {
            emailGestor = *gestorPreferencial;
        } else {
            emailGestor.setEmail("gestor@demo.com");
            Pessoa g;
            g.setEmail(emailGestor);
            if (!svcPessoas->ler(&g)) {
                Nome ng; ng.setNome("Gestor Demo");
                Senha sg; sg.setSenha("demo1");
                Papel pg; pg.setPapel("GESTOR");
                g.setNome(ng);
                g.setSenha(sg);
                g.setPapel(pg);
                svcPessoas->criar(g);
            }
        }

        // 2. Garantir desenvolvedor demo
        Email emailDev;
        emailDev.setEmail("dev@demo.com");
        Pessoa d;
        d.setEmail(emailDev);
        if (!svcPessoas->ler(&d)) {
            Nome nd; nd.setNome("Dev Demo");
            Senha sd; sd.setSenha("demo1");
            Papel pd; pd.setPapel("DESENVOLVEDOR");
            d.setNome(nd);
            d.setSenha(sd);
            d.setPapel(pd);
            svcPessoas->criar(d);
        }

        // 3. Criar projeto demo
        Projeto proj;
        proj.setIdentificador(idProj);
        Nome np; np.setNome("Projeto Demo");
        Texto dp; dp.setValor("Projeto de exemplo inicial.");
        Timestamp ini; ini.setValor("01-MAR-2026-08:00");
        Timestamp fim; fim.setValor("30-MAR-2026-18:00");
        proj.setNome(np);
        proj.setDescricao(dp);
        proj.setInicio(ini);
        proj.setTermino(fim);
        if (!svcProjetos->criar(proj, emailGestor)) {
            outMensagem = "Nao foi possivel criar o projeto demo.";
            return false;
        }

        // 4. Criar quadro demo
        Identificador idQdr;
        idQdr.setValor("QDR001");
        Quadro qdr;
        qdr.setIdentificador(idQdr);
        Nome nq; nq.setNome("Quadro Demo");
        Limite lq; lq.setLimite(3);
        qdr.setNome(nq);
        qdr.setLimite(lq);
        if (!svcQuadros->criar(qdr, idProj)) {
            outMensagem = "Projeto criado, mas falhou ao criar quadro demo.";
            return false;
        }

        // 5. Criar 3 cartoes em estados diferentes
        struct SpecCartao {
            const char* id;
            const char* nome;
            const char* desc;
            const char* prio;
            const char* tam;
            const char* entrada;
            const char* inicio;
            const char* termino;
            int passosMover; // 0 = A FAZER, 1 = FAZENDO, 2 = FEITO
        };
        const vector<SpecCartao> specs = {
            {"CRT001", "Definir escopo", "Levantar requisitos iniciais.", "ALTA", "MEDIO",
             "01-MAR-2026-09:00", "01-MAR-2026-10:00", "01-MAR-2026-12:00", 2},
            {"CRT002", "Criar prototipo", "Montar telas principais.", "MEDIA", "GRANDE",
             "02-MAR-2026-09:00", "02-MAR-2026-10:30", "", 1},
            {"CRT003", "Revisar textos", "Conferir textos da interface.", "BAIXA", "PEQUENO",
             "03-MAR-2026-09:00", "", "", 0}
        };

        Estado estAFazer; estAFazer.setEstado("A FAZER");
        Estado estFazendo; estFazendo.setEstado("FAZENDO");
        Estado estFeito; estFeito.setEstado("FEITO");

        for (const auto& s : specs) {
            CartaoDeAtividade c;
            Identificador cid; cid.setValor(s.id);
            Nome cn; cn.setNome(s.nome);
            Texto cd; cd.setValor(s.desc);
            Prioridade cp; cp.setPrioridade(s.prio);
            Tamanho ct; ct.setTamanho(s.tam);
            Timestamp tsEnt; tsEnt.setValor(s.entrada);
            c.setIdentificador(cid);
            c.setNome(cn);
            c.setDescricao(cd);
            c.setPrioridade(cp);
            c.setTamanho(ct);
            c.setEstado(estAFazer);
            c.setEntrada(tsEnt);
            if (svcCartoes->criar(c, idQdr, emailDev)) {
                if (s.passosMover >= 1) {
                    Timestamp tsIni; tsIni.setValor(s.inicio);
                    svcCartoes->mover(cid, estFazendo, tsIni);
                }
                if (s.passosMover >= 2) {
                    Timestamp tsFim; tsFim.setValor(s.termino);
                    svcCartoes->mover(cid, estFeito, tsFim);
                }
            }
        }

        outMensagem = (gestorPreferencial != nullptr)
            ? "Projeto demo (DEM001) carregado com quadro e 3 cartoes."
            : "Projeto demo carregado! Entre com gestor@demo.com / demo1.";
        return true;
    } catch (const exception&) {
        outMensagem = "Nao foi possivel carregar o projeto demo.";
        return false;
    }
}
