#include <QtTest>
#include "test_produto_service.h"
#include "services/Produto_service.h"
#include "services/relatorios_service.h"
#include "../db/test_db_factory.h"
#include <QLocale>
#include <QSqlQuery>
#include "infra/databaseconnection_service.h"
#include <QVariant>

void TestProdutoService::inserir_produto_ok()
{
    Produto_Service service;


    ProdutoDTO p;
    p.quantidade = 10.00;
    p.descricao = "Produto Teste";
    p.preco = 5.50;
    p.codigoBarras = "7898765430018";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 4.00;
    p.percentLucro = 20.00;
    p.ncm = "00000000";
    p.cest = "";
    p.aliquotaIcms = 32.50;
    p.csosn = "102";
    p.pis = "49";

    auto r = service.inserir(p);

    QVERIFY(r.ok == true);
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste produtos";
    }
    QSqlQuery query(db);
    query.exec("SELECT * FROM produtos ORDER BY id DESC");
    QString desc, codbarras, nf, ucom, ncm, cest, csosn, pis, adicionadoEm, atualizadoEm;
    double preco, precoforn, quant, aliquota, percentlucro;

    while(query.next()){
        quant = query.value("quantidade").toDouble();
        desc = query.value("descricao").toString();
        preco = query.value("preco").toDouble();
        codbarras = query.value("codigo_barras").toString();
        nf = query.value("nf").toString();
        ucom = query.value("un_comercial").toString();
        precoforn = query.value("preco_fornecedor").toDouble();
        percentlucro = query.value("porcent_lucro").toFloat();
        ncm = query.value("ncm").toString();
        cest = query.value("cest").toString();
        aliquota = query.value("aliquota_imposto").toFloat();
        csosn = query.value("csosn").toString();
        pis = query.value("pis").toString();
        adicionadoEm = query.value("adicionado_em").toString();
        atualizadoEm = query.value("atualizado_em").toString();
    }
    db.close();
    QCOMPARE(quant, 10);
    QCOMPARE(desc, "Produto Teste");
    QCOMPARE(preco, 5.5);
    QCOMPARE(codbarras, "7898765430018");
    QCOMPARE(nf, "0");
    QCOMPARE(ucom, "UN");
    QCOMPARE(precoforn, 4);
    QCOMPARE(percentlucro, 20);
    QCOMPARE(ncm, "00000000");
    QCOMPARE(cest, "");
    QCOMPARE(aliquota, 32.5);
    QCOMPARE(csosn, "102");
    QCOMPARE(pis, "49");
    QVERIFY(!adicionadoEm.isEmpty());
    QVERIFY(!atualizadoEm.isEmpty());

}

void TestProdutoService::inserir_produto_precoforn_vazio()
{
    Produto_Service service;


    ProdutoDTO p;
    p.quantidade = 10.00;
    p.descricao = "Produto Teste";
    p.preco = 5.50;
    p.codigoBarras = "7898765430018";
    p.nf = 0;
    p.uCom = "UN";

    // campo vazio
    p.precoFornecedor = 0;

    p.percentLucro = 20.00;
    p.ncm = "00000000";
    p.cest = "";
    p.aliquotaIcms = 32.50;
    p.csosn = "102";
    p.pis = "49";


    auto r = service.inserir(p);

    QVERIFY(r.ok);


    QVERIFY(DatabaseConnection_service::open());


    QSqlQuery query(db);

    QVERIFY(query.exec(
        "SELECT * FROM produtos ORDER BY id DESC LIMIT 1"
        ));


    QVERIFY(query.next());


    QCOMPARE(query.value("quantidade").toDouble(), 10.0);
    QCOMPARE(query.value("descricao").toString(), "Produto Teste");
    QCOMPARE(query.value("preco").toDouble(), 5.5);
    QCOMPARE(query.value("codigo_barras").toString(), "7898765430018");
    QCOMPARE(query.value("nf").toInt(), 0);
    QCOMPARE(query.value("un_comercial").toString(), "UN");


    // aqui é o teste importante
    QCOMPARE(query.value("preco_fornecedor").toDouble(), 0.0);


    QCOMPARE(query.value("porcent_lucro").toDouble(), 20.0);
    QCOMPARE(query.value("ncm").toString(), "00000000");
    QCOMPARE(query.value("cest").toString(), "");
    QCOMPARE(query.value("aliquota_imposto").toDouble(), 32.5);
    QCOMPARE(query.value("csosn").toString(), "102");
    QCOMPARE(query.value("pis").toString(), "49");


    QVERIFY(!query.value("adicionado_em").toString().isEmpty());
    QVERIFY(!query.value("atualizado_em").toString().isEmpty());


    db.close();
}

