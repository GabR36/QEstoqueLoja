#ifndef TEST_RECEBIMENTOCLIENTE_SERVICE_H
#define TEST_RECEBIMENTOCLIENTE_SERVICE_H

#include <QObject>
#include <QSqlDatabase>

// Pagamento do cliente distribuido nas vendas a prazo (FIFO) e extrato
class TestRecebimentoClienteService : public QObject
{
    Q_OBJECT
private:
    QSqlDatabase db;
    qlonglong idCliente = -1;

private slots:
    void init();
    void cleanup();

    void simular_distribui_da_mais_antiga();
    void receber_quita_vendas_e_marca_pagas();
    void receber_acima_da_divida_da_troco_em_dinheiro();
    void receber_acima_da_divida_no_cartao_recusa();
    void receber_parcial_com_troco_do_recebido();
    void receber_recebido_menor_que_valor_recusa();
    void receber_cartao_taxa_nao_abate_divida();
    void receber_considera_pagamento_parcial_existente();
    void centavos_sem_erro_de_arredondamento();
    void desfazer_pagamento_reabre_vendas();
    void apagar_parte_mantem_resto_do_pagamento();
    void total_devido_ignora_venda_paga_a_mais();
    void extrato_comeca_na_ultima_quitacao();
    void extrato_periodo_tem_saldo_anterior();
};

#endif // TEST_RECEBIMENTOCLIENTE_SERVICE_H
