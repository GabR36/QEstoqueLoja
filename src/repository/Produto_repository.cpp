#include "Produto_repository.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include "../services/Produto_service.h"
#include "../infra/databaseconnection_service.h"
#include "../util/dbutil.h"
#include "../util/datautil.h"

Produto_Repository::Produto_Repository(QObject *parent)
: QObject{parent}
{
    db = DatabaseConnection_service::db();
    dataAgoraUs = DataUtil::getDataAgoraUS();
}

bool Produto_Repository::codigoBarrasExiste(const QString &codigo)
{
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM produtos WHERE codigo_barras = :codigo");
    query.bindValue(":codigo", codigo);

    if (!query.exec()) {
        qDebug() << "SQL ERROR:" << query.lastError().text();
        return false;
    }

    query.next();
    return query.value(0).toInt() > 0;
}

bool Produto_Repository::inserir(const ProdutoDTO &p, QString &erroSQL, qlonglong *novoId)
{
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return false;
    }
    QString dataAgora = DataUtil::getDataAgoraUS();
    QSqlQuery query(db);
    query.prepare(
        "INSERT INTO produtos "
        "(quantidade, descricao, preco, codigo_barras, nf, un_comercial, "
        "preco_fornecedor, porcent_lucro, ncm, cest, aliquota_imposto, csosn, pis, "
        "adicionado_em, atualizado_em, imagem_path) "
        "VALUES "
        "(:quantidade, :descricao, :preco, :codigo_barras, :nf, :un_comercial, "
        ":preco_fornecedor, :porcent_lucro, :ncm, :cest, :aliquota_imposto, :csosn, :pis, "
        ":adicionadoem, :atualizadoem, :imagem_path)"
        + QString(DatabaseConnection_service::isPostgres() ? " RETURNING id" : "")
        );

    query.bindValue(":quantidade", p.quantidade);
    query.bindValue(":descricao", p.descricao);
    query.bindValue(":preco", p.preco);
    query.bindValue(":codigo_barras", p.codigoBarras);
    query.bindValue(":nf", p.nf ? 1 : 0);
    query.bindValue(":un_comercial", p.uCom);
    query.bindValue(":preco_fornecedor", p.precoFornecedor);
    query.bindValue(":porcent_lucro", p.percentLucro);
    query.bindValue(":ncm", p.ncm);
    query.bindValue(":cest", p.cest);
    query.bindValue(":aliquota_imposto", p.aliquotaIcms);
    query.bindValue(":csosn", p.csosn);
    query.bindValue(":pis", p.pis);
    query.bindValue(":adicionadoem", dataAgora);
    query.bindValue(":atualizadoem", dataAgora);
    query.bindValue(":imagem_path", p.imagemPath);


    if (!query.exec()) {
        erroSQL = query.lastError().text();
        qDebug() << "[SQL ERROR]" << erroSQL;
        qDebug() << "[SQL QUERY]" << query.lastQuery();
        return false;
    }
    if (novoId) {
        // no PostgreSQL o lastInsertId() do Qt nao traz o id do SERIAL
        if (DatabaseConnection_service::isPostgres())
            *novoId = query.next() ? query.value(0).toLongLong() : 0;
        else
            *novoId = query.lastInsertId().toLongLong();
    }
    return true;
}

// filtro de categoria da tela principal: 0 = todas, -1 = sem categoria,
// >0 = id da categoria (usa o placeholder :idcat)
static QString filtroCategoriaSql(qlonglong idCategoria)
{
    if (idCategoria == Produto_Repository::FiltroSemCategoria)
        return "id NOT IN (SELECT id_produto FROM produto_categorias)";
    if (idCategoria > 0)
        return "id IN (SELECT id_produto FROM produto_categorias WHERE id_categoria = :idcat)";
    return QString();
}

