#include "orcamento_service.h"
#include "rascunhovenda_service.h"
#include "config_service.h"
#include "cliente_service.h"
#include <QDateTime>
#include <QLocale>
#include <QDebug>

static QLocale ptBR()
{
    return QLocale(QLocale::Portuguese, QLocale::Brazil);
}

// valores digitados na tela ("10,50"); vazio ou invalido = 0
static double lerValor(const QString &texto)
{
    bool ok = false;
    double v = ptBR().toDouble(texto.trimmed(), &ok);
    if (!ok)
        v = texto.trimmed().toDouble(&ok); // aceita tambem "10.5"
    return ok ? v : 0.0;
}

Orcamento_service::Orcamento_service(QObject *parent)
    : QObject{parent}
{
}

double Orcamento_service::descontoEmReais(const RascunhoVendaDTO &orc)
{
    double desconto = lerValor(orc.desconto);
    if (orc.descontoPorcentagem)
        desconto = desconto / 100.0 * orc.total;
    return desconto;
}

double Orcamento_service::valorFinal(const RascunhoVendaDTO &orc)
{
    return (orc.total - descontoEmReais(orc)) * (1.0 + lerValor(orc.taxa) / 100.0);
}

double Orcamento_service::valorFinal(const QSqlRecord &linha)
{
    RascunhoVendaDTO orc;
    orc.total               = linha.value("total").toDouble();
    orc.desconto            = linha.value("desconto").toString();
    orc.taxa                = linha.value("taxa").toString();
    orc.descontoPorcentagem = linha.value("desconto_porcentagem").toInt() == 1;
    return valorFinal(orc);
}

ResumoVendasDTO Orcamento_service::calcularResumo(const QString &de, const QString &ate,
                                                  qlonglong idCliente)
{
    ResumoVendasDTO resumo;
    const QList<RascunhoVendaDTO> lista = rascunhoRepo.listarValoresOrcamentos(de, ate, idCliente);
    for (const RascunhoVendaDTO &orc : lista)
        resumo.total += valorFinal(orc);
    resumo.quantidade = lista.size();
    return resumo;
}

Orcamento_service::Resultado Orcamento_service::salvarOrcamento(qlonglong id,
                                                               const RascunhoVendaSaveDTO &dados)
{
    if (dados.produtos.isEmpty())
        return {false, OrcamentoErro::CampoVazio, "Adicione pelo menos um produto ao orçamento.", id};

    RascunhoVendaDTO orc;
    orc.id                  = id;
    orc.tipo                = 1;
    orc.idCliente           = dados.idCliente;
    orc.cpfManual           = dados.cpfManual;
    orc.dataHora            = dados.dataHora.isEmpty()
                                  ? QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")
                                  : dados.dataHora;
    orc.produtosJson        = RascunhoVenda_service::produtosParaJson(dados.produtos);
    orc.formaPagamento      = dados.formaPagamento;
    orc.desconto            = dados.desconto;
    orc.taxa                = dados.taxa;
    orc.recebido            = dados.recebido;
    orc.descontoPorcentagem = dados.descontoPorcentagem;
    orc.modeloNf            = dados.modeloNf;
    orc.emitirTodos         = dados.emitirTodos;
    orc.observacao          = dados.observacao;
    orc.atualizadoEm        = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    for (const ProdutoVendidoDTO &p : dados.produtos)
        orc.total += p.quantidade * p.precoVendido;

    if (descontoEmReais(orc) > orc.total + 0.005)
        return {false, OrcamentoErro::QuebraDeRegra, "Valor do desconto maior que o total.", id};

    if (id > 0) {
        if (rascunhoRepo.atualizarOrcamento(orc))
            return {true, OrcamentoErro::Nenhum, "Orçamento atualizado.", id};
        // nao existe mais como orcamento: salva como um novo
        orc.id = -1;
    }

    qlonglong novoId = rascunhoRepo.inserirOrcamento(orc);
    if (novoId <= 0)
        return {false, OrcamentoErro::Banco, "Erro ao salvar orçamento no banco de dados.", -1};
    return {true, OrcamentoErro::Nenhum, "Orçamento salvo.", novoId};
}

