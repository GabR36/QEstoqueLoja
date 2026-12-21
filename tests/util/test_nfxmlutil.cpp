#include "test_nfxmlutil.h"
#include "nfxmlutil.h"
#include <QFile>
#include <QTemporaryFile>
#include <QtTest>

void TestNfXmlUtil::importarXmlAutorizado()
{
    NfXmlUtil util;
    QString erro;
    QString destinatario;
    const QString caminho = ":/recursos/xml_procnfe.xml";

    QVERIFY2(util.validarXmlCompra(caminho, erro, destinatario), qPrintable(erro));
    QCOMPARE(destinatario, QString("11111111000191"));

    const NotaFiscalDTO nota = util.lerNotaFiscalDoXML(caminho);
    QCOMPARE(nota.chNfe, QString("99999999999999999999550010000000011000000000"));
    QCOMPARE(nota.cstat, QString("100"));
    QCOMPARE(nota.nProt, QString("999999999999999"));

    const QList<ProdutoNotaDTO> produtos = util.carregarProdutosDaNFe(caminho, 123);
    QCOMPARE(produtos.size(), 1);
    QCOMPARE(produtos.first().descricao, QString("PRODUTO TESTE"));
    QCOMPARE(produtos.first().idNf, qlonglong(123));
}

void TestNfXmlUtil::rejeitarXmlQueNaoEhNfeCompleta()
{
    QTemporaryFile arquivo;
    QVERIFY(arquivo.open());
    QVERIFY(arquivo.write("<resNFe><chNFe>123</chNFe></resNFe>") > 0);
    arquivo.flush();

    NfXmlUtil util;
    QString erro;
    QString destinatario;
    QVERIFY(!util.validarXmlCompra(arquivo.fileName(), erro, destinatario));
    QVERIFY(erro.contains("XML completo"));
}

void TestNfXmlUtil::rejeitarNotaSemAutorizacao()
{
    QFile origem(":/recursos/xml_procnfe.xml");
    QVERIFY(origem.open(QIODevice::ReadOnly));
    QByteArray xml = origem.readAll();
    origem.close();
    QVERIFY(xml.contains("<cStat>100</cStat>"));
    xml.replace("<cStat>100</cStat>", "<cStat>301</cStat>");

    QTemporaryFile arquivo;
    QVERIFY(arquivo.open());
    QCOMPARE(arquivo.write(xml), qint64(xml.size()));
    arquivo.flush();

    NfXmlUtil util;
    QString erro;
    QString destinatario;
    QVERIFY(!util.validarXmlCompra(arquivo.fileName(), erro, destinatario));
    QVERIFY(erro.contains("autorização"));
}