int Produto_Repository::listarProdutos(QSqlQueryModel* model, qlonglong idCategoria)
{
    if (!model) {
        qDebug() << "Model inválido em listarProdutos";
        return -1;
    }
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return -1;
    }
    const QString filtro = filtroCategoriaSql(idCategoria);
    const QString where = filtro.isEmpty() ? QString() : " WHERE " + filtro;

    QSqlQuery query(db);
    query.prepare("SELECT * FROM produtos" + where + " ORDER BY id DESC LIMIT 240");
    if (idCategoria > 0) query.bindValue(":idcat", idCategoria);
    if (!query.exec()) {
        qDebug() << "[SQL ERROR] listarProdutos:" << query.lastError().text();
        return -1;
    }
    model->setQuery(std::move(query));

    QSqlQuery count(db);
    count.prepare("SELECT COUNT(*) FROM produtos" + where);
    if (idCategoria > 0) count.bindValue(":idcat", idCategoria);
    if (!count.exec() || !count.next()) {
        qDebug() << "[SQL ERROR] contar produtos:" << count.lastError().text();
        return -1;
    }
    return count.value(0).toInt();
}

QSqlQueryModel* Produto_Repository::getProdutoPeloCodigo(const QString &codigoBarras){
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return nullptr;
    }

    auto *model = new QSqlQueryModel();
    QString sql = QString(
                      "SELECT * FROM produtos WHERE codigo_barras = '%1' ORDER BY id DESC"
                      ).arg(codigoBarras);
    model->setQuery(sql, db);

    if (model->lastError().isValid()) {
        qDebug() << "Erro SQL:" << model->lastError().text();
    }
    return model;
}


bool Produto_Repository::deletar(const QString &id, QString &erroSQL)
{
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM produto_categorias WHERE id_produto = :id");
    query.bindValue(":id", id);
    if (!query.exec()) {
        erroSQL = query.lastError().text();
        return false;
    }

    query.prepare("DELETE FROM produtos WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        erroSQL = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        erroSQL = "Produto não encontrado para exclusão.";
        return false;
    }
    return true;
}

int Produto_Repository::pesquisar(const QStringList &palavras,
                                              const QString &textoNormalizado, QSqlQueryModel* model,
                                              qlonglong idCategoria)
{
    if (!model) {
        qDebug() << "Model inválido em pesquisar";
        return -1;
    }

    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return -1;
    }

    QString where;
    QStringList conditions;

    if (palavras.size() > 1) {
        for (int i = 0; i < palavras.size(); ++i) {
            conditions << QString("descricao LIKE :p%1").arg(i);
        }
        where = conditions.join(" AND ");
    } else {
        where = "descricao LIKE :busca OR codigo_barras LIKE :busca "
                "OR id IN (SELECT pc.id_produto FROM produto_categorias pc "
                "JOIN categorias c ON c.id = pc.id_categoria "
                "WHERE UPPER(c.nome) LIKE UPPER(:busca))";
    }

    const QString filtroCat = filtroCategoriaSql(idCategoria);
    if (!filtroCat.isEmpty())
        where = "(" + where + ") AND " + filtroCat;

    auto bindFiltro = [&](QSqlQuery &q) {
        if (idCategoria > 0)
            q.bindValue(":idcat", idCategoria);
        if (palavras.size() > 1) {
            for (int i = 0; i < palavras.size(); ++i) {
                q.bindValue(QString(":p%1").arg(i), "%" + palavras[i] + "%");
            }
        } else {
            q.bindValue(":busca", "%" + textoNormalizado + "%");
        }
    };

    QSqlQuery query(db);
    query.prepare("SELECT * FROM produtos WHERE " + where + " ORDER BY id DESC");
    bindFiltro(query);

    if (!query.exec()) {
        qDebug() << "[SQL ERROR]" << query.lastError().text();
        return -1;
    }

    model->setQuery(std::move(query));

    // o model busca as linhas aos poucos (fetchMore), entao rowCount() nao
    // da o total real; conta com o mesmo filtro.
    QSqlQuery count(db);
    count.prepare("SELECT COUNT(*) FROM produtos WHERE " + where);
    bindFiltro(count);
    if (!count.exec() || !count.next()) {
        qDebug() << "[SQL ERROR] contar pesquisa:" << count.lastError().text();
        return -1;
    }
    return count.value(0).toInt();
}

