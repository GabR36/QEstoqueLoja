#ifndef ORCAMENTO_SERVICE_H
#define ORCAMENTO_SERVICE_H

#include <QObject>
#include <QSqlQueryModel>
#include <QPair>
#include <QDate>
#include "../repository/rascunhovenda_repository.h"
#include "../dto/RascunhoVenda_dto.h"
#include "../dto/RascunhoVendaSave_dto.h"
#include "../dto/ProdutoVendido_dto.h"
#include "../dto/ResumoVendas_dto.h"
#include <QSqlRecord>

enum class OrcamentoErro {
    Nenhum,
    CampoVazio,
    QuebraDeRegra,
    Banco,
    NaoEncontrado
};

// Orcamentos: linhas de rascunho_venda com tipo = 1, produtos em produtos_json.
// Nao baixam estoque. Para virar venda, a tela insere a venda normalmente
// (Vendas_service) e depois chama descartar(id).
class Orcamento_service : public QObject
{
    Q_OBJECT
public:
    struct Resultado {
        bool ok;
        OrcamentoErro erro = OrcamentoErro::Nenhum;
        QString msg;
        qlonglong id = -1;
    };

    explicit Orcamento_service(QObject *parent = nullptr);

    // id <= 0 insere um orcamento novo; senao atualiza. Se o orcamento nao
    // existir mais (ex.: virou venda em outra janela), salva como novo.
    // O total e calculado a partir dos produtos.
    Resultado salvarOrcamento(qlonglong id, const RascunhoVendaSaveDTO &dados);
    Resultado descartar(qlonglong id);
    // id = -1 no DTO quando nao encontra
    RascunhoVendaDTO carregar(qlonglong id);
    QList<ProdutoVendidoDTO> produtos(const RascunhoVendaDTO &orc);

    // de/ate: yyyy-MM-dd HH:mm:ss. Colunas em RascunhoVenda_repository::listarOrcamentos
    void listar(QSqlQueryModel *model, const QString &de, const QString &ate, qlonglong idCliente);
    QPair<QDate, QDate> getMinMaxData();
    // quantidade e soma dos valores finais dos orcamentos do periodo
    ResumoVendasDTO calcularResumo(const QString &de, const QString &ate, qlonglong idCliente);

    // desconto em R$ (converte quando foi digitado em %)
    static double descontoEmReais(const RascunhoVendaDTO &orc);
    // (total - desconto) * (1 + taxa/100), igual a tela de pagamento
    static double valorFinal(const RascunhoVendaDTO &orc);
    // mesmo calculo a partir de uma linha de listar()
    static double valorFinal(const QSqlRecord &linha);

    // pre-visualizacao/impressao (QtRPT), em orcamento_impressao.cpp
    void imprimir(qlonglong id);
    // texto formatado para colar no WhatsApp (vazio se nao existir)
    QString textoWhatsapp(qlonglong id);

private:
    RascunhoVenda_repository rascunhoRepo;
    QString nomeCliente(const RascunhoVendaDTO &orc);
};

#endif // ORCAMENTO_SERVICE_H
