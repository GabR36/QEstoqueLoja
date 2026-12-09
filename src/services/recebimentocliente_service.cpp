#include "recebimentocliente_service.h"
#include "../infra/databaseconnection_service.h"
#include <QSqlDatabase>
#include <QLocale>
#include <QMap>
#include <QSet>
#include <QDebug>
#include <algorithm>
#include <cmath>

namespace {

const QString FORMATO_DATA = "yyyy-MM-dd HH:mm:ss";

QLocale ptBR() { return QLocale(QLocale::Portuguese, QLocale::Brazil); }

double reais(qint64 c) { return c / 100.0; }

QString dinheiro(double v) { return ptBR().toString(v, 'f', 2); }

QString esc(const QString &s) { return s.toHtmlEscaped(); }

} // namespace

RecebimentoCliente_service::RecebimentoCliente_service(QObject *parent)
    : QObject{parent}
{
}

qint64 RecebimentoCliente_service::centavos(double valor)
{
    return std::llround(valor * 100.0);
}

QString RecebimentoCliente_service::nomeCliente(qlonglong idCliente)
{
    return recebRepo.nomeCliente(idCliente);
}

QList<VendaPrazoDTO> RecebimentoCliente_service::vendasEmAberto(qlonglong idCliente)
{
    QList<VendaPrazoDTO> abertas;
    for (const VendaPrazoDTO &v : recebRepo.listarVendasPrazo(idCliente))
        if (centavos(v.valorFinal) - centavos(v.pago) > 0)
            abertas.append(v);
    return abertas;
}

double RecebimentoCliente_service::totalDevido(qlonglong idCliente)
{
    qint64 total = 0;
    for (const VendaPrazoDTO &v : vendasEmAberto(idCliente))
        total += centavos(v.valorFinal) - centavos(v.pago);
    return reais(total);
}

RecebimentoCliente_service::Distribuicao RecebimentoCliente_service::simular(qlonglong idCliente,
                                                                             double valor)
{
    Distribuicao d;
    const qint64 pago = std::max<qint64>(0, centavos(valor));
    qint64 restante = pago;
    qint64 devido = 0;

    for (const VendaPrazoDTO &v : vendasEmAberto(idCliente)) {
        const qint64 saldo = centavos(v.valorFinal) - centavos(v.pago);
        const qint64 abate = std::min(restante, saldo);
        restante -= abate;
        devido += saldo;

        AbatimentoDTO a;
        a.idVenda      = v.idVenda;
        a.dataVenda    = v.dataHora;
        a.saldoAntes   = reais(saldo);
        a.valorAbatido = reais(abate);
        a.saldoDepois  = reais(saldo - abate);
        d.vendas.append(a);
    }

    d.totalDevido  = reais(devido);
    d.valorPago    = reais(pago);
    d.valorAbatido = reais(pago - restante);
    d.excedente    = reais(restante);
    return d;
}

bool RecebimentoCliente_service::atualizarEstaPago(qlonglong idVenda)
{
    VendaPrazoDTO v = recebRepo.getVendaPrazo(idVenda);
    if (v.idVenda <= 0)
        return false;
    return vendasRepo.atualizarEstaPago(idVenda, centavos(v.valorFinal) - centavos(v.pago) <= 0);
}

