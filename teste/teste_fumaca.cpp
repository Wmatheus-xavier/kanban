/**
 * @file teste_fumaca.cpp
 * @brief Implementacao dos 42 testes de fumaca do sistema Kanban
 *
 * Roteiro dos casos numerados:
 *  1-26  Fluxo completo de sucesso e duplicidades (pessoas, projetos, quadros, cartoes, metricas e exclusoes)
 *  27-29 Seguranca e permissoes por papel (anti-autopromocao, atualizarPapel por Gestor vs Dev, vinculos)
 *  30-35 Regras de projeto/quadro/cartao, getters de relacao, exclusoes restritivas e limite < WIP
 *  36-40 moverComMotivo (transicao, WIP, momento), metricas invalidas e exclusao de pessoa com vinculos
 *  41-42 Persistencia em arquivo (salvar/carregar, recuperacao de .bak e tratamento de arquivo corrompido)
 */

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "teste/teste_fumaca.h"
#include "servicos/servicos_usuarios.h"
#include "servicos/servicos_projetos.h"
#include "servicos/servicos_quadros.h"
#include "servicos/servicos_cartoes.h"
#include "servicos/audit_log.h"
#include "servicos/json.h"
#include "servicos/persistencia.h"
#include "servicos/seguranca.h"
#include "utilitarios/utilitarios.h"

using namespace std;

// ---------------------------------------------------------------------------
// Helpers internos de verificacao
// ---------------------------------------------------------------------------

static int sTotal  = 0;
static int sFalhas = 0;

/// Avalia condicao e imprime resultado numerado.
static void verificar(int num, bool condicao, const string& descricao) {
    sTotal++;
    if (condicao) {
        cout << "  [OK]    " << num << " - " << descricao << "\n";
    } else {
        cout << "  [FALHA] " << num << " - " << descricao << "\n";
        sFalhas++;
    }
}

// ---------------------------------------------------------------------------
// executarTesteFumaca
// ---------------------------------------------------------------------------