void TestProdutoService::init()
{
    db = DatabaseConnection_service::db();
}



void TestProdutoService::inserir_produto_errado()
{
    Produto_Service service;

    ProdutoDTO p;
    p.quantidade = 0;
    p.descricao = "";
    p.preco = -5.50;
    p.codigoBarras = "";
    p.nf = 0;
    p.uCom = "UN";
    p.precoFornecedor = -4.00;
    p.percentLucro = -20.00;
    p.ncm = "12313";
    p.cest = "";
    p.aliquotaIcms = -2.9;
    p.csosn = "102";
    p.pis = "49";

    auto r = service.inserir(p);

    QVERIFY(!r.ok);

    QSqlQuery query(db);
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste produtos";
    }
    QVERIFY(query.exec("SELECT COUNT(*) FROM produtos"));
    QVERIFY(query.next());

    int count = query.value(0).toInt();
    db.close();

    QCOMPARE(count, 0);
}


void TestProdutoService::erro_codigo_barras_existente()
{
    Produto_Service service;

    ProdutoDTO p;
    p.quantidade = 1;
    p.descricao = "Produto 1";
    p.preco = 10;
    p.codigoBarras = "ABC";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 5;
    p.percentLucro = 10;
    p.ncm = "";
    p.cest = "";
    p.aliquotaIcms = 18;
    p.csosn = "102";
    p.pis = "1";

    service.inserir(p);
    auto r2 = service.inserir(p);

    QVERIFY(!r2.ok);
    QCOMPARE(r2.erro, ProdutoErro::CodigoBarrasExistente);
}

void TestProdutoService::erro_preco_invalido()
{
    Produto_Service service;

    ProdutoDTO p;
    p.quantidade = 1;
    p.descricao = "Produto";
    p.preco = -2.909090;
    p.codigoBarras = "111";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 5;
    p.percentLucro = 10;
    p.ncm = "";
    p.cest = "";
    p.aliquotaIcms = 18;
    p.csosn = "102";
    p.pis = "1";

    auto r = service.inserir(p);

    QVERIFY(!r.ok);
    QCOMPARE(r.erro, ProdutoErro::PrecoInvalido);
}

void TestProdutoService::erro_quantidade_invalida()
{
    Produto_Service service;

    ProdutoDTO p;
    p.quantidade = -1;
    p.descricao = "Produto";
    p.preco = 10;
    p.codigoBarras = "222";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 5;
    p.percentLucro = 10;
    p.ncm = "";
    p.cest = "";
    p.aliquotaIcms = 18;
    p.csosn = "102";
    p.pis = "1";

    auto r = service.inserir(p);

    QVERIFY(!r.ok);
    QCOMPARE(r.erro, ProdutoErro::QuantidadeInvalida);
}

void TestProdutoService::erro_ncm_nf()
{
    Produto_Service service;

    ProdutoDTO p;
    p.quantidade = 1;
    p.descricao = "Produto";
    p.preco = 10;
    p.codigoBarras = "333";
    p.nf = true;
    p.uCom = "UN";
    p.precoFornecedor = 5;
    p.percentLucro = 10;
    p.ncm = ""; // inválido para NF
    p.cest = "";
    p.aliquotaIcms = 18;
    p.csosn = "102";
    p.pis = "1";

    auto r = service.inserir(p);

    QVERIFY(!r.ok);
    QCOMPARE(r.erro, ProdutoErro::NcmInvalido);
}