bool Produto_Repository::alterar(
    const ProdutoDTO &p,
    const QString &id,
    QString &erro
    ){
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return false;
    }
    QString dataAgora = DataUtil::getDataAgoraUS();
    QSqlQuery query(db);

    query.prepare(R"(
        UPDATE produtos SET
            quantidade = :quant,
            descricao = :desc,
            preco = :preco,
            codigo_barras = :barras,
            nf = :nf,
            un_comercial = :ucom,
            preco_fornecedor = :precoforn,
            porcent_lucro = :porcentlucro,
            ncm = :ncm,
            cest = :cest,
            aliquota_imposto = :aliquotaimp,
            csosn = :csosn,
            pis = :pis,
            imagem_path = :imagem_path,
            atualizado_em = :atualizadoem
        WHERE id = :id
    )");

    query.bindValue(":id", id);
    query.bindValue(":quant", p.quantidade);
    query.bindValue(":desc", Produto_Service::normalizeText(p.descricao));
    query.bindValue(":preco", p.preco);
    query.bindValue(":barras", p.codigoBarras);
    query.bindValue(":nf", p.nf ? 1 : 0);
    query.bindValue(":ucom", p.uCom);
    query.bindValue(":precoforn", p.precoFornecedor);
    query.bindValue(":porcentlucro", p.percentLucro);
    query.bindValue(":ncm", p.ncm);
    query.bindValue(":cest", p.cest);
    query.bindValue(":aliquotaimp", p.aliquotaIcms);
    query.bindValue(":csosn", p.csosn);
    query.bindValue(":pis", p.pis);
    query.bindValue(":imagem_path", p.imagemPath);
    query.bindValue(":atualizadoem", dataAgora);


    if (!query.exec()) {
        erro = query.lastError().text();
        return false;
    }
    return true;
}


QStringList Produto_Repository::listarLocais()
{
    QStringList sugestoes;
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return sugestoes;
    }

    QSqlQuery query(db);
    if (query.exec("SELECT DISTINCT local FROM produtos WHERE local IS NOT NULL AND TRIM(local) != ''")) {
        while (query.next()) {
            sugestoes << query.value(0).toString();
        }
    } else {
        qDebug() << "Erro SQL listarLocais:" << query.lastError().text();
    }
    return sugestoes;
}

QList<CategoriaDTO> Produto_Repository::listarCategorias()
{
    QList<CategoriaDTO> categorias;
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao listarCategorias";
        return categorias;
    }

    QSqlQuery query(db);
    if (query.exec("SELECT id, nome FROM categorias ORDER BY nome")) {
        while (query.next()) {
            categorias.append({query.value(0).toLongLong(), query.value(1).toString()});
        }
    } else {
        qDebug() << "Erro SQL listarCategorias:" << query.lastError().text();
    }
    return categorias;
}

qlonglong Produto_Repository::idCategoriaPeloNome(const QString &nome)
{
    if(!DatabaseConnection_service::open()){
        return 0;
    }
    QSqlQuery query(db);
    query.prepare("SELECT id FROM categorias WHERE UPPER(nome) = UPPER(:nome)");
    query.bindValue(":nome", nome);
    if (query.exec() && query.next())
        return query.value(0).toLongLong();
    return 0;
}

bool Produto_Repository::inserirCategoria(const QString &nome, qlonglong &novoId, QString &erroSQL)
{
    if(!DatabaseConnection_service::open()){
        erroSQL = "Banco de dados não aberto.";
        return false;
    }
    const bool postgres = DatabaseConnection_service::isPostgres();
    QSqlQuery query(db);
    query.prepare(QString("INSERT INTO categorias (nome) VALUES (:nome)")
                  + (postgres ? " RETURNING id" : ""));
    query.bindValue(":nome", nome);
    if (!query.exec()) {
        erroSQL = query.lastError().text();
        return false;
    }
    novoId = postgres ? (query.next() ? query.value(0).toLongLong() : 0)
                      : query.lastInsertId().toLongLong();
    return true;
}