RecebimentoCliente_service::Resultado RecebimentoCliente_service::receber(const DadosPagamento &dados)
{
    Resultado r;
    if (dados.idCliente <= 0) {
        r.msg = "Selecione um cliente.";
        return r;
    }
    if (centavos(dados.valor) <= 0) {
        r.msg = "Informe um valor maior que zero.";
        return r;
    }
    if (dados.taxa < 0) {
        r.msg = "A taxa não pode ser negativa.";
        return r;
    }

    Distribuicao d = simular(dados.idCliente, dados.valor);
    if (centavos(d.totalDevido) <= 0) {
        r.msg = "Este cliente não tem compras a prazo em aberto.";
        return r;
    }
    const bool dinheiroEspecie = dados.formaPagamento == "Dinheiro";
    if (centavos(d.excedente) > 0 && !dinheiroEspecie) {
        r.msg = QString("O valor passa da dívida (R$ %1). Troco só é possível em dinheiro.")
                    .arg(dinheiro(d.totalDevido));
        return r;
    }

    const qint64 entregue = dinheiroEspecie ? centavos(dados.valorRecebido) : 0;
    if (entregue > 0 && entregue < centavos(d.valorPago)) {
        r.msg = "O valor recebido é menor que o valor a pagar.";
        return r;
    }

    const QString dataHora = dados.dataHora.isEmpty()
                                 ? QDateTime::currentDateTime().toString(FORMATO_DATA)
                                 : dados.dataHora;
    const double fatorTaxa = dinheiroEspecie ? 1.0 : 1.0 + dados.taxa / 100.0;
    const double taxa = dinheiroEspecie ? 0.0 : dados.taxa;

    // valor_final de cada entrada = abatido + taxa; o do pagamento e a soma
    QList<EntradaVendaDTO> entradas;
    qint64 valorFinalTotal = 0;
    for (const AbatimentoDTO &a : d.vendas) {
        const qint64 abatido = centavos(a.valorAbatido);
        if (abatido <= 0)
            continue;
        const qint64 comTaxa = std::llround(abatido * fatorTaxa);
        EntradaVendaDTO e;
        e.idVenda        = a.idVenda;
        e.total          = reais(abatido);
        e.dataHora       = dataHora;
        e.formaPagamento = dados.formaPagamento;
        e.valorRecebido  = reais(comTaxa);
        e.troco          = 0;
        e.taxa           = taxa;
        e.valorFinal     = reais(comTaxa);
        e.desconto       = 0;
        entradas.append(e);
        valorFinalTotal += comTaxa;
    }

    PagamentoClienteDTO pag;
    pag.idCliente      = dados.idCliente;
    pag.dataHora       = dataHora;
    pag.valor          = d.valorAbatido;
    pag.formaPagamento = dados.formaPagamento;
    pag.taxa           = taxa;
    pag.valorFinal     = reais(valorFinalTotal);
    if (entregue > 0) {
        pag.valorRecebido = reais(entregue);
        pag.troco         = reais(entregue - centavos(d.valorAbatido));
    } else {
        pag.valorRecebido = dinheiroEspecie ? d.valorPago : pag.valorFinal;
        pag.troco         = dinheiroEspecie ? d.excedente : 0;
    }
    pag.observacao     = dados.observacao;

    QSqlDatabase db = DatabaseConnection_service::db();
    if (!DatabaseConnection_service::open() || !db.transaction()) {
        r.msg = "Erro ao abrir o banco de dados.";
        return r;
    }

    auto falhar = [&](const QString &msg) {
        db.rollback();
        r = Resultado();
        r.msg = msg;
        return r;
    };

    const qlonglong idPag = recebRepo.inserirPagamento(pag);
    if (idPag <= 0)
        return falhar("Erro ao gravar o pagamento.");

    for (EntradaVendaDTO &e : entradas) {
        e.idPagamentoCliente = idPag;
        if (entradaRepo.inserir(e) <= 0)
            return falhar(QString("Erro ao gravar o pagamento da compra nº %1.").arg(e.idVenda));
        if (!atualizarEstaPago(e.idVenda))
            return falhar(QString("Erro ao atualizar a compra nº %1.").arg(e.idVenda));
    }

    if (!db.commit())
        return falhar("Erro ao confirmar o pagamento no banco de dados.");

    r.ok           = true;
    r.msg          = "Pagamento registrado.";
    r.idPagamento  = idPag;
    r.distribuicao = d;
    r.troco        = pag.troco;
    r.valorFinal   = pag.valorFinal;
    return r;
}

RecebimentoCliente_service::Resultado RecebimentoCliente_service::desfazerPagamento(qlonglong idPagamento)
{
    Resultado r;
    const QList<EntradaVendaDTO> entradas = recebRepo.getEntradasDoPagamento(idPagamento);

    QSqlDatabase db = DatabaseConnection_service::db();
    if (!DatabaseConnection_service::open() || !db.transaction()) {
        r.msg = "Erro ao abrir o banco de dados.";
        return r;
    }
    bool ok = recebRepo.deletarEntradasDoPagamento(idPagamento)
              && recebRepo.deletarPagamento(idPagamento);
    QSet<qlonglong> vendas;
    for (const EntradaVendaDTO &e : entradas)
        vendas.insert(e.idVenda);
    for (qlonglong idVenda : vendas)
        ok = ok && atualizarEstaPago(idVenda);

    if (!ok || !db.commit()) {
        db.rollback();
        r.msg = "Erro ao desfazer o pagamento.";
        return r;
    }
    r.ok = true;
    r.msg = "Pagamento desfeito.";
    r.idPagamento = idPagamento;
    return r;
}