void TestProdutoService::deletar_produto_ok()
{
    Produto_Service service;

    // inserir produto
    ProdutoDTO p;
    p.quantidade = 5;
    p.descricao = "Produto Delete";
    p.preco = 10;
    p.codigoBarras = "DEL123";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 6;
    p.percentLucro = 20;
    p.ncm = "";
    p.cest = "";
    p.aliquotaIcms = 18;
    p.csosn = "102";
    p.pis = "1";

    auto r = service.inserir(p);
    QVERIFY(r.ok);


    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste produtos";
    }
    // pegar id
    QSqlQuery q(db);
    QVERIFY(q.exec("SELECT id FROM produtos WHERE codigo_barras = 'DEL123'"));
    QVERIFY(q.next());
    QString id = q.value(0).toString();

    // deletar
    auto rd = service.deletar(id);
    QVERIFY(rd.ok);

    // validar no banco
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste produtos";
    }
    QSqlQuery q2(db);
    QVERIFY(q2.exec("SELECT COUNT(*) FROM produtos WHERE id = " + id));
    QVERIFY(q2.next());

    int count = q2.value(0).toInt();
    QCOMPARE(count, 0);
}

void TestProdutoService::deletar_produto_inexistente()
{
    // db = TestDbFactory::create();
    Produto_Service service;

    auto r = service.deletar("999999"); // id inexistente
    QVERIFY(!r.ok);
    QCOMPARE(r.erro, ProdutoErro::ErroBanco);
}


void TestProdutoService::alterar_produto_ok()
{
    Produto_Service service;

    // inserir produto original
    ProdutoDTO p;
    p.quantidade = 10;
    p.descricao = "Produto Original";
    p.preco = 10;
    p.codigoBarras = "ALT001";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 5;
    p.percentLucro = 10;
    p.ncm = "";
    p.cest = "";
    p.aliquotaIcms = 18;
    p.csosn = "102";
    p.pis = "1";

    QVERIFY(service.inserir(p).ok);
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste produtos";
    }
    // pegar id
    QSqlQuery q(db);
    QVERIFY(q.exec("SELECT id FROM produtos WHERE codigo_barras = 'ALT001'"));
    QVERIFY(q.next());
    QString id = q.value(0).toString();

    // novo produto (alterado)
    ProdutoDTO novo;
    novo.quantidade = 20;
    novo.descricao = "Produto Alterado";
    novo.preco = 25;
    novo.codigoBarras = "ALT001"; // mesmo código
    novo.nf = false;
    novo.uCom = "CX";
    novo.precoFornecedor = 15;
    novo.percentLucro = 30;
    novo.ncm = "";
    novo.cest = "";
    novo.aliquotaIcms = 12;
    novo.csosn = "500";
    novo.pis = "2";

    auto r = service.alterarVerificarCodigoBarras(novo, "ALT001", id);
    QVERIFY(r.ok);
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste produtos";
    }
    // validar banco
    QSqlQuery q2(db);
    QVERIFY(q2.exec("SELECT * FROM produtos WHERE id = " + id));
    QVERIFY(q2.next());

    QCOMPARE(q2.value("descricao").toString(), QString("PRODUTO ALTERADO"));
    QCOMPARE(q2.value("quantidade").toDouble(), 20.0);
    QCOMPARE(q2.value("preco").toDouble(), 25.0);
    QCOMPARE(q2.value("un_comercial").toString(), QString("CX"));
    QCOMPARE(q2.value("preco_fornecedor").toDouble(), 15.0);
    QCOMPARE(q2.value("porcent_lucro").toDouble(), 30.0);
    QCOMPARE(q2.value("aliquota_imposto").toDouble(), 12.0);
    QCOMPARE(q2.value("csosn").toString(), QString("500"));
}

void TestProdutoService::cleanup()
{
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste produtos";
    }
    QSqlQuery q(db);
    q.exec("DELETE FROM produtos");
    q.exec("DELETE FROM produto_categorias");
    q.exec("DELETE FROM categorias");
}