bool Produto_Repository::deletarCategoria(qlonglong id, QString &erroSQL)
{
    if(!DatabaseConnection_service::open()){
        erroSQL = "Banco de dados não aberto.";
        return false;
    }
    if (!db.transaction()) {
        erroSQL = db.lastError().text();
        return false;
    }
    QSqlQuery query(db);
    query.prepare("DELETE FROM produto_categorias WHERE id_categoria = :id");
    query.bindValue(":id", id);
    bool ok = query.exec();
    if (ok) {
        query.prepare("DELETE FROM categorias WHERE id = :id");
        query.bindValue(":id", id);
        ok = query.exec();
    }
    if (!ok) {
        erroSQL = query.lastError().text();
        db.rollback();
        return false;
    }
    return db.commit();
}

int Produto_Repository::contarProdutosNaCategoria(qlonglong id)
{
    if(!DatabaseConnection_service::open()){
        return -1;
    }
    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM produto_categorias WHERE id_categoria = :id");
    query.bindValue(":id", id);
    if (query.exec() && query.next())
        return query.value(0).toInt();
    return -1;
}

QList<qlonglong> Produto_Repository::categoriasDoProduto(qlonglong idProduto)
{
    QList<qlonglong> ids;
    if(!DatabaseConnection_service::open()){
        return ids;
    }
    QSqlQuery query(db);
    query.prepare("SELECT id_categoria FROM produto_categorias WHERE id_produto = :id");
    query.bindValue(":id", idProduto);
    if (query.exec()) {
        while (query.next())
            ids.append(query.value(0).toLongLong());
    } else {
        qDebug() << "Erro SQL categoriasDoProduto:" << query.lastError().text();
    }
    return ids;
}

bool Produto_Repository::definirCategoriasProduto(qlonglong idProduto,
                                                  const QList<qlonglong> &idsCategorias,
                                                  QString &erroSQL)
{
    if(!DatabaseConnection_service::open()){
        erroSQL = "Banco de dados não aberto.";
        return false;
    }
    if (!db.transaction()) {
        erroSQL = db.lastError().text();
        return false;
    }
    QSqlQuery query(db);
    query.prepare("DELETE FROM produto_categorias WHERE id_produto = :id");
    query.bindValue(":id", idProduto);
    bool ok = query.exec();

    QList<qlonglong> unicos;
    for (qlonglong idCat : idsCategorias)
        if (!unicos.contains(idCat)) unicos.append(idCat);

    for (int i = 0; ok && i < unicos.size(); ++i) {
        query.prepare("INSERT INTO produto_categorias (id_produto, id_categoria) "
                      "VALUES (:prod, :cat)");
        query.bindValue(":prod", idProduto);
        query.bindValue(":cat", unicos[i]);
        ok = query.exec();
    }
    if (!ok) {
        erroSQL = query.lastError().text();
        db.rollback();
        return false;
    }
    return db.commit();
}

bool Produto_Repository::atualizarLocal(int id, const QString &local, QString &erroSQL)
{
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao salvar resumo nota";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("UPDATE produtos SET local = :local, atualizado_em = :atualizado WHERE id = :id");
    query.bindValue(":local", local);
    query.bindValue(":atualizado", dataAgoraUs);

    query.bindValue(":id", id);

    if (!query.exec()) {
        erroSQL = query.lastError().text();
        return false;
    }
    return true;
}

bool Produto_Repository::updateAumentarQuantidadeProduto(qlonglong idprod, double quantia){
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao updateAumentarQuantidadeProduto";
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE produtos SET quantidade = quantidade + :quant, atualizado_em = :atualizadoem "
                  "WHERE id = :id");
    query.bindValue(":quant", quantia);
    query.bindValue(":atualizadoem", dataAgoraUs);

    query.bindValue(":id", idprod);

    if(!query.exec()){
        qDebug() << "Query updateAumentarQuantidadeProduto nao rodou.";
        return false;
    }else{
        return true;
    }
}