RecebimentoCliente_service::Resultado RecebimentoCliente_service::apagarEntrada(qlonglong idEntrada)
{
    Resultado r;
    const qlonglong idPag = entradaRepo.getIdPagamentoCliente(idEntrada);

    // id da venda antes de apagar, para atualizar o esta_pago
    qlonglong idVenda = -1;
    if (idPag > 0) {
        for (const EntradaVendaDTO &e : recebRepo.getEntradasDoPagamento(idPag))
            if (e.id == idEntrada)
                idVenda = e.idVenda;
    }

    if (!entradaRepo.deletarEntradaPorId(idEntrada)) {
        r.msg = "Erro ao apagar a entrada.";
        return r;
    }
    if (idVenda > 0)
        atualizarEstaPago(idVenda);
    // o pagamento ficou sem nenhuma parte: some tambem
    if (idPag > 0 && recebRepo.getEntradasDoPagamento(idPag).isEmpty())
        recebRepo.deletarPagamento(idPag);

    r.ok = true;
    r.msg = "Entrada apagada.";
    r.idPagamento = idPag;
    return r;
}

// ================================================================= impressao

RecebimentoCliente_service::Comprovante RecebimentoCliente_service::comprovante(qlonglong idPagamento)
{
    Comprovante c;
    c.pagamento = recebRepo.getPagamento(idPagamento);
    if (c.pagamento.id <= 0)
        return c;
    c.cliente = nomeCliente(c.pagamento.idCliente);
    for (const EntradaVendaDTO &e : recebRepo.getEntradasDoPagamento(idPagamento)) {
        VendaPrazoDTO v = recebRepo.getVendaPrazo(e.idVenda);
        AbatimentoDTO a;
        a.idVenda      = e.idVenda;
        a.dataVenda    = v.dataHora;
        a.valorAbatido = e.total;
        a.saldoDepois  = reais(std::max<qint64>(0, centavos(v.valorFinal) - centavos(v.pago)));
        a.saldoAntes   = a.saldoDepois + e.total;
        c.abatimentos.append(a);
    }
    c.saldoCliente = totalDevido(c.pagamento.idCliente);
    return c;
}