// confirma que esta atualizando campo de produto existente em mergeprodutos
void TestProdutoService::atualizar_campos_map_ok()
{
    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste atualizar_campos_map_ok";
    }
    Produto_Service service;

    // inserir produto base
    ProdutoDTO p;
    p.quantidade = 10;
    p.descricao = "Produto";
    p.preco = 10;
    p.codigoBarras = "MAP001";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 5;
    p.percentLucro = 10;
    p.ncm = "12345678";
    p.aliquotaIcms = 18;
    p.csosn = "102";
    p.pis = "1";

    QVERIFY(service.inserir(p).ok);
    DatabaseConnection_service::open();

    QSqlQuery q(db);
    QVERIFY(q.exec("SELECT id FROM produtos WHERE codigo_barras = 'MAP001'"));
    QVERIFY(q.next());
    qlonglong id = q.value(0).toLongLong();

    QVariantMap campos;
    campos["preco"] = 20.0;
    campos["porcent_lucro"] = 50.0;

    auto r = service.atualizarCamposMap(id, campos, false);
    QVERIFY(r.ok);

    QSqlQuery q2(db);
    DatabaseConnection_service::open();
    QVERIFY(q2.exec("SELECT preco, porcent_lucro FROM produtos WHERE id = " + QString::number(id)));
    QVERIFY(q2.next());

    QCOMPARE(q2.value(0).toDouble(), 20.0);
    QCOMPARE(q2.value(1).toDouble(), 50.0);
}

// confirma que ncm nao quebra em mergeprodutos
void TestProdutoService::atualizar_sem_ncm_nao_quebra()
{
    Produto_Service service;

    ProdutoDTO p;
    p.descricao = "Produto";
    p.preco = 10;
    p.codigoBarras = "MAP002";
    p.percentLucro = 10;
    p.codigoBarras = "123";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 5;
    p.percentLucro = 10;
    p.ncm = "12345678";
    p.aliquotaIcms = 18;
    p.csosn = "102";
    p.pis = "1";
    DatabaseConnection_service::open();
    auto result = service.inserir(p);
    qDebug() << "RESULTADO: " << result.msg;

    QVERIFY(result.ok);

    DatabaseConnection_service::open();
    QSqlQuery q(db);
    q.exec("SELECT id FROM produtos WHERE codigo_barras = 'MAP002'");
    q.next();
    qlonglong id = q.value(0).toLongLong();

    QVariantMap campos;
    campos["preco"] = 30.0;

    auto r = service.atualizarCamposMap(id, campos, false);
    QVERIFY(r.ok);
}

void TestProdutoService::categoria_inserir_alterar_listar()
{
    Produto_Service service;

    // criar categorias (nome repetido, mesmo com maiusculas, e recusado)
    qlonglong idBebidas = 0, idLimpeza = 0, idPromo = 0;
    QVERIFY(service.criarCategoria("  Bebidas  ", &idBebidas).ok);
    QVERIFY(service.criarCategoria("Limpeza", &idLimpeza).ok);
    QVERIFY(service.criarCategoria("Promoção", &idPromo).ok);
    QVERIFY(idBebidas > 0 && idLimpeza > 0 && idPromo > 0);
    QCOMPARE(service.criarCategoria("bébidas").erro, ProdutoErro::CategoriaExistente);
    QCOMPARE(service.criarCategoria("   ").erro, ProdutoErro::CampoVazio);

    QStringList nomes;
    for (const CategoriaDTO &c : service.listarCategorias()) nomes << c.nome;
    QVERIFY(nomes.contains("BEBIDAS"));
    QVERIFY(nomes.contains("LIMPEZA"));

    // produto com duas categorias
    ProdutoDTO p;
    p.quantidade = 1;
    p.descricao = "Produto Categoria";
    p.preco = 10;
    p.codigoBarras = "CAT001";
    p.nf = false;
    p.uCom = "UN";
    p.precoFornecedor = 5;
    p.percentLucro = 10;
    p.ncm = "";
    p.cest = "";
    p.aliquotaIcms = 0;
    p.csosn = "102";
    p.pis = "1";
    p.categorias = {idBebidas, idPromo};

    qlonglong idProduto = 0;
    QVERIFY(service.inserir(p, &idProduto).ok);
    QVERIFY(idProduto > 0);

    QList<qlonglong> cats = service.getProduto(idProduto).categorias;
    std::sort(cats.begin(), cats.end());
    QList<qlonglong> esperado = {idBebidas, idPromo};
    std::sort(esperado.begin(), esperado.end());
    QCOMPARE(cats, esperado);
    QCOMPARE(service.getProdutoPeloCodBarras("CAT001").categorias.size(), 2);

    // a pesquisa simples encontra pela categoria
    QSqlQueryModel model;
    QVERIFY(service.pesquisar("Promoção", &model) >= 1);

    // trocar as categorias
    QVERIFY(service.definirCategoriasProduto(idProduto, {idLimpeza, idLimpeza}).ok);
    QCOMPARE(service.categoriasDoProduto(idProduto), QList<qlonglong>{idLimpeza});
    QCOMPARE(service.contarProdutosNaCategoria(idLimpeza), 1);

    // excluir categoria remove a ligacao com o produto
    QVERIFY(service.deletarCategoria(idLimpeza).ok);
    QVERIFY(service.categoriasDoProduto(idProduto).isEmpty());

    // excluir produto remove as ligacoes
    QVERIFY(service.definirCategoriasProduto(idProduto, {idBebidas}).ok);
    QVERIFY(service.deletar(QString::number(idProduto)).ok);
    QCOMPARE(service.contarProdutosNaCategoria(idBebidas), 0);
}

