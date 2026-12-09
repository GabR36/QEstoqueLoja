#ifndef RECEBIMENTOCLIENTE_SERVICE_H
#define RECEBIMENTOCLIENTE_SERVICE_H

#include <QObject>
#include <QDate>
#include "../repository/recebimentocliente_repository.h"
#include "../repository/entradasvendas_repository.h"
#include "../repository/vendas_repository.h"
#include "../dto/PagamentoCliente_dto.h"
#include "../dto/Config_dto.h"

// Pagamento do cliente distribuido nas vendas a prazo em aberto, da mais
// antiga para a mais nova (FIFO), comprovante e extrato.
//
// Regras:
// - o valor abate a divida; o que passar dela vira troco (so em dinheiro)
// - a taxa do cartao e cobrada em cima do valor e nao abate a divida
//   (entrada.total = abatido, entrada.valor_final = abatido + taxa)
// - as contas sao feitas em centavos
class RecebimentoCliente_service : public QObject
{
    Q_OBJECT
public:
    explicit RecebimentoCliente_service(QObject *parent = nullptr);

    struct Distribuicao {
        double totalDevido  = 0;
        double valorPago    = 0;   // informado
        double valorAbatido = 0;   // min(valorPago, totalDevido)
        double excedente    = 0;   // valorPago - valorAbatido
        // todas as vendas em aberto, em ordem; valorAbatido = 0 nas que o
        // pagamento nao alcanca
        QList<AbatimentoDTO> vendas;
    };

    struct DadosPagamento {
        qlonglong idCliente = -1;
        double    valor     = 0;   // a abater da divida (o que passar vira troco, so em dinheiro)
        // so em dinheiro: o que o cliente entregou, quando for mais que o
        // valor (troco = valorRecebido - abatido). 0 = igual ao valor
        double    valorRecebido = 0;
        QString   formaPagamento = "Dinheiro";
        double    taxa      = 0;   // %
        QString   dataHora;        // vazio = agora
        QString   observacao;
    };

    struct Resultado {
        bool ok = false;
        QString msg;
        qlonglong idPagamento = -1;
        Distribuicao distribuicao;
        double troco      = 0;
        double valorFinal = 0;     // cobrado (abatido + taxa)
    };

    // so calcula, nao grava (previa da tela)
    Distribuicao simular(qlonglong idCliente, double valor);
    Resultado receber(const DadosPagamento &dados);
    // apaga o pagamento inteiro (todas as entradas dele)
    Resultado desfazerPagamento(qlonglong idPagamento);
    // apaga uma entrada; se era a ultima do pagamento, apaga o pagamento
    Resultado apagarEntrada(qlonglong idEntrada);
    // esta_pago da venda a partir do saldo
    bool atualizarEstaPago(qlonglong idVenda);
    double totalDevido(qlonglong idCliente);
    QList<VendaPrazoDTO> vendasEmAberto(qlonglong idCliente);

    // ---------------------------------------------------------- impressao
    struct Comprovante {
        PagamentoClienteDTO pagamento;
        QString cliente;
        QList<AbatimentoDTO> abatimentos;  // saldoDepois = saldo atual da venda
        double saldoCliente = 0;           // divida atual
    };
    Comprovante comprovante(qlonglong idPagamento);

    enum class InicioExtrato {
        UltimaQuitacao,   // desde a ultima vez em que a divida zerou
        Periodo,          // de/ate, com saldo anterior
        Tudo
    };
    struct Extrato {
        QString cliente;
        QDate de, ate;                     // periodo exibido
        double saldoAnterior = 0;
        QList<MovimentoClienteDTO> movimentos;
        double saldoFinal = 0;
        QList<VendaPrazoDTO> emAberto;     // sempre as atuais
        double totalDevido = 0;
    };
    Extrato extrato(qlonglong idCliente, InicioExtrato inicio,
                    const QDate &de = QDate(), const QDate &ate = QDate());

    // HTML para QTextDocument; cupom80mm = layout estreito
    static QString htmlComprovante(const Comprovante &c, const ConfigDTO &config, bool cupom80mm);
    static QString htmlExtrato(const Extrato &e, const ConfigDTO &config, bool cupom80mm);

    static qint64 centavos(double valor);

private:
    RecebimentoCliente_repository recebRepo;
    EntradasVendas_repository entradaRepo;
    Vendas_repository vendasRepo;
    QString nomeCliente(qlonglong idCliente);
};

#endif // RECEBIMENTOCLIENTE_SERVICE_H
