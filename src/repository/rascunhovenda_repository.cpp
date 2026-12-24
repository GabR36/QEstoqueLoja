#include "rascunhovenda_repository.h"
#include "../infra/databaseconnection_service.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QLocale>

// Le valores tanto no locale da interface quanto no formato decimal do banco.
static bool converterValorMonetario(const QString &texto, double &valor)
{
    const QString valorTexto = texto.trimmed();
    if (valorTexto.isEmpty()) {
        valor = 0.0;
        return true;
    }

    bool ok = false;
    valor = QLocale().toDouble(valorTexto, &ok);
    if (!ok)
        valor = QLocale(QLocale::Portuguese, QLocale::Brazil).toDouble(valorTexto, &ok);
    if (!ok)
        valor = QLocale::c().toDouble(valorTexto, &ok);
    return ok;
}

// Ao carregar valores NUMERIC, QSqlQuery pode devolve-los como "52.6".
// Formata-os no locale da interface para que sejam interpretados corretamente
// pelos campos e recalculos da tela de pagamento.
static QString valorMonetarioParaTela(const QVariant &valorBanco)
{
    const QString texto = valorBanco.toString();
    double valor = 0.0;
    if (!converterValorMonetario(texto, valor))
        return texto;
    return QLocale().toString(valor, 'f', 2);
}

// colunas lidas por lerLinha()
#define CAMPOS_RASCUNHO \
    "id, tipo, total, id_cliente, cpf_manual, data_hora, produtos_json, " \
    "forma_pagamento, desconto, taxa, recebido, desconto_porcentagem, " \
    "modelo_nf, emitir_todos, atualizado_em, observacao"

static RascunhoVendaDTO lerLinha(const QSqlQuery &query)
{
    RascunhoVendaDTO r;
    r.id                  = query.value("id").toLongLong();
    r.tipo                = query.value("tipo").toInt();
    r.total               = query.value("total").toDouble();
    r.idCliente           = query.value("id_cliente").toLongLong();
    r.cpfManual           = query.value("cpf_manual").toString();
    r.dataHora            = query.value("data_hora").toString();
    r.produtosJson        = query.value("produtos_json").toString();
    r.formaPagamento      = query.value("forma_pagamento").toString();
    r.desconto            = valorMonetarioParaTela(query.value("desconto"));
    r.taxa                = valorMonetarioParaTela(query.value("taxa"));
    r.recebido            = valorMonetarioParaTela(query.value("recebido"));
    r.descontoPorcentagem = query.value("desconto_porcentagem").toInt() == 1;
    r.modeloNf            = query.value("modelo_nf").toInt();
    r.emitirTodos         = query.value("emitir_todos").toInt() == 1;
    r.atualizadoEm        = query.value("atualizado_em").toString();
    r.observacao          = query.value("observacao").toString();
    return r;
}

static bool bindValoresMonetarios(QSqlQuery &query, const RascunhoVendaDTO &dados)
{
    double desconto = 0.0;
    double taxa = 0.0;
    double recebido = 0.0;
    if (!converterValorMonetario(dados.desconto, desconto) ||
        !converterValorMonetario(dados.taxa, taxa) ||
        !converterValorMonetario(dados.recebido, recebido)) {
        qWarning() << "Valor monetario invalido ao salvar rascunho/orcamento"
                   << dados.desconto << dados.taxa << dados.recebido;
        return false;
    }

    query.bindValue(":desconto", desconto);
    query.bindValue(":taxa", taxa);
    query.bindValue(":recebido", recebido);
    return true;
}

// campos gravados de um orcamento (os mesmos do rascunho)
static bool bindOrcamento(QSqlQuery &query, const RascunhoVendaDTO &o)
{
    query.bindValue(":idCliente", o.idCliente);
    query.bindValue(":cpf", o.cpfManual);
    query.bindValue(":dataHora", o.dataHora);
    query.bindValue(":json", o.produtosJson.isEmpty() ? "[]" : o.produtosJson);
    query.bindValue(":formaPag", o.formaPagamento);
    if (!bindValoresMonetarios(query, o))
        return false;
    query.bindValue(":descontoPorcentagem", o.descontoPorcentagem ? 1 : 0);
    query.bindValue(":modeloNf", o.modeloNf);
    query.bindValue(":emitirTodos", o.emitirTodos ? 1 : 0);
    query.bindValue(":atualizadoEm", o.atualizadoEm);
    query.bindValue(":observacao", o.observacao);
    query.bindValue(":total", o.total);
    return true;
}