// relatorio de categorias: mais/menos vendidas e mais/menos lucrativas
void TestProdutoService::relatorio_categorias_periodo()
{
    Produto_Service service;
    qlonglong bebidas = 0, limpeza = 0, vazia = 0;
    QVERIFY(service.criarCategoria("Bebidas", &bebidas).ok);
    QVERIFY(service.criarCategoria("Limpeza", &limpeza).ok);
    QVERIFY(service.criarCategoria("Vazia", &vazia).ok);

    auto novoProduto = [&](const QString &cod, QList<qlonglong> cats) {
        ProdutoDTO p;
        p.quantidade = 100; p.descricao = "PROD " + cod; p.preco = 10;
        p.codigoBarras = cod; p.uCom = "UN"; p.csosn = "102"; p.pis = "1";
        p.precoFornecedor = 6; p.percentLucro = 40;
        p.nf = false; p.ncm = ""; p.cest = ""; p.aliquotaIcms = 0;
        p.categorias = cats;
        qlonglong id = 0;
        auto r = service.inserir(p, &id);
        if (!r.ok) qDebug() << "inserir falhou:" << r.msg;
        return id;
    };
    // refri esta em BEBIDAS e LIMPEZA (conta nas duas)
    qlonglong refri  = novoProduto("REL1", {bebidas, limpeza});
    qlonglong agua   = novoProduto("REL2", {bebidas});
    qlonglong avulso = novoProduto("REL3", {});
    QVERIFY(refri > 0 && agua > 0 && avulso > 0);

    if(!DatabaseConnection_service::open()){
        qDebug() << "banco nao aberto teste relatorio categorias";
    }
    QSqlQuery q(db);
    // venda 1 (no periodo): 5 refri a 10 + 1 agua a 10, lucro 12 -> rateio 10 / 2
    QVERIFY(q.exec("INSERT INTO vendas2 (id, cliente, data_hora, total, lucro) "
                   "VALUES (9001, 'T', '2026-03-10 10:00:00', 60, 12)"));
    QVERIFY(q.exec(QString("INSERT INTO produtos_vendidos (id_produto, id_venda, quantidade, preco_vendido) "
                           "VALUES (%1, 9001, 5, 10)").arg(refri)));
    QVERIFY(q.exec(QString("INSERT INTO produtos_vendidos (id_produto, id_venda, quantidade, preco_vendido) "
                           "VALUES (%1, 9001, 1, 10)").arg(agua)));
    // venda 2 (no periodo): 2 avulso, lucro -4 (prejuizo)
    QVERIFY(q.exec("INSERT INTO vendas2 (id, cliente, data_hora, total, lucro) "
                   "VALUES (9002, 'T', '2026-03-11 10:00:00', 20, -4)"));
    QVERIFY(q.exec(QString("INSERT INTO produtos_vendidos (id_produto, id_venda, quantidade, preco_vendido) "
                           "VALUES (%1, 9002, 2, 10)").arg(avulso)));
    // venda 3 (fora do periodo): nao conta
    QVERIFY(q.exec("INSERT INTO vendas2 (id, cliente, data_hora, total, lucro) "
                   "VALUES (9003, 'T', '2025-01-01 10:00:00', 100, 50)"));
    QVERIFY(q.exec(QString("INSERT INTO produtos_vendidos (id_produto, id_venda, quantidade, preco_vendido) "
                           "VALUES (%1, 9003, 10, 10)").arg(agua)));

    Relatorios_service rel;
    const QDate de(2026, 3, 1), ate(2026, 3, 31);
    using O = Relatorios_service::OrdemCategoria;

    auto mais = rel.buscarCategoriasPeriodo(de, ate, O::MaisVendidas);
    QStringList nomes;
    for (const auto &c : mais) nomes << c.nome;
    QCOMPARE(nomes, (QStringList{"BEBIDAS", "LIMPEZA", "(SEM CATEGORIA)", "VAZIA"}));
    QCOMPARE(mais[0].quantidade, 6.0);
    QCOMPARE(mais[0].valor, 60.0);
    QCOMPARE(mais[0].lucro, 12.0);
    QCOMPARE(mais[1].quantidade, 5.0);
    QCOMPARE(mais[1].lucro, 10.0);
    QCOMPARE(mais[3].quantidade, 0.0);

    auto menos = rel.buscarCategoriasPeriodo(de, ate, O::MenosVendidas);
    QCOMPARE(menos.first().nome, QString("VAZIA"));

    auto maisLucro = rel.buscarCategoriasPeriodo(de, ate, O::MaisLucrativas);
    QCOMPARE(maisLucro.first().nome, QString("BEBIDAS"));

    auto menosLucro = rel.buscarCategoriasPeriodo(de, ate, O::MenosLucrativas);
    QCOMPARE(menosLucro.first().nome, QString("(SEM CATEGORIA)"));
    QCOMPARE(menosLucro.first().lucro, -4.0);

    q.exec("DELETE FROM produtos_vendidos WHERE id_venda IN (9001, 9002, 9003)");
    q.exec("DELETE FROM vendas2 WHERE id IN (9001, 9002, 9003)");
}

