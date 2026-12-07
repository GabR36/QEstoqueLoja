#ifndef RASCUNHOVENDA_REPOSITORY_H
#define RASCUNHOVENDA_REPOSITORY_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQueryModel>
#include <QPair>
#include <QDate>
#include "../dto/RascunhoVenda_dto.h"
#include <QLocale>

class RascunhoVenda_repository : public QObject
{
    Q_OBJECT
public:
    explicit RascunhoVenda_repository(QObject *parent = nullptr);

    bool salvar(const RascunhoVendaDTO &rascunho);
    bool descartar();
    RascunhoVendaDTO carregar();
    bool existe();

    // orcamentos (tipo = 1). Nenhum destes metodos altera o rascunho (tipo = 0).
    // devolve o id gerado, ou -1 em caso de erro
    qlonglong inserirOrcamento(const RascunhoVendaDTO &orc);
    // false tambem quando o id nao existe ou nao e orcamento
    bool atualizarOrcamento(const RascunhoVendaDTO &orc);
    bool deletarOrcamento(qlonglong id);
    // id = -1 no DTO devolvido quando nao encontra
    RascunhoVendaDTO carregarOrcamento(qlonglong id);
    // de/ate no formato yyyy-MM-dd HH:mm:ss; idCliente <= 0 = todos.
    // colunas: id, total, forma_pagamento, data_hora, cliente, desconto,
    //          taxa, observacao, id_cliente, desconto_porcentagem
    void listarOrcamentos(QSqlQueryModel *model, const QString &de,
                          const QString &ate, qlonglong idCliente);
    // datas do orcamento mais antigo e do mais novo (invalidas se nao houver)
    QPair<QDate, QDate> getMinMaxDataOrcamentos();
    // valores (total, desconto, taxa, desconto_porcentagem) de todos os
    // orcamentos do periodo, sem limite de linhas, para o resumo
    QList<RascunhoVendaDTO> listarValoresOrcamentos(const QString &de, const QString &ate,
                                                    qlonglong idCliente);

private:
    QSqlDatabase db;
    QLocale portugues;

signals:
};

#endif // RASCUNHOVENDA_REPOSITORY_H