RascunhoVenda_repository::RascunhoVenda_repository(QObject *parent)
    : QObject{parent}
{
    db = DatabaseConnection_service::db();
}

bool RascunhoVenda_repository::salvar(const RascunhoVendaDTO &rascunho)
{
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (salvarRascunho)";
        return false;
    }

    // o rascunho da venda em andamento e a unica linha com tipo = 0;
    // orcamentos (tipo = 1) ficam na mesma tabela e nao podem ser tocados.
    // Primeiro tenta atualizar o rascunho existente; se nao houver, insere.
    // O id e sempre gerado pelo banco.
    auto bindCampos = [&](QSqlQuery &query) {
        query.bindValue(":idCliente", rascunho.idCliente);
        query.bindValue(":cpf", rascunho.cpfManual);
        query.bindValue(":dataHora", rascunho.dataHora);
        query.bindValue(":json", rascunho.produtosJson);
        query.bindValue(":formaPag", rascunho.formaPagamento);
        if (!bindValoresMonetarios(query, rascunho))
            return false;
        query.bindValue(":descontoPorcentagem", rascunho.descontoPorcentagem ? 1 : 0);
        query.bindValue(":modeloNf", rascunho.modeloNf);
        query.bindValue(":emitirTodos", rascunho.emitirTodos ? 1 : 0);
        query.bindValue(":atualizadoEm", rascunho.atualizadoEm);
        query.bindValue(":observacao", rascunho.observacao);
        query.bindValue(":total", rascunho.total);
        return true;
    };

    QSqlQuery update(db);
    if (!update.prepare(
            "UPDATE rascunho_venda SET "
            "id_cliente = :idCliente, cpf_manual = :cpf, data_hora = :dataHora, "
            "produtos_json = :json, forma_pagamento = :formaPag, desconto = :desconto, "
            "taxa = :taxa, recebido = :recebido, desconto_porcentagem = :descontoPorcentagem, "
            "modelo_nf = :modeloNf, emitir_todos = :emitirTodos, "
            "atualizado_em = :atualizadoEm, observacao = :observacao, total = :total "
            "WHERE tipo = 0")) {
        qDebug() << "Erro prepare atualizar rascunho:" << update.lastError().text();
        return false;
    }
    if (!bindCampos(update))
        return false;
    if (!update.exec()) {
        qDebug() << "Erro ao atualizar rascunho:" << update.lastError().text();
        return false;
    }
    if (update.numRowsAffected() > 0)
        return true;

    QSqlQuery insert(db);
    if (!insert.prepare(
            "INSERT INTO rascunho_venda "
            "(tipo, id_cliente, cpf_manual, data_hora, produtos_json, "
            "forma_pagamento, desconto, taxa, recebido, desconto_porcentagem, "
            "modelo_nf, emitir_todos, atualizado_em, observacao, total) "
            "VALUES "
            "(0, :idCliente, :cpf, :dataHora, :json, "
            ":formaPag, :desconto, :taxa, :recebido, "
            ":descontoPorcentagem, :modeloNf, :emitirTodos, "
            ":atualizadoEm, :observacao, :total)")) {
        qDebug() << "Erro prepare inserir rascunho:" << insert.lastError().text();
        return false;
    }
    if (!bindCampos(insert))
        return false;
    if (!insert.exec()) {
        qDebug() << "Erro ao inserir rascunho:" << insert.lastError().text();
        return false;
    }

    return true;
}

bool RascunhoVenda_repository::descartar()
{
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (descartarRascunho)";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM rascunho_venda WHERE tipo = 0");

    if (!query.exec()) {
        qDebug() << "Erro ao descartar rascunho:" << query.lastError().text();
        return false;
    }

    return true;
}