ProdutoDTO Produto_Repository::getProduto(qlonglong id){
    ProdutoDTO prod;
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao updateAumentarQuantidadeProduto";
        return prod;
    }

    QSqlQuery query(db);
    query.prepare("SELECT quantidade, descricao, preco, codigo_barras, nf, un_comercial, "
                  "preco_fornecedor, porcent_lucro, ncm, cest, aliquota_imposto, csosn, pis, local, "
                  "adicionado_em, atualizado_em, imagem_path "
                  "FROM produtos WHERE id = :id");
    query.bindValue(":id", id);
    if(!query.exec()){
        qDebug() << "Query nao rodou getProduto()";
        return prod;
    }

    while(query.next()){
        prod.aliquotaIcms = query.value("aliquota_imposto").toDouble();
        prod.cest = query.value("cest").toString();
        prod.codigoBarras = query.value("codigo_barras").toString();
        prod.csosn = query.value("csosn").toString();
        prod.descricao = query.value("descricao").toString();
        prod.ncm = query.value("ncm").toString();
        prod.nf = query.value("nf").toBool();
        prod.percentLucro = query.value("porcent_lucro").toDouble();
        prod.pis = query.value("pis").toString();
        prod.preco = query.value("preco").toDouble();
        prod.precoFornecedor = query.value("preco_fornecedor").toDouble();
        prod.quantidade = query.value("quantidade").toDouble();
        prod.uCom = query.value("un_comercial").toString();
        prod.local = query.value("local").toString();
        prod.adicionadoEm = query.value("adicionado_em").toString();
        prod.atualizadoEm = query.value("atualizado_em").toString();
        prod.imagemPath = query.value("imagem_path").toString();
        prod.id = id;
    }
    prod.categorias = categoriasDoProduto(id);
    return prod;
}

ProdutoDTO Produto_Repository::getProdutoPeloCodBarras(const QString &codigo){
    ProdutoDTO prod;
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao getProdutoPeloCodBarras";
        return prod;
    }
    QSqlQuery query(db);
    query.prepare("SELECT * FROM produtos WHERE codigo_barras = :cod");
    query.bindValue(":cod", codigo);

    if(!query.exec()){
        qDebug() << " Query não executou getProdutoPeloCodBarras";
        return prod;
    }

    while(query.next()){
        prod.id = query.value("id").toLongLong();
        prod.quantidade = query.value("quantidade").toDouble();
        prod.descricao = query.value("descricao").toString();
        prod.preco =query.value("preco").toDouble();
        prod.codigoBarras = query.value("codigo_barras").toString();
        prod.nf = query.value("nf").toBool();
        prod.uCom = query.value("un_comercial").toString();
        prod.precoFornecedor = query.value("preco_fornecedor").toDouble();
        prod.percentLucro = query.value("porcent_lucro").toDouble();
        prod.ncm = query.value("ncm").toString();
        prod.cest = query.value("cest").toString();
        prod.aliquotaIcms = query.value("aliquota_imposto").toDouble();
        prod.csosn = query.value("csosn").toString();
        prod.pis = query.value("pis").toString();
        prod.local = query.value("local").toString();
        prod.adicionadoEm = query.value("adicionado_em").toString();
        prod.atualizadoEm = query.value("atualizado_em").toString();
        prod.imagemPath = query.value("imagem_path").toString();

    }
    if (prod.id > 0)
        prod.categorias = categoriasDoProduto(prod.id);

    return prod;
}

bool Produto_Repository::updateDiminuirQuantidadeProduto(qlonglong idprod, double quantia){
    if(!DatabaseConnection_service::open()){
        qDebug() << "db nao aberto ao updateDiminuirQuantidadeProduto";
        return false;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE produtos SET quantidade = quantidade - :quant , atualizado_em = :atualizadoem "
                  "WHERE id = :id");
    query.bindValue(":quant", quantia);
    query.bindValue(":atualizadoem", DataUtil::getDataAgoraUS());

    query.bindValue(":id", idprod);

    if(!query.exec()){
        qDebug() << "Query updateAumentarQuantidadeProduto nao rodou.";
        return false;
    }else{
        return true;
    }
}

