#ifndef PRODUTO_DTO_H
#define PRODUTO_DTO_H

#include <QString>
#include <QList>

struct ProdutoDTO {
    qlonglong id = 0;
    double quantidade;
    QString descricao;
    double preco;
    QString codigoBarras;
    bool nf;
    QString uCom;
    double precoFornecedor;
    double percentLucro;
    QString ncm;
    QString cest;
    double aliquotaIcms;
    QString csosn;
    QString pis;
    QString local;
    QString imagemPath;
    // ids das categorias (tabela produto_categorias)
    QList<qlonglong> categorias;
    QString adicionadoEm;
    QString atualizadoEm;
};

#endif