RecebimentoCliente_service::Extrato RecebimentoCliente_service::extrato(qlonglong idCliente,
                                                                       InicioExtrato inicio,
                                                                       const QDate &de,
                                                                       const QDate &ate)
{
    Extrato ex;
    ex.cliente = nomeCliente(idCliente);

    struct Evento {
        QDateTime data;
        int ordem;            // 0 = compra antes de pagamento no mesmo horario
        QString descricao;
        qint64 debito = 0, credito = 0;
    };
    QList<Evento> eventos;

    for (const VendaPrazoDTO &v : recebRepo.listarVendasPrazo(idCliente))
        eventos.append({v.dataHora, 0, QString("Compra nº %1").arg(v.idVenda),
                        centavos(v.valorFinal), 0});

    // entradas do mesmo pagamento FIFO viram uma linha so
    QMap<qlonglong, PagamentoClienteDTO> pagamentos;
    for (const PagamentoClienteDTO &p : recebRepo.listarPagamentosCliente(idCliente))
        pagamentos.insert(p.id, p);
    QMap<qlonglong, Evento> grupos;
    QMap<qlonglong, QStringList> vendasDoGrupo;
    for (const EntradaVendaDTO &e : recebRepo.listarEntradasCliente(idCliente)) {
        const QDateTime data = RecebimentoCliente_repository::lerDataHora(e.dataHora);
        if (e.idPagamentoCliente > 0) {
            Evento &g = grupos[e.idPagamentoCliente];
            if (!g.data.isValid()) {
                g.data = pagamentos.contains(e.idPagamentoCliente)
                             ? RecebimentoCliente_repository::lerDataHora(pagamentos[e.idPagamentoCliente].dataHora)
                             : data;
                g.ordem = 1;
                g.descricao = e.formaPagamento;
            }
            g.credito += centavos(e.total);
            vendasDoGrupo[e.idPagamentoCliente] << QString::number(e.idVenda);
        } else {
            eventos.append({data, 1,
                            QString("Pagamento da compra nº %1 (%2)").arg(e.idVenda).arg(e.formaPagamento),
                            0, centavos(e.total)});
        }
    }
    for (auto it = grupos.begin(); it != grupos.end(); ++it) {
        Evento g = it.value();
        g.descricao = QString("Pagamento (%1) — compras nº %2")
                          .arg(g.descricao, vendasDoGrupo[it.key()].join(", "));
        eventos.append(g);
    }

    std::stable_sort(eventos.begin(), eventos.end(), [](const Evento &a, const Evento &b) {
        if (a.data != b.data)
            return a.data < b.data;
        return a.ordem < b.ordem;
    });

    // saldo depois de cada evento
    QList<qint64> saldos;
    qint64 saldo = 0;
    for (const Evento &e : eventos) {
        saldo += e.debito - e.credito;
        saldos.append(saldo);
    }

    int primeiro = 0;
    int ultimo = eventos.size() - 1;
    if (inicio == InicioExtrato::UltimaQuitacao && !eventos.isEmpty()) {
        // ultima vez em que a divida zerou; se esta quitado agora, mostra o
        // ultimo ciclo (desde a quitacao anterior)
        int fim = eventos.size() - 1;
        if (saldos.last() <= 0)
            fim -= 1;
        int zero = -1;
        for (int i = fim; i >= 0; --i)
            if (saldos[i] <= 0) { zero = i; break; }
        primeiro = zero + 1;
    } else if (inicio == InicioExtrato::Periodo) {
        const QDateTime ini(de.isValid() ? de : QDate(1900, 1, 1), QTime(0, 0));
        const QDateTime fimP(ate.isValid() ? ate : QDate(9999, 12, 31), QTime(23, 59, 59));
        primeiro = eventos.size();
        for (int i = 0; i < eventos.size(); ++i)
            if (eventos[i].data >= ini) { primeiro = i; break; }
        ultimo = primeiro - 1;
        for (int i = primeiro; i < eventos.size(); ++i)
            if (eventos[i].data <= fimP) ultimo = i;
    }

    ex.saldoAnterior = primeiro > 0 ? reais(saldos[primeiro - 1]) : 0;
    for (int i = primeiro; i <= ultimo; ++i) {
        MovimentoClienteDTO m;
        m.dataHora  = eventos[i].data;
        m.descricao = eventos[i].descricao;
        m.debito    = reais(eventos[i].debito);
        m.credito   = reais(eventos[i].credito);
        m.saldo     = reais(saldos[i]);
        ex.movimentos.append(m);
    }
    ex.saldoFinal = ultimo >= 0 && ultimo < saldos.size() ? reais(saldos[ultimo]) : ex.saldoAnterior;

    if (inicio == InicioExtrato::Periodo) {
        ex.de  = de;
        ex.ate = ate;
    } else {
        ex.de  = ex.movimentos.isEmpty() ? QDate::currentDate() : ex.movimentos.first().dataHora.date();
        ex.ate = QDate::currentDate();
    }

    ex.emAberto    = vendasEmAberto(idCliente);
    ex.totalDevido = totalDevido(idCliente);
    return ex;
}

// --------------------------------------------------------------------- HTML

static QString cabecalhoEmpresa(const ConfigDTO &config, const QString &titulo, bool cupom)
{
    QString h;
    h += QString("<p align='center' style='margin:0'><b>%1</b></p>").arg(esc(config.nomeEmpresa));
    if (!config.cnpjEmpresa.isEmpty())
        h += QString("<p align='center' style='margin:0'>CNPJ: %1</p>").arg(esc(config.cnpjEmpresa));
    if (!config.enderecoEmpresa.isEmpty())
        h += QString("<p align='center' style='margin:0'>%1</p>").arg(esc(config.enderecoEmpresa));
    if (!config.telefoneEmpresa.isEmpty())
        h += QString("<p align='center' style='margin:0'>Tel: %1</p>").arg(esc(config.telefoneEmpresa));
    h += QString("<p align='center' style='margin-top:%1px; margin-bottom:%1px; font-size:%2pt'><b>%3</b></p>")
             .arg(cupom ? 4 : 10).arg(cupom ? 9 : 14).arg(esc(titulo));
    return h;
}