bool Produto_Repository::atualizarCamposMap(qlonglong id, const QVariantMap &campos, bool marcarNf){
    if(!DatabaseConnection_service::open()){
        qDebug() << "erro ao abrir banco atualizarCamposMap";
        return false;
    }

    QStringList sets;
    QVariantList binds;

    for(auto it = campos.constBegin(); it != campos.constEnd(); ++it){
        sets << QString("%1 = ?").arg(it.key());
        binds << it.value();
    }

    if(marcarNf)
        sets << "nf = 1";

    if(sets.isEmpty()){
        return true;
    }

    sets << "atualizado_em = ?";

    QSqlQuery query(db);
    query.prepare("UPDATE produtos SET " + sets.join(", ") + " WHERE id = ?");

    // binds dos campos
    for(const QVariant &v : binds)
        query.addBindValue(v);

    // atualizado_em
    query.addBindValue(DataUtil::getDataAgoraUS());

    // id
    query.addBindValue(id);

    if(!query.exec()){
        qDebug() << "SQL:" << query.lastQuery();
        qDebug() << "ERRO:" << query.lastError().text();
        return false;
    }
    return true;
}

QVariantMap Produto_Repository::getProdutoPorCodBarrasMap(const QString &codigo){
    if(!DatabaseConnection_service::open()){
        qDebug() << "erro ao abrir banco getProdutoPorCodBarrasMap";
        return {};
    }

    QSqlQuery query(db);
    query.prepare("SELECT * FROM produtos WHERE codigo_barras = :codigo");
    query.bindValue(":codigo", codigo);

    if(!query.exec()){
        qDebug() << "getProdutoPorCodBarrasMap: query falhou" << query.lastError().text();
        return {};
    }

    QVector<QVariantMap> registros = DBUtil::extrairResultados(query);
    return registros.isEmpty() ? QVariantMap{} : registros.first();
}

QList<ProdutoDTO> Produto_Repository::getProdutosViaIdList(QList<int> ids){
    if (ids.isEmpty())
        return {};

    if(!DatabaseConnection_service::open()){
        qDebug() << "erro ao abrir banco getProdutosViaIdList";
        return {};
    }

    QStringList placeholders;

    for (int i = 0; i < ids.size(); ++i) {
        placeholders.append(QString(":id%1").arg(i));
    }

    QString sql = QString(
                      "SELECT * FROM produtos WHERE id IN (%1)"
                      ).arg(placeholders.join(","));

    QSqlQuery query(db);
    query.prepare(sql);

    for (int i = 0; i < ids.size(); ++i) {
        query.bindValue(placeholders[i], ids[i]);
    }

    QList<ProdutoDTO> produtos;

    if (!query.exec()) {
        qDebug() << "Erro na query:" << query.lastError().text();
        return {};
    }

    if(query.exec()){
        while(query.next()){
            ProdutoDTO prod;

            prod.id = query.value("id").toLongLong();
            prod.quantidade = query.value("quantidade").toDouble();
            prod.descricao = query.value("descricao").toString();
            prod.preco =query.value("preco").toDouble();
            prod.codigoBarras = query.value("codigo_barras").toString();
            prod.nf = query.value("nf").toBool();
            prod.uCom = query.value("un_comercial").toString();
            prod.precoFornecedor = query.value("preco_fornecedor").toDouble();
            prod.percentLucro = query.value("porcent_lucro").toDouble();
            prod.ncm = query.value("ncm").toString();
            prod.cest = query.value("cest").toString();
            prod.aliquotaIcms = query.value("aliquota_imposto").toDouble();
            prod.csosn = query.value("csosn").toString();
            prod.pis = query.value("pis").toString();
            prod.local = query.value("local").toString();
            prod.adicionadoEm = query.value("adicionado_em").toString();
            prod.atualizadoEm = query.value("atualizado_em").toString();
            prod.imagemPath = query.value("imagem_path").toString();

            produtos.append(prod);

            qDebug() << "id (getProdutosViaIdList): " << prod.id;
            qDebug() << "preco: " << prod.preco;
            qDebug() << "preco fornec: " << prod.precoFornecedor;
            qDebug() << "quant: " << prod.quantidade;
        }
    }

    return produtos;
}