// filtro por categoria da tela principal (listagem e pesquisa)
void TestProdutoService::filtro_categoria_listar_pesquisar()
{
    Produto_Service service;
    qlonglong bebidas = 0, limpeza = 0;
    QVERIFY(service.criarCategoria("Bebidas", &bebidas).ok);
    QVERIFY(service.criarCategoria("Limpeza", &limpeza).ok);

    auto novo = [&](const QString &cod, const QString &desc, QList<qlonglong> cats) {
        ProdutoDTO p;
        p.quantidade = 1; p.descricao = desc; p.preco = 10; p.codigoBarras = cod;
        p.uCom = "UN"; p.csosn = "102"; p.pis = "1"; p.precoFornecedor = 6;
        p.percentLucro = 40; p.nf = false; p.ncm = ""; p.cest = ""; p.aliquotaIcms = 0;
        p.categorias = cats;
        QVERIFY(service.inserir(p).ok);
    };
    novo("F1", "SUCO UVA", {bebidas});
    novo("F2", "SUCO LARANJA", {bebidas, limpeza});
    novo("F3", "DETERGENTE", {limpeza});
    novo("F4", "SUCO AVULSO", {});

    QSqlQueryModel model;
    QCOMPARE(service.listarProdutos(&model), 4);
    QCOMPARE(service.listarProdutos(&model, bebidas), 2);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(service.listarProdutos(&model, limpeza), 2);
    QCOMPARE(service.listarProdutos(&model, Produto_Repository::FiltroSemCategoria), 1);
    QCOMPARE(model.data(model.index(0, 2)).toString(), QString("SUCO AVULSO"));

    // pesquisa + filtro (uma palavra e varias palavras)
    QCOMPARE(service.pesquisar("SUCO", &model), 3);
    QCOMPARE(service.pesquisar("SUCO", &model, bebidas), 2);
    QCOMPARE(service.pesquisar("SUCO", &model, limpeza), 1);
    QCOMPARE(service.pesquisar("SUCO", &model, Produto_Repository::FiltroSemCategoria), 1);
    QCOMPARE(service.pesquisar("SUCO UVA", &model, bebidas), 1);
    QCOMPARE(service.pesquisar("SUCO UVA", &model, limpeza), 0);
    // texto vazio cai na listagem, ainda filtrada
    QCOMPARE(service.pesquisar("", &model, limpeza), 2);
}