bool executarTesteFumaca() {
    // Zera contadores (permite chamada multipla sem acumular)
    sTotal  = 0;
    sFalhas = 0;

    cout << "\n========== TESTE DE FUMACA ==========\n";

    // -----------------------------------------------------------------------
    // Instanciar containers e controladoras na pilha
    // -----------------------------------------------------------------------
    ContainerPessoas              cntrPessoas;
    ContainerProjetos             cntrProjetos;
    ContainerQuadros              cntrQuadros;
    ContainerCartoes              cntrCartoes;

    CntrServicosAutenticacao      svcAutenticacao(&cntrPessoas);
    CntrServicosPessoas           svcPessoas(&cntrPessoas, &cntrProjetos, &cntrCartoes);
    CntrServicosProjetos          svcProjetos(&cntrProjetos, &cntrPessoas, &cntrQuadros);
    CntrServicosQuadros           svcQuadros(&cntrQuadros, &cntrProjetos, &cntrCartoes);
    CntrServicosCartaoDeAtividade svcCartoes(&cntrCartoes, &cntrQuadros, &cntrPessoas);

    // -----------------------------------------------------------------------
    // Dominio — objetos reutilizados ao longo dos testes
    // -----------------------------------------------------------------------
    Email eGestor; eGestor.setEmail("gestor@kanban.com");
    Senha sGestor; sGestor.setSenha("abc12");
    Email eDev;    eDev.setEmail("dev@kanban.com");
    Senha sDev;    sDev.setSenha("xyz99");

    Identificador idProj; idProj.setValor("PRJ001");
    Identificador idQ;    idQ.setValor("QDR001");
    Identificador idC;    idC.setValor("CAR001");

    // -----------------------------------------------------------------------
    // CASO 1 — Criar gestor
    // -----------------------------------------------------------------------
    {
        Pessoa p;
        Nome  n; n.setNome("Gestor Kanban");
        Papel pp; pp.setPapel("GESTOR");
        p.setEmail(eGestor); p.setNome(n); p.setSenha(sGestor); p.setPapel(pp);
        verificar(1, svcPessoas.criar(p), "Criar gestor");
    }

    // -----------------------------------------------------------------------
    // CASO 2 — Criar desenvolvedor
    // -----------------------------------------------------------------------
    {
        Pessoa p;
        Nome  n; n.setNome("Dev Kanban");
        Papel pp; pp.setPapel("DESENVOLVEDOR");
        p.setEmail(eDev); p.setNome(n); p.setSenha(sDev); p.setPapel(pp);
        verificar(2, svcPessoas.criar(p), "Criar desenvolvedor");
    }

    // -----------------------------------------------------------------------
    // CASO 3 — Criar pessoa com email duplicado deve falhar
    // -----------------------------------------------------------------------
    {
        Pessoa p;
        Nome  n; n.setNome("Duplicado");
        Senha s; s.setSenha("aaa11");
        Papel pp; pp.setPapel("GESTOR");
        p.setEmail(eGestor); p.setNome(n); p.setSenha(s); p.setPapel(pp);
        verificar(3, !svcPessoas.criar(p), "Criar pessoa duplicada deve falhar");
    }

    // -----------------------------------------------------------------------
    // CASO 4 — Autenticar gestor com credenciais corretas
    // -----------------------------------------------------------------------
    {
        Papel papelAuth;
        bool ok = svcAutenticacao.autenticar(eGestor, sGestor, &papelAuth);
        verificar(4, ok && papelAuth.getPapel() == "GESTOR",
                  "Autenticar gestor com senha correta");
    }

    // -----------------------------------------------------------------------
    // CASO 5 — Autenticar com senha errada deve falhar
    // -----------------------------------------------------------------------
    {
        Senha senhaErrada; senhaErrada.setSenha("zzz99");
        Papel papelAuth;
        verificar(5, !svcAutenticacao.autenticar(eGestor, senhaErrada, &papelAuth),
                  "Autenticar com senha errada deve falhar");
    }

    // -----------------------------------------------------------------------
    // CASO 6 — Ler dados de pessoa cadastrada
    // -----------------------------------------------------------------------
    {
        Pessoa p; p.setEmail(eGestor);
        bool ok = svcPessoas.ler(&p);
        verificar(6, ok && p.getNome().getNome() == "Gestor Kanban",
                  "Ler dados do gestor");
    }

    // -----------------------------------------------------------------------
    // CASO 7 — Listar pessoas (espera 2)
    // -----------------------------------------------------------------------
    {
        list<Email> lista;
        svcPessoas.listar(&lista);
        verificar(7, lista.size() == 2, "Listar 2 pessoas cadastradas");
    }

    // -----------------------------------------------------------------------
    // CASO 8 — Atualizar nome de pessoa
    // -----------------------------------------------------------------------
    {
        Pessoa p; p.setEmail(eGestor);
        svcPessoas.ler(&p);
        Nome novoNome; novoNome.setNome("Gestor Novo");
        p.setNome(novoNome);
        bool upd = svcPessoas.atualizar(p);
        Pessoa pCheck; pCheck.setEmail(eGestor);
        svcPessoas.ler(&pCheck);
        verificar(8, upd && pCheck.getNome().getNome() == "Gestor Novo",
                  "Atualizar nome de pessoa");
    }

    // -----------------------------------------------------------------------
    // CASO 9 — Criar projeto vinculado ao gestor
    // -----------------------------------------------------------------------
    {
        Projeto proj;
        Nome    n;  n.setNome("Projeto Alpha");
        Texto   d;  d.setValor("Descricao do projeto.");
        Timestamp ini; ini.setValor("1-JAN-2024-08:00");
        Timestamp fim; fim.setValor("31-DEZ-2024-23:59");
        proj.setIdentificador(idProj); proj.setNome(n);
        proj.setDescricao(d); proj.setInicio(ini); proj.setTermino(fim);
        verificar(9, svcProjetos.criar(proj, eGestor), "Criar projeto");
    }

    // -----------------------------------------------------------------------
    // CASO 10 — Criar projeto duplicado deve falhar
    // -----------------------------------------------------------------------
    {
        Projeto proj;
        Nome    n; n.setNome("Duplicado");
        Texto   d; d.setValor("Duplicado.");
        Timestamp ini; ini.setValor("1-JAN-2024-08:00");
        Timestamp fim; fim.setValor("31-DEZ-2024-23:59");
        proj.setIdentificador(idProj); proj.setNome(n);
        proj.setDescricao(d); proj.setInicio(ini); proj.setTermino(fim);
        verificar(10, !svcProjetos.criar(proj, eGestor),
                  "Criar projeto duplicado deve falhar");
    }

    // -----------------------------------------------------------------------
    // CASO 11 — Ler dados de projeto cadastrado
    // -----------------------------------------------------------------------
    {
        Projeto p; p.setIdentificador(idProj);
        bool ok = svcProjetos.ler(&p);
        verificar(11, ok && p.getNome().getNome() == "Projeto Alpha",
                  "Ler dados do projeto");
    }

    // -----------------------------------------------------------------------
    // CASO 12 — Listar projetos (espera 1)
    // -----------------------------------------------------------------------
    {
        list<Identificador> lista;
        svcProjetos.listar(&lista);
        verificar(12, lista.size() == 1, "Listar 1 projeto cadastrado");
    }

    // -----------------------------------------------------------------------
    // CASO 13 — Atualizar dados de projeto
    // -----------------------------------------------------------------------
    {
        Projeto p; p.setIdentificador(idProj);
        svcProjetos.ler(&p);
        Nome novoNome; novoNome.setNome("Projeto Beta");
        p.setNome(novoNome);
        bool upd = svcProjetos.atualizar(p);
        Projeto pCheck; pCheck.setIdentificador(idProj);
        svcProjetos.ler(&pCheck);
        verificar(13, upd && pCheck.getNome().getNome() == "Projeto Beta",
                  "Atualizar nome de projeto");
    }

    // -----------------------------------------------------------------------
    // CASO 14 — Criar quadro vinculado ao projeto
    // -----------------------------------------------------------------------
    {
        Quadro q;
        Nome   n; n.setNome("Quadro Sprint");
        Limite l; l.setLimite(3);
        q.setIdentificador(idQ); q.setNome(n); q.setLimite(l);
        verificar(14, svcQuadros.criar(q, idProj), "Criar quadro");
    }

    // -----------------------------------------------------------------------
    // CASO 15 — Criar quadro duplicado deve falhar
    // -----------------------------------------------------------------------
    {
        Quadro q;
        Nome   n; n.setNome("Duplicado");
        Limite l; l.setLimite(2);
        q.setIdentificador(idQ); q.setNome(n); q.setLimite(l);
        verificar(15, !svcQuadros.criar(q, idProj),
                  "Criar quadro duplicado deve falhar");
    }

    // -----------------------------------------------------------------------
    // CASO 16 — Ler dados de quadro cadastrado
    // -----------------------------------------------------------------------
    {
        Quadro q; q.setIdentificador(idQ);
        bool ok = svcQuadros.ler(&q);
        verificar(16, ok && q.getLimite().getLimite() == 3,
                  "Ler dados do quadro (limite 3)");
    }

    // -----------------------------------------------------------------------
    // CASO 17 — Listar quadros (espera 1)
    // -----------------------------------------------------------------------
    {
        list<Identificador> lista;
        svcQuadros.listar(&lista);
        verificar(17, lista.size() == 1, "Listar 1 quadro cadastrado");
    }

    // -----------------------------------------------------------------------
    // CASO 18 — Atualizar quadro (limite >= WIP atual=0)
    // -----------------------------------------------------------------------
    {
        Quadro q; q.setIdentificador(idQ);
        svcQuadros.ler(&q);
        Limite novoLimite; novoLimite.setLimite(5);
        q.setLimite(novoLimite);
        bool upd = svcQuadros.atualizar(q);
        Quadro qCheck; qCheck.setIdentificador(idQ);
        svcQuadros.ler(&qCheck);
        verificar(18, upd && qCheck.getLimite().getLimite() == 5,
                  "Atualizar limite do quadro para 5");
    }

    // -----------------------------------------------------------------------
    // CASO 19 — Criar cartao vinculado ao quadro e ao dev
    // -----------------------------------------------------------------------
    {
        CartaoDeAtividade c;
        Nome      n;   n.setNome("Tarefa Um");
        Texto     d;   d.setValor("Implementar funcionalidade.");
        Prioridade pr; pr.setPrioridade("ALTA");
        Estado    est; est.setEstado("A FAZER");
        Tamanho   tam; tam.setTamanho("MEDIO");
        Timestamp ent; ent.setValor("2-JAN-2024-09:00");
        c.setIdentificador(idC); c.setNome(n); c.setDescricao(d);
        c.setPrioridade(pr); c.setEstado(est); c.setTamanho(tam);
        c.setEntrada(ent); c.setInicio(ent); c.setTermino(ent);
        verificar(19, svcCartoes.criar(c, idQ, eDev), "Criar cartao");
    }

    // -----------------------------------------------------------------------
    // CASO 20 — Criar cartao duplicado deve falhar
    // -----------------------------------------------------------------------
    {
        CartaoDeAtividade c;
        Nome      n;   n.setNome("Duplicado");
        Texto     d;   d.setValor("Dup.");
        Prioridade pr; pr.setPrioridade("BAIXA");
        Estado    est; est.setEstado("A FAZER");
        Tamanho   tam; tam.setTamanho("PEQUENO");
        Timestamp ent; ent.setValor("2-JAN-2024-09:00");
        c.setIdentificador(idC); c.setNome(n); c.setDescricao(d);
        c.setPrioridade(pr); c.setEstado(est); c.setTamanho(tam);
        c.setEntrada(ent); c.setInicio(ent); c.setTermino(ent);
        verificar(20, !svcCartoes.criar(c, idQ, eDev),
                  "Criar cartao duplicado deve falhar");
    }

    // -----------------------------------------------------------------------
    // CASO 21 — Ler dados de cartao cadastrado
    // -----------------------------------------------------------------------
    {
        CartaoDeAtividade c; c.setIdentificador(idC);
        bool ok = svcCartoes.ler(&c);
        verificar(21, ok && c.getEstado().getEstado() == "A FAZER",
                  "Ler cartao; estado inicial A FAZER");
    }

    // -----------------------------------------------------------------------
    // CASO 22 — Listar cartoes (espera 1)
    // -----------------------------------------------------------------------
    {
        list<Identificador> lista;
        svcCartoes.listar(&lista);
        verificar(22, lista.size() == 1, "Listar 1 cartao cadastrado");
    }

    // -----------------------------------------------------------------------
    // CASO 23 — Atualizar cartao (nome, descricao, prioridade, tamanho)
    // -----------------------------------------------------------------------
    {
        CartaoDeAtividade c; c.setIdentificador(idC);
        svcCartoes.ler(&c);
        Nome      novoNome; novoNome.setNome("Tarefa Atualiz");
        Texto     novaDesc; novaDesc.setValor("Descricao atualizada.");
        Prioridade novaPri; novaPri.setPrioridade("BAIXA");
        Tamanho   novoTam; novoTam.setTamanho("PEQUENO");
        c.setNome(novoNome); c.setDescricao(novaDesc);
        c.setPrioridade(novaPri); c.setTamanho(novoTam);
        bool upd = svcCartoes.atualizar(c);
        CartaoDeAtividade cCheck; cCheck.setIdentificador(idC);
        svcCartoes.ler(&cCheck);
        verificar(23,
            upd &&
            cCheck.getNome().getNome() == "Tarefa Atualiz" &&
            cCheck.getEstado().getEstado() == "A FAZER",
            "Atualizar cartao preserva estado A FAZER");
    }

    // -----------------------------------------------------------------------
    // CASO 24 — Mover A FAZER -> FAZENDO; verificar WIP e inicio gravado
    // -----------------------------------------------------------------------
    {
        Estado  fazendo; fazendo.setEstado("FAZENDO");
        Timestamp tFaz;  tFaz.setValor("3-JAN-2024-10:00");
        bool ok = svcCartoes.mover(idC, fazendo, tFaz);

        int wip = -1;
        svcCartoes.lerWip(idQ, wip);

        CartaoDeAtividade cCheck; cCheck.setIdentificador(idC);
        svcCartoes.ler(&cCheck);

        verificar(24,
            ok &&
            wip == 1 &&
            cCheck.getEstado().getEstado() == "FAZENDO" &&
            cCheck.getInicio().getValor() == "3-JAN-2024-10:00",
            "Mover A FAZER->FAZENDO; WIP=1; inicio gravado");
    }

    // -----------------------------------------------------------------------
    // CASO 25 — Mover FAZENDO -> FEITO; verificar WIP, termino, ciclo, lead
    // -----------------------------------------------------------------------
    {
        Estado  feito; feito.setEstado("FEITO");
        Timestamp tFei; tFei.setValor("5-JAN-2024-18:00");
        bool ok = svcCartoes.mover(idC, feito, tFei);

        int wip = -1;
        svcCartoes.lerWip(idQ, wip);

        // termino - inicio = 5-JAN-2024-18:00 - 3-JAN-2024-10:00
        //   = 2 dias e 8 h = 2*1440 + 480 = 3360 min
        double ciclo = -1.0;
        svcCartoes.lerTempoCiclo(idC, ciclo);

        // termino - entrada = 5-JAN-2024-18:00 - 2-JAN-2024-09:00
        //   = 3 dias e 9 h = 3*1440 + 540 = 4860 min
        double lead = -1.0;
        svcCartoes.lerLeadTime(idC, lead);

        double mediaCiclo = -1.0, mediaLead = -1.0;
        svcCartoes.lerTempoCicloMedio(idQ, mediaCiclo);
        svcCartoes.lerLeadTimeMedio(idQ, mediaLead);

        verificar(25,
            ok &&
            wip == 0 &&
            ciclo == 3360.0 &&
            lead  == 4860.0 &&
            mediaCiclo == 3360.0 &&
            mediaLead  == 4860.0,
            "Mover FAZENDO->FEITO; WIP=0; ciclo=3360; lead=4860; medias corretas");
    }

    // -----------------------------------------------------------------------
    // CASO 26 — Excluir em cascata: cartao, quadro, projeto, dev, gestor
    // -----------------------------------------------------------------------
    {
        bool exclCartao  = svcCartoes.excluir(idC);
        bool exclQuadro  = svcQuadros.excluir(idQ);
        bool exclProjeto = svcProjetos.excluir(idProj);
        bool exclDev     = svcPessoas.excluir(eDev);
        bool exclGestor  = svcPessoas.excluir(eGestor);

        verificar(26,
            exclCartao && exclQuadro && exclProjeto && exclDev && exclGestor,
            "Excluir cartao, quadro, projeto, dev e gestor em cascata");
    }

    // =======================================================================
    // CASOS 27-42 — Erros, permissoes por papel, relacoes e persistencia
    // =======================================================================
    Email eG2; eG2.setEmail("gestor2@kanban.com");
    Senha sG2; sG2.setSenha("abc12");
    Email eD2; eD2.setEmail("dev2@kanban.com");
    Senha sD2; sD2.setSenha("xyz99");
    Email eD3; eD3.setEmail("dev3@kanban.com");
    Senha sD3; sD3.setSenha("qwe45");

    {
        Papel pG; pG.setPapel("GESTOR");
        Papel pD; pD.setPapel("DESENVOLVEDOR");
        Nome nG; nG.setNome("Gestor Dois");
        Nome nD; nD.setNome("Dev Dois");
        Nome nD3; nD3.setNome("Dev Tres");

        Pessoa g; g.setEmail(eG2); g.setNome(nG); g.setSenha(sG2); g.setPapel(pG);
        Pessoa d; d.setEmail(eD2); d.setNome(nD); d.setSenha(sD2); d.setPapel(pD);
        Pessoa d3; d3.setEmail(eD3); d3.setNome(nD3); d3.setSenha(sD3); d3.setPapel(pD);
        svcPessoas.criar(g);
        svcPessoas.criar(d);
        svcPessoas.criar(d3);
    }

    // CASO 27 — atualizar() nao permite autopromocao de papel
    {
        Pessoa dAlt;
        Nome nAlt; nAlt.setNome("Dev Malicioso");
        Papel pG; pG.setPapel("GESTOR");
        dAlt.setEmail(eD2); dAlt.setNome(nAlt); dAlt.setSenha(sD2); dAlt.setPapel(pG);
        bool falhou = !svcPessoas.atualizar(dAlt);

        Pessoa check; check.setEmail(eD2);
        svcPessoas.ler(&check);
        verificar(27,
            falhou && check.getPapel().getPapel() == "DESENVOLVEDOR",
            "atualizar() bloqueia troca direta de papel (anti-autopromocao)");
    }

    // CASO 28 — atualizarPapel() bloqueado quando solicitante e DESENVOLVEDOR
    {
        Papel pG; pG.setPapel("GESTOR");
        bool falhou = !svcPessoas.atualizarPapel(eD2, eD3, pG);
        verificar(28, falhou, "atualizarPapel() rejeita solicitante DESENVOLVEDOR");
    }

    // CASO 29 — atualizarPapel() funciona para GESTOR sem vinculos e volta a DESENVOLVEDOR
    {
        Papel pG; pG.setPapel("GESTOR");
        Papel pD; pD.setPapel("DESENVOLVEDOR");
        bool promoveu = svcPessoas.atualizarPapel(eG2, eD3, pG);
        Pessoa check; check.setEmail(eD3);
        svcPessoas.ler(&check);
        bool rebaixou = svcPessoas.atualizarPapel(eG2, eD3, pD);
        verificar(29,
            promoveu && check.getPapel().getPapel() == "GESTOR" && rebaixou,
            "atualizarPapel() por GESTOR sem vinculos alterna papel");
    }

    // CASO 30 — Criar projeto com gestor DESENVOLVEDOR falha; termino < inicio falha
    Identificador idP2; idP2.setValor("PRJ002");
    {
        Projeto p;
        Nome np; np.setNome("Projeto Dois");
        Texto dp; dp.setValor("Projeto de teste.");
        Timestamp tIni; tIni.setValor("10-JAN-2024-08:00");
        Timestamp tFim; tFim.setValor("20-JAN-2024-18:00");
        p.setIdentificador(idP2); p.setNome(np); p.setDescricao(dp);
        p.setInicio(tIni); p.setTermino(tFim);

        bool falhouDev = !svcProjetos.criar(p, eD2);

        Projeto pInv = p;
        pInv.setInicio(tFim);
        pInv.setTermino(tIni);
        bool falhouData = !svcProjetos.criar(pInv, eG2);

        bool criouOk = svcProjetos.criar(p, eG2);
        verificar(30,
            falhouDev && falhouData && criouOk,
            "Projeto rejeita gestor DEV e termino < inicio; aceita valido");
    }

    // CASO 31 — Getters de relacao: lerGestor, lerProjeto e listarPorProjeto
    Identificador idQ2; idQ2.setValor("QDR002");
    {
        Quadro q;
        Nome nq; nq.setNome("Quadro Dois");
        Limite lim; lim.setLimite(1);
        q.setIdentificador(idQ2); q.setNome(nq); q.setLimite(lim);
        bool criouQ = svcQuadros.criar(q, idP2);

        Email gestorLido;
        bool okGestor = svcProjetos.lerGestor(idP2, &gestorLido);

        Identificador projLido;
        bool okProj = svcQuadros.lerProjeto(idQ2, &projLido);

        list<Identificador> quadrosProj;
        bool okLista = svcQuadros.listarPorProjeto(idP2, &quadrosProj);

        verificar(31,
            criouQ && okGestor && gestorLido.getEmail() == eG2.getEmail() &&
            okProj && projLido.getValor() == "PRJ002" &&
            okLista && quadrosProj.size() == 1 && quadrosProj.front().getValor() == "QDR002",
            "Relacoes lerGestor, lerProjeto e listarPorProjeto corretas");
    }

    // CASO 32 — Criar cartao com GESTOR como dev falha; criar 2 cartoes validos
    Identificador idC2; idC2.setValor("CAR002");
    Identificador idC3; idC3.setValor("CAR003");
    {
        CartaoDeAtividade c;
        Nome nc; nc.setNome("Cartao Dois");
        Texto dc; dc.setValor("Primeiro cartao.");
        Prioridade pr; pr.setPrioridade("BAIXA");
        Tamanho tm; tm.setTamanho("PEQUENO");
        Estado est; est.setEstado("A FAZER");
        Timestamp tEnt; tEnt.setValor("1-FEV-2024-09:00");
        c.setIdentificador(idC2); c.setNome(nc); c.setDescricao(dc);
        c.setPrioridade(pr); c.setTamanho(tm); c.setEstado(est); c.setEntrada(tEnt);

        bool falhouGestor = !svcCartoes.criar(c, idQ2, eG2);
        bool okC2 = svcCartoes.criar(c, idQ2, eD2);

        CartaoDeAtividade c3;
        Nome nc3; nc3.setNome("Cartao Tres");
        Texto dc3; dc3.setValor("Cartao prioritario.");
        Prioridade pr3; pr3.setPrioridade("ALTA");
        c3.setIdentificador(idC3); c3.setNome(nc3); c3.setDescricao(dc3);
        c3.setPrioridade(pr3); c3.setTamanho(tm); c3.setEstado(est); c3.setEntrada(tEnt);
        bool okC3 = svcCartoes.criar(c3, idQ2, eD2);

        verificar(32,
            falhouGestor && okC2 && okC3,
            "Cartao rejeita GESTOR como dev e cria cartoes validos");
    }

    // CASO 33 — Exclusao restritiva: projeto com quadro e quadro com cartoes falham
    {
        bool falhouProj = !svcProjetos.excluir(idP2);
        bool falhouQuadro = !svcQuadros.excluir(idQ2);
        verificar(33,
            falhouProj && falhouQuadro,
            "Exclusao restritiva bloqueia projeto com quadros e quadro com cartoes");
    }

    // CASO 34 — Exclusao de pessoa com vinculos e atualizarPapel com vinculos falham
    {
        Papel pD; pD.setPapel("DESENVOLVEDOR");
        Papel pG; pG.setPapel("GESTOR");
        bool exclG = !svcPessoas.excluir(eG2);
        bool exclD = !svcPessoas.excluir(eD2);
        bool papelG = !svcPessoas.atualizarPapel(eG2, eG2, pD);
        bool papelD = !svcPessoas.atualizarPapel(eG2, eD2, pG);
        verificar(34,
            exclG && exclD && papelG && papelD,
            "Pessoa com projeto/cartao nao pode ser excluida nem trocar papel");
    }

    // CASO 35 — Consultas de cartao: lerQuadro, lerDesenvolvedor, listarPorQuadro/Estado/Dev, lerContagem
    {
        Identificador qLido;
        Email dLido;
        list<CartaoDeAtividade> porQuadro, porEstado, porDev;
        int af = -1, fz = -1, ft = -1;
        Estado estAF; estAF.setEstado("A FAZER");

        bool ok1 = svcCartoes.lerQuadro(idC2, &qLido);
        bool ok2 = svcCartoes.lerDesenvolvedor(idC2, &dLido);
        bool ok3 = svcCartoes.listarPorQuadro(idQ2, &porQuadro);
        bool ok4 = svcCartoes.listarPorQuadroEEstado(idQ2, estAF, &porEstado);
        bool ok5 = svcCartoes.listarPorDesenvolvedor(eD2, &porDev);
        bool ok6 = svcCartoes.lerContagem(idQ2, af, fz, ft);

        // CAR003 (ALTA) deve vir antes de CAR002 (BAIXA)
        bool ordemOk = porQuadro.size() == 2 &&
                       porQuadro.front().getIdentificador().getValor() == "CAR003";

        verificar(35,
            ok1 && qLido.getValor() == "QDR002" &&
            ok2 && dLido.getEmail() == eD2.getEmail() &&
            ok3 && ordemOk &&
            ok4 && porEstado.size() == 2 &&
            ok5 && porDev.size() == 2 &&
            ok6 && af == 2 && fz == 0 && ft == 0,
            "Consultas e ordenacao de cartoes e lerContagem corretas");
    }

    // CASO 36 — moverComMotivo falha em transicao invalida (A FAZER -> FEITO)
    {
        Estado feito; feito.setEstado("FEITO");
        Timestamp tMov; tMov.setValor("2-FEV-2024-10:00");
        string motivo;
        bool falhou = !svcCartoes.moverComMotivo(idC2, feito, tMov, &motivo);
        verificar(36,
            falhou && !motivo.empty(),
            "moverComMotivo rejeita salto A FAZER->FEITO com motivo");
    }

    // CASO 37 — moverComMotivo falha por WIP atingido
    {
        Estado fazendo; fazendo.setEstado("FAZENDO");
        Timestamp tMov; tMov.setValor("2-FEV-2024-10:00");
        string motivo;
        bool moveu1 = svcCartoes.moverComMotivo(idC2, fazendo, tMov, &motivo);
        bool falhouWip = !svcCartoes.moverComMotivo(idC3, fazendo, tMov, &motivo);

        verificar(37,
            moveu1 && falhouWip && !motivo.empty(),
            "moverComMotivo rejeita movimento quando WIP >= limite");
    }

    // CASO 38 — Atualizar quadro para limite < WIP falha quando WIP=2
    {
        Quadro q2;
        Nome nq; nq.setNome("Quadro Dois");
        Limite lim2; lim2.setLimite(2);
        q2.setIdentificador(idQ2); q2.setNome(nq); q2.setLimite(lim2);
        bool subiuLim = svcQuadros.atualizar(q2);

        Estado fazendo; fazendo.setEstado("FAZENDO");
        Timestamp tMov; tMov.setValor("2-FEV-2024-11:00");
        bool moveu2 = svcCartoes.mover(idC3, fazendo, tMov);

        Limite lim1; lim1.setLimite(1);
        q2.setLimite(lim1);
        bool falhouReduzir = !svcQuadros.atualizar(q2);

        verificar(38,
            subiuLim && moveu2 && falhouReduzir,
            "Atualizar quadro rejeita limite menor que WIP atual");
    }

    // CASO 39 — moverComMotivo rejeita momento anterior ao inicio; metricas de nao-FEITO falham
    {
        Estado feito; feito.setEstado("FEITO");
        Timestamp tAnt; tAnt.setValor("1-FEV-2024-08:00");
        string motivo;
        bool falhouData = !svcCartoes.moverComMotivo(idC2, feito, tAnt, &motivo);

        double ciclo = 0.0, lead = 0.0, mc = 0.0, ml = 0.0;
        bool fCiclo = !svcCartoes.lerTempoCiclo(idC2, ciclo);
        bool fLead = !svcCartoes.lerLeadTime(idC2, lead);
        bool fMc = !svcCartoes.lerTempoCicloMedio(idQ2, mc);
        bool fMl = !svcCartoes.lerLeadTimeMedio(idQ2, ml);

        verificar(39,
            falhouData && !motivo.empty() && fCiclo && fLead && fMc && fMl,
            "Momento anterior ao inicio e metricas sem cartao FEITO falham");
    }

    // CASO 40 — Concluir cartao e verificar lerContagem atualizada
    {
        Estado feito; feito.setEstado("FEITO");
        Timestamp tFim; tFim.setValor("3-FEV-2024-10:00");
        bool ok = svcCartoes.mover(idC2, feito, tFim);
        int af = -1, fz = -1, ft = -1;
        svcCartoes.lerContagem(idQ2, af, fz, ft);
        verificar(40,
            ok && af == 0 && fz == 1 && ft == 1,
            "lerContagem reflete 0 A FAZER, 1 FAZENDO, 1 FEITO");
    }

    // CASO 41 — Persistencia: salvar e carregar em novos containers
    const std::filesystem::path dirTemp = std::filesystem::temp_directory_path();
    const string arqDados = (dirTemp / "kanban_smoke_dados.txt").string();
    const string arqBak = arqDados + ".bak";
    const string arqTmp = arqDados + ".tmp";
    const string arqCorr = arqDados + ".corrompido";
    std::remove(arqDados.c_str());
    std::remove(arqBak.c_str());
    std::remove(arqTmp.c_str());
    std::remove(arqCorr.c_str());

    {
        Persistencia pOrig(arqDados, &cntrPessoas, &cntrProjetos, &cntrQuadros, &cntrCartoes);
        bool salvou = pOrig.salvar();

        ContainerPessoas cp;
        ContainerProjetos cj;
        ContainerQuadros cq;
        ContainerCartoes cc;
        Persistencia pNovo(arqDados, &cp, &cj, &cq, &cc);
        Persistencia::Resultado res = pNovo.carregar();

        CntrServicosCartaoDeAtividade svcCNovo(&cc, &cq, &cp);
        int af = -1, fz = -1, ft = -1;
        svcCNovo.lerContagem(idQ2, af, fz, ft);

        verificar(41,
            salvou && res == Persistencia::Resultado::CARREGADO &&
            cp.listar().size() == 3 && cj.listar().size() == 1 &&
            cq.listar().size() == 1 && af == 0 && fz == 1 && ft == 1,
            "Persistencia salva e carrega containers e relacoes");
    }

    // CASO 42 — Persistencia: recuperacao de .bak e tratamento de arquivo corrompido
    {
        {
            Persistencia pOrig(arqDados, &cntrPessoas, &cntrProjetos, &cntrQuadros, &cntrCartoes);
            pOrig.salvar();
            pOrig.salvar(); // garante arqBak valido
        }
        {
            ofstream out(arqDados, ios::trunc);
            out << "LIXO_CORROMPIDO\n";
        }

        ContainerPessoas cp1;
        ContainerProjetos cj1;
        ContainerQuadros cq1;
        ContainerCartoes cc1;
        Persistencia pRec(arqDados, &cp1, &cj1, &cq1, &cc1);
        Persistencia::Resultado resBak = pRec.carregar();

        {
            ofstream out(arqDados, ios::trunc);
            out << "CORROMPIDO_TOTAL\n";
        }
        std::remove(arqBak.c_str());

        ContainerPessoas cp2;
        ContainerProjetos cj2;
        ContainerQuadros cq2;
        ContainerCartoes cc2;
        Persistencia pCorr(arqDados, &cp2, &cj2, &cq2, &cc2);
        Persistencia::Resultado resCorr = pCorr.carregar();

        std::remove(arqDados.c_str());
        std::remove(arqBak.c_str());
        std::remove(arqTmp.c_str());
        std::remove(arqCorr.c_str());

        verificar(42,
            resBak == Persistencia::Resultado::RECUPERADO_BACKUP &&
            cp1.listar().size() == 3 &&
            resCorr == Persistencia::Resultado::CORROMPIDO &&
            cp2.listar().empty(),
            "Persistencia recupera de .bak e isola arquivo corrompido");
    }

    // CASO 43 — SHA-256 vetor oficial NIST ("abc")
    {
        string esperado = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
        verificar(43,
            seguranca::sha256Hex("abc") == esperado,
            "SHA-256 corresponde ao vetor oficial NIST");
    }

    // CASO 44 — PBKDF2-HMAC-SHA256: salts unicos, verifica certa, rejeita errada
    {
        string h1 = seguranca::gerarHashSenha("ab123", 1000);
        string h2 = seguranca::gerarHashSenha("ab123", 1000);
        verificar(44,
            seguranca::ehHashSenha(h1) &&
            h1 != h2 &&
            seguranca::verificarHashSenha("ab123", h1) &&
            !seguranca::verificarHashSenha("ab124", h1) &&
            !seguranca::compararTempoConstante("abc", "abd") &&
            seguranca::compararTempoConstante("xyz", "xyz"),
            "PBKDF2 gera salts unicos, valida senha e compara em tempo constante");
    }

    // CASO 45 — Persistencia JSON v2: sem senha em texto puro e detecta adulteracao SHA-256
    {
        const string arqJson = (dirTemp / "kanban_smoke_v2.json").string();
        std::remove(arqJson.c_str());
        std::remove((arqJson + ".bak").c_str());
        std::remove((arqJson + ".corrompido").c_str());

        ContainerPessoas p1; ContainerProjetos j1; ContainerQuadros q1; ContainerCartoes c1;
        Pessoa u;
        Email em; em.setEmail("ana@v2.com");
        Nome nm; nm.setNome("Ana Silva");
        Senha sn; sn.setSenha("sec99");
        Papel pp; pp.setPapel("GESTOR");
        u.setEmail(em); u.setNome(nm); u.setSenha(sn); u.setPapel(pp);
        p1.incluir(u);

        Persistencia per1(arqJson, &p1, &j1, &q1, &c1);
        bool salvouJson = per1.salvar();

        // Verifica que a senha em texto puro NAO esta no arquivo JSON
        ifstream ifs(arqJson);
        string conteudoJson((istreambuf_iterator<char>(ifs)), istreambuf_iterator<char>());
        ifs.close();
        bool semTextoPuro = (conteudoJson.find("sec99") == string::npos) &&
                            (conteudoJson.find("$pbkdf2-sha256$") != string::npos);

        // Recarrega e autentica usando PBKDF2
        ContainerPessoas p2; ContainerProjetos j2; ContainerQuadros q2; ContainerCartoes c2;
        Persistencia per2(arqJson, &p2, &j2, &q2, &c2);
        auto resJson = per2.carregar();
        CntrServicosAutenticacao auth2(&p2);
        Papel papelOut;
        Senha snErrada; snErrada.setSenha("err00");
        bool loginOk = auth2.autenticar(em, sn, &papelOut) && papelOut.getPapel() == "GESTOR";
        bool loginErrado = !auth2.autenticar(em, snErrada, &papelOut);

        // Adultera o JSON e garante que o checksum SHA-256 rejeita o arquivo
        size_t posNome = conteudoJson.find("Ana Silva");
        if (posNome != string::npos) conteudoJson.replace(posNome, 9, "Eva Silva");
        {
            ofstream ofs(arqJson, ios::trunc);
            ofs << conteudoJson;
        }
        ContainerPessoas p3; ContainerProjetos j3; ContainerQuadros q3; ContainerCartoes c3;
        Persistencia per3(arqJson, &p3, &j3, &q3, &c3);
        auto resAdulterado = per3.carregar();

        std::remove(arqJson.c_str());
        std::remove((arqJson + ".bak").c_str());
        std::remove((arqJson + ".corrompido").c_str());

        verificar(45,
            salvouJson && semTextoPuro &&
            resJson == Persistencia::Resultado::CARREGADO &&
            loginOk && loginErrado &&
            resAdulterado == Persistencia::Resultado::CORROMPIDO,
            "JSON v2 sem senha plana, auth PBKDF2 e checksum detecta adulteracao");
    }

    // CASO 46 — AuditLog registra eventos estruturados e respeita limite
    {
        AuditLog log;
        log.registrar("LOGIN_OK", "ana@v2.com", "GESTOR");
        log.registrar("MOVER_CARTAO", "CRT001", "FAZENDO");
        log.registrar("SALVAR", "kanban_dados.json");
        auto ult = log.recentes(2);
        verificar(46,
            log.totalEmMemoria() == 3 &&
            ult.size() == 2 &&
            ult[0].acao == "MOVER_CARTAO" &&
            ult[1].acao == "SALVAR",
            "AuditLog registra eventos e retorna janela recente corretamente");
    }

    // -----------------------------------------------------------------------
    // Resultado final
    // -----------------------------------------------------------------------
    cout << "\n=====================================\n";
    cout << "Casos:  " << sTotal
         << "  Passou: " << (sTotal - sFalhas)
         << "  Falhou: " << sFalhas << "\n";
    cout << "RESULTADO: " << (sFalhas == 0 ? "PASSED" : "FAILED") << "\n";
    cout << "=====================================\n";
    return sFalhas == 0;
}