static QString inicioHtml(bool cupom)
{
    return QString("<html><body style='font-family:sans-serif; font-size:%1pt'>").arg(cupom ? 7 : 10);
}

QString RecebimentoCliente_service::htmlComprovante(const Comprovante &c, const ConfigDTO &config,
                                                    bool cupom)
{
    const PagamentoClienteDTO &p = c.pagamento;
    const QDateTime data = RecebimentoCliente_repository::lerDataHora(p.dataHora);
    const QString cell = cupom ? "padding:1px" : "padding:3px 6px";

    QString h = inicioHtml(cupom);
    h += cabecalhoEmpresa(config, "Comprovante de Pagamento", cupom);
    h += QString("<p style='margin:0'>Pagamento nº %1<br>Data: %2<br>Cliente: %3</p>")
             .arg(p.id).arg(data.toString("dd/MM/yyyy HH:mm"), esc(c.cliente));

    h += "<hr>";
    h += QString("<table width='100%' cellspacing='0'>"
                 "<tr><td>Valor pago (abatido)</td><td align='right'><b>R$ %1</b></td></tr>"
                 "<tr><td>Forma de pagamento</td><td align='right'>%2</td></tr>")
             .arg(dinheiro(p.valor), esc(p.formaPagamento));
    if (p.taxa > 0.0001)
        h += QString("<tr><td>Taxa (%1%)</td><td align='right'>R$ %2</td></tr>"
                     "<tr><td>Total cobrado</td><td align='right'>R$ %3</td></tr>")
                 .arg(ptBR().toString(p.taxa), dinheiro(p.valorFinal - p.valor), dinheiro(p.valorFinal));
    if (p.troco > 0.0001)
        h += QString("<tr><td>Recebido</td><td align='right'>R$ %1</td></tr>"
                     "<tr><td>Troco</td><td align='right'>R$ %2</td></tr>")
                 .arg(dinheiro(p.valorRecebido), dinheiro(p.troco));
    h += "</table><hr>";

    h += "<p style='margin:0'><b>Compras abatidas</b></p>";
    h += QString("<table width='100%' cellspacing='0' border='%1' style='border-collapse:collapse'>")
             .arg(cupom ? 0 : 1);
    h += QString("<tr><th align='left' style='%1'>Compra</th>%2"
                 "<th align='right' style='%1'>Abatido</th><th align='right' style='%1'>Saldo</th></tr>")
             .arg(cell, cupom ? "" : QString("<th align='left' style='%1'>Data</th>").arg(cell));
    for (const AbatimentoDTO &a : c.abatimentos) {
        h += QString("<tr><td style='%1'>nº %2</td>%3<td align='right' style='%1'>%4</td>"
                     "<td align='right' style='%1'>%5</td></tr>")
                 .arg(cell).arg(a.idVenda)
                 .arg(cupom ? "" : QString("<td style='%1'>%2</td>").arg(cell, a.dataVenda.toString("dd/MM/yyyy")))
                 .arg(dinheiro(a.valorAbatido), a.quitada() ? QString("quitada") : dinheiro(a.saldoDepois));
    }
    h += "</table><hr>";
    h += QString("<p style='margin:0; font-size:%1pt'><b>Saldo devedor atual: R$ %2</b></p>")
             .arg(cupom ? 8 : 12).arg(dinheiro(c.saldoCliente));
    if (!p.observacao.trimmed().isEmpty())
        h += QString("<p>Obs.: %1</p>").arg(esc(p.observacao));
    h += "</body></html>";
    return h;
}