RascunhoVendaDTO RascunhoVenda_repository::carregar()
{
    RascunhoVendaDTO rascunho;

    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (carregarRascunho)";
        return rascunho;
    }

    QSqlQuery query(db);
    query.prepare(
        "SELECT " CAMPOS_RASCUNHO " FROM rascunho_venda WHERE tipo = 0"
    );

    if (!query.exec()) {
        qDebug() << "Erro ao carregar rascunho:" << query.lastError().text();
        return rascunho;
    }

    if (query.next())
        rascunho = lerLinha(query);

    return rascunho;
}

bool RascunhoVenda_repository::existe()
{
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (existeRascunho)";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM rascunho_venda WHERE tipo = 0");

    if (!query.exec() || !query.next()) {
        return false;
    }

    bool result = query.value(0).toInt() > 0;
    return result;
}

// ===================================================================== orcamentos

qlonglong RascunhoVenda_repository::inserirOrcamento(const RascunhoVendaDTO &orc)
{
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (inserirOrcamento)";
        return -1;
    }

    const bool postgres = DatabaseConnection_service::isPostgres();
    QString sql =
        "INSERT INTO rascunho_venda "
        "(tipo, id_cliente, cpf_manual, data_hora, produtos_json, "
        "forma_pagamento, desconto, taxa, recebido, desconto_porcentagem, "
        "modelo_nf, emitir_todos, atualizado_em, observacao, total) "
        "VALUES "
        "(1, :idCliente, :cpf, :dataHora, :json, "
        ":formaPag, :desconto, :taxa, :recebido, "
        ":descontoPorcentagem, :modeloNf, :emitirTodos, "
        ":atualizadoEm, :observacao, :total)";
    // no PostgreSQL o lastInsertId() do Qt nao traz o id do SERIAL
    if (postgres)
        sql += " RETURNING id";

    QSqlQuery query(db);
    if (!query.prepare(sql)) {
        qDebug() << "Erro prepare inserirOrcamento:" << query.lastError().text();
        return -1;
    }
    if (!bindOrcamento(query, orc))
        return -1;
    if (!query.exec()) {
        qDebug() << "Erro ao inserir orcamento:" << query.lastError().text();
        return -1;
    }

    QVariant id;
    if (postgres) {
        if (query.next())
            id = query.value(0);
    } else {
        id = query.lastInsertId();
    }
    return id.isValid() ? id.toLongLong() : -1;
}

bool RascunhoVenda_repository::atualizarOrcamento(const RascunhoVendaDTO &orc)
{
    if (orc.id <= 0)
        return false;
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (atualizarOrcamento)";
        return false;
    }

    QSqlQuery query(db);
    if (!query.prepare(
            "UPDATE rascunho_venda SET "
            "id_cliente = :idCliente, cpf_manual = :cpf, data_hora = :dataHora, "
            "produtos_json = :json, forma_pagamento = :formaPag, desconto = :desconto, "
            "taxa = :taxa, recebido = :recebido, desconto_porcentagem = :descontoPorcentagem, "
            "modelo_nf = :modeloNf, emitir_todos = :emitirTodos, "
            "atualizado_em = :atualizadoEm, observacao = :observacao, total = :total "
            "WHERE id = :id AND tipo = 1")) {
        qDebug() << "Erro prepare atualizarOrcamento:" << query.lastError().text();
        return false;
    }
    if (!bindOrcamento(query, orc))
        return false;
    query.bindValue(":id", orc.id);
    if (!query.exec()) {
        qDebug() << "Erro ao atualizar orcamento:" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool RascunhoVenda_repository::deletarOrcamento(qlonglong id)
{
    if (id <= 0)
        return false;
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (deletarOrcamento)";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM rascunho_venda WHERE id = :id AND tipo = 1");
    query.bindValue(":id", id);
    if (!query.exec()) {
        qDebug() << "Erro ao deletar orcamento:" << query.lastError().text();
        return false;
    }
    return query.numRowsAffected() > 0;
}