Orcamento_service::Resultado Orcamento_service::descartar(qlonglong id)
{
    if (id <= 0)
        return {true, OrcamentoErro::Nenhum, "Nada a descartar.", id};
    if (!rascunhoRepo.deletarOrcamento(id))
        return {false, OrcamentoErro::NaoEncontrado, "Orçamento não encontrado ou erro ao deletar.", id};
    return {true, OrcamentoErro::Nenhum, "Orçamento deletado.", id};
}

RascunhoVendaDTO Orcamento_service::carregar(qlonglong id)
{
    return rascunhoRepo.carregarOrcamento(id);
}

QList<ProdutoVendidoDTO> Orcamento_service::produtos(const RascunhoVendaDTO &orc)
{
    return RascunhoVenda_service::carregarProdutos(orc.produtosJson);
}

void Orcamento_service::listar(QSqlQueryModel *model, const QString &de,
                               const QString &ate, qlonglong idCliente)
{
    rascunhoRepo.listarOrcamentos(model, de, ate, idCliente);
}

QPair<QDate, QDate> Orcamento_service::getMinMaxData()
{
    return rascunhoRepo.getMinMaxDataOrcamentos();
}

QString Orcamento_service::nomeCliente(const RascunhoVendaDTO &orc)
{
    if (orc.idCliente <= 0)
        return QString();
    Cliente_service cliServ;
    return cliServ.getClienteByID(orc.idCliente).nome.trimmed();
}

QString Orcamento_service::textoWhatsapp(qlonglong id)
{
    RascunhoVendaDTO orc = rascunhoRepo.carregarOrcamento(id);
    if (orc.id <= 0)
        return QString();

    QLocale portugues = ptBR();
    auto reais = [&](double v) { return "R$ " + portugues.toString(v, 'f', 2); };

    Config_service confServ;
    ConfigDTO config = confServ.carregarTudo();

    QStringList linhas;
    // *texto* = negrito no WhatsApp
    QString titulo = QString("*Orçamento nº %1*").arg(orc.id);
    if (!config.nomeEmpresa.trimmed().isEmpty())
        titulo += " - " + config.nomeEmpresa.trimmed();
    linhas << titulo;

    QDateTime data = QDateTime::fromString(orc.dataHora, "yyyy-MM-dd HH:mm:ss");
    if (data.isValid())
        linhas << "Data: " + data.toString("dd/MM/yyyy");
    QString cliente = nomeCliente(orc);
    if (!cliente.isEmpty())
        linhas << "Cliente: " + cliente;

    linhas << "" << "*Itens:*";
    for (const ProdutoVendidoDTO &p : produtos(orc)) {
        linhas << QString("• %1x %2 — %3 = %4")
                      .arg(portugues.toString(p.quantidade), p.descricao,
                           reais(p.precoVendido), reais(p.quantidade * p.precoVendido));
    }
    linhas << "";

    double desconto = descontoEmReais(orc);
    double taxa = lerValor(orc.taxa);
    if (desconto > 0.005 || taxa > 0.005)
        linhas << "Subtotal: " + reais(orc.total);
    if (desconto > 0.005)
        linhas << "Desconto: " + reais(desconto);
    if (taxa > 0.005)
        linhas << "Taxa: " + portugues.toString(taxa) + "%";
    linhas << "*Total: " + reais(valorFinal(orc)) + "*";

    if (!orc.formaPagamento.isEmpty() && orc.formaPagamento != "Não Sei")
        linhas << "Forma de pagamento: " + orc.formaPagamento;
    if (!orc.observacao.trimmed().isEmpty())
        linhas << "" << "Obs.: " + orc.observacao.trimmed();
    if (!config.telefoneEmpresa.trimmed().isEmpty())
        linhas << "" << "Contato: " + config.telefoneEmpresa.trimmed();

    return linhas.join("\n");
}