QString RecebimentoCliente_service::htmlExtrato(const Extrato &e, const ConfigDTO &config, bool cupom)
{
    const QString cell = cupom ? "padding:1px" : "padding:3px 6px";
    QString h = inicioHtml(cupom);
    h += cabecalhoEmpresa(config, "Extrato do Cliente", cupom);
    h += QString("<p style='margin:0'>Cliente: <b>%1</b><br>Período: %2 a %3<br>Emitido em: %4</p>")
             .arg(esc(e.cliente), e.de.toString("dd/MM/yyyy"), e.ate.toString("dd/MM/yyyy"),
                  QDateTime::currentDateTime().toString("dd/MM/yyyy HH:mm"));
    h += "<hr>";

    // movimentacao
    h += QString("<table width='100%' cellspacing='0' border='%1' style='border-collapse:collapse'>")
             .arg(cupom ? 0 : 1);
    if (cupom)
        h += QString("<tr><th align='left' style='%1'>Data</th><th align='left' style='%1'>Descrição</th>"
                     "<th align='right' style='%1'>Valor</th><th align='right' style='%1'>Saldo</th></tr>")
                 .arg(cell);
    else
        h += QString("<tr><th align='left' style='%1'>Data</th><th align='left' style='%1'>Descrição</th>"
                     "<th align='right' style='%1'>Débito</th><th align='right' style='%1'>Crédito</th>"
                     "<th align='right' style='%1'>Saldo</th></tr>").arg(cell);

    const int colunas = cupom ? 4 : 5;
    h += QString("<tr><td colspan='%1' style='%2'><i>Saldo anterior</i></td>"
                 "<td align='right' style='%2'><i>%3</i></td></tr>")
             .arg(colunas - 1).arg(cell, dinheiro(e.saldoAnterior));

    for (const MovimentoClienteDTO &m : e.movimentos) {
        const QString data = m.dataHora.toString(cupom ? "dd/MM/yy" : "dd/MM/yyyy");
        if (cupom) {
            const QString valor = m.debito > 0 ? "+" + dinheiro(m.debito) : "-" + dinheiro(m.credito);
            h += QString("<tr><td style='%1'>%2</td><td style='%1'>%3</td><td align='right' style='%1'>%4</td>"
                         "<td align='right' style='%1'>%5</td></tr>")
                     .arg(cell, data, esc(m.descricao), valor, dinheiro(m.saldo));
        } else {
            h += QString("<tr><td style='%1'>%2</td><td style='%1'>%3</td><td align='right' style='%1'>%4</td>"
                         "<td align='right' style='%1'>%5</td><td align='right' style='%1'>%6</td></tr>")
                     .arg(cell, data, esc(m.descricao),
                          m.debito > 0 ? dinheiro(m.debito) : QString(),
                          m.credito > 0 ? dinheiro(m.credito) : QString(),
                          dinheiro(m.saldo));
        }
    }
    if (e.movimentos.isEmpty())
        h += QString("<tr><td colspan='%1' style='%2'>Nenhum movimento no período.</td></tr>")
                 .arg(colunas).arg(cell);
    h += QString("<tr><td colspan='%1' style='%2'><b>Saldo no fim do período</b></td>"
                 "<td align='right' style='%2'><b>%3</b></td></tr>")
             .arg(colunas - 1).arg(cell, dinheiro(e.saldoFinal));
    h += "</table>";

    // compras em aberto (sempre as atuais)
    h += QString("<p style='margin-top:%1px; margin-bottom:2px'><b>Compras em aberto hoje</b></p>")
             .arg(cupom ? 6 : 14);
    if (e.emAberto.isEmpty()) {
        h += "<p style='margin:0'>Nenhuma compra em aberto.</p>";
    } else {
        h += QString("<table width='100%' cellspacing='0' border='%1' style='border-collapse:collapse'>"
                     "<tr><th align='left' style='%2'>Compra</th><th align='left' style='%2'>Data</th>"
                     "%3<th align='right' style='%2'>Em aberto</th></tr>")
                 .arg(cupom ? 0 : 1).arg(cell,
                      cupom ? QString() : QString("<th align='right' style='%1'>Valor</th>"
                                                  "<th align='right' style='%1'>Pago</th>").arg(cell));
        for (const VendaPrazoDTO &v : e.emAberto) {
            h += QString("<tr><td style='%1'>nº %2</td><td style='%1'>%3</td>%4"
                         "<td align='right' style='%1'>%5</td></tr>")
                     .arg(cell).arg(v.idVenda)
                     .arg(v.dataHora.toString(cupom ? "dd/MM/yy" : "dd/MM/yyyy"),
                          cupom ? QString()
                                : QString("<td align='right' style='%1'>%2</td><td align='right' style='%1'>%3</td>")
                                      .arg(cell, dinheiro(v.valorFinal), dinheiro(v.pago)),
                          dinheiro(v.saldo()));
        }
        h += "</table>";
    }
    h += QString("<p style='margin-top:%1px; font-size:%2pt'><b>Total devido: R$ %3</b></p>")
             .arg(cupom ? 6 : 12).arg(cupom ? 9 : 13).arg(dinheiro(e.totalDevido));
    h += "</body></html>";
    return h;
}