RascunhoVendaDTO RascunhoVenda_repository::carregarOrcamento(qlonglong id)
{
    RascunhoVendaDTO orc;
    if (id <= 0)
        return orc;
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (carregarOrcamento)";
        return orc;
    }

    QSqlQuery query(db);
    query.prepare("SELECT " CAMPOS_RASCUNHO " FROM rascunho_venda WHERE id = :id AND tipo = 1");
    query.bindValue(":id", id);
    if (!query.exec()) {
        qDebug() << "Erro ao carregar orcamento:" << query.lastError().text();
        return orc;
    }
    if (query.next())
        orc = lerLinha(query);
    return orc;
}

void RascunhoVenda_repository::listarOrcamentos(QSqlQueryModel *model, const QString &de,
                                                const QString &ate, qlonglong idCliente)
{
    if (!model) {
        qDebug() << "Model inválido em listarOrcamentos";
        return;
    }
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (listarOrcamentos)";
        return;
    }

    // as 5 primeiras colunas seguem a ordem da listagem de vendas
    QString sql =
        "SELECT r.id, r.total, r.forma_pagamento, r.data_hora, "
        "COALESCE(c.nome, '') AS cliente, r.desconto, r.taxa, r.observacao, r.id_cliente, "
        "r.desconto_porcentagem "
        "FROM rascunho_venda r "
        "LEFT JOIN clientes c ON c.id = r.id_cliente "
        "WHERE r.tipo = 1 AND r.data_hora BETWEEN :de AND :ate ";
    if (idCliente > 0)
        sql += "AND r.id_cliente = :idCliente ";
    sql += "ORDER BY r.id DESC LIMIT 240";

    QSqlQuery query(db);
    if (!query.prepare(sql)) {
        qDebug() << "Erro prepare listarOrcamentos:" << query.lastError().text();
        return;
    }
    query.bindValue(":de", de);
    query.bindValue(":ate", ate);
    if (idCliente > 0)
        query.bindValue(":idCliente", idCliente);

    if (!query.exec()) {
        qDebug() << "Erro SQL listarOrcamentos:" << query.lastError().text();
        return;
    }
    model->setQuery(std::move(query));
}

QPair<QDate, QDate> RascunhoVenda_repository::getMinMaxDataOrcamentos()
{
    QPair<QDate, QDate> range;
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (getMinMaxDataOrcamentos)";
        return range;
    }

    QSqlQuery query(db);
    query.prepare("SELECT MIN(data_hora), MAX(data_hora) FROM rascunho_venda WHERE tipo = 1");
    if (query.exec() && query.next()) {
        range.first  = QDate::fromString(query.value(0).toString().left(10), "yyyy-MM-dd");
        range.second = QDate::fromString(query.value(1).toString().left(10), "yyyy-MM-dd");
    }
    return range;
}

QList<RascunhoVendaDTO> RascunhoVenda_repository::listarValoresOrcamentos(const QString &de,
                                                                          const QString &ate,
                                                                          qlonglong idCliente)
{
    QList<RascunhoVendaDTO> lista;
    if (!DatabaseConnection_service::open()) {
        qDebug() << "Erro ao abrir banco (listarValoresOrcamentos)";
        return lista;
    }

    QString sql = "SELECT id, total, desconto, taxa, desconto_porcentagem FROM rascunho_venda "
                  "WHERE tipo = 1 AND data_hora BETWEEN :de AND :ate ";
    if (idCliente > 0)
        sql += "AND id_cliente = :idCliente";

    QSqlQuery query(db);
    query.prepare(sql);
    query.bindValue(":de", de);
    query.bindValue(":ate", ate);
    if (idCliente > 0)
        query.bindValue(":idCliente", idCliente);
    if (!query.exec()) {
        qDebug() << "Erro SQL listarValoresOrcamentos:" << query.lastError().text();
        return lista;
    }
    while (query.next()) {
        RascunhoVendaDTO r;
        r.id                  = query.value("id").toLongLong();
        r.tipo                = 1;
        r.total               = query.value("total").toDouble();
        r.desconto            = query.value("desconto").toString();
        r.taxa                = query.value("taxa").toString();
        r.descontoPorcentagem = query.value("desconto_porcentagem").toInt() == 1;
        lista.append(r);
    }
    return lista;
}
