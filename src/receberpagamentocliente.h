#ifndef RECEBERPAGAMENTOCLIENTE_H
#define RECEBERPAGAMENTOCLIENTE_H

#include <QDialog>
#include <QLocale>
#include "services/recebimentocliente_service.h"
#include "dto/Config_dto.h"

class QLineEdit;
class QComboBox;
class QLabel;
class QTableWidget;
class QDateTimeEdit;
class QCheckBox;
class QPushButton;

// Recebe um valor do cliente e abate das compras a prazo em aberto, da mais
// antiga para a mais nova, mostrando antes como o valor vai ser distribuido.
// Valor a pagar, quantia recebida, troco e valor final funcionam como na
// janela de pagamento da venda.
class ReceberPagamentoCliente : public QDialog
{
    Q_OBJECT
public:
    ReceberPagamentoCliente(qlonglong idCliente, const QString &nomeCliente, QWidget *parent = nullptr);

signals:
    void pagamentoRegistrado(qlonglong idPagamento);

private slots:
    void valorAlterado();
    void atualizarPrevia();
    void atualizarTroco();
    void formaAlterada();
    void confirmar();

private:
    qlonglong idCliente;
    QString nomeCliente;
    QLocale portugues{QLocale::Portuguese, QLocale::Brazil};
    RecebimentoCliente_service recebServ;
    ConfigDTO config;
    double devido = 0;

    QLabel *lblDevido;
    QLineEdit *editValor;
    QComboBox *cboxForma;
    QLabel *lblRecebido;
    QLineEdit *editRecebido;
    QLabel *lblTrocoTitulo;
    QLabel *lblTroco;
    QLabel *lblTaxa;
    QLineEdit *editTaxa;
    QLabel *lblValorFinal;
    QDateTimeEdit *editData;
    QLineEdit *editObs;
    QLabel *lblResumo;
    QTableWidget *tabela;
    QCheckBox *checkImprimir;
    QComboBox *cboxFormato;
    QPushButton *btnConfirmar;

    double lerNumero(const QString &texto, bool *ok = nullptr) const;
    bool dinheiro() const;
    bool cartao() const;
    double valorFinal() const;
    QString reais(double v) const { return "R$ " + portugues.toString(v, 'f', 2); }
};

#endif // RECEBERPAGAMENTOCLIENTE_H
