#include "receberpagamentocliente.h"
#include "impressaodocumento.h"
#include "services/config_service.h"
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QDateTimeEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QDoubleValidator>
#include <cmath>

ReceberPagamentoCliente::ReceberPagamentoCliente(qlonglong idCliente_, const QString &nomeCliente_,
                                                 QWidget *parent)
    : QDialog(parent), idCliente(idCliente_), nomeCliente(nomeCliente_)
{
    setWindowTitle("Receber Pagamento - QEstoqueLoja");
    setAttribute(Qt::WA_DeleteOnClose);
    resize(720, 680);

    Config_service confServ;
    config = confServ.carregarTudo();
    devido = recebServ.totalDevido(idCliente);

    auto *layout = new QVBoxLayout(this);

    auto *titulo = new QLabel(QString("<b>Cliente:</b> %1").arg(nomeCliente.toHtmlEscaped()));
    lblDevido = new QLabel(QString("<b>Total devido:</b> <span style='color:#c0392b; font-size:14pt'>%1</span>")
                               .arg(reais(devido)));
    layout->addWidget(titulo);
    layout->addWidget(lblDevido);

    auto *grupo = new QGroupBox("Pagamento");
    auto *form = new QFormLayout(grupo);

    auto criarCampoValor = [this]() {
        auto *e = new QLineEdit;
        auto *v = new QDoubleValidator(0.0, 9999999.99, 2, e);
        v->setLocale(portugues);
        v->setNotation(QDoubleValidator::StandardNotation);
        e->setValidator(v);
        e->setPlaceholderText("0,00");
        return e;
    };

    editValor = criarCampoValor();
    auto *linhaValor = new QHBoxLayout;
    linhaValor->addWidget(editValor, 1);
    auto *btnTudo = new QPushButton("Pagar tudo");
    linhaValor->addWidget(btnTudo);
    form->addRow("Valor a pagar (R$):", linhaValor);

    cboxForma = new QComboBox;
    cboxForma->addItems({"Dinheiro", "Crédito", "Débito", "Pix", "Não Sei"});
    form->addRow("Forma:", cboxForma);

    lblRecebido = new QLabel("Quantia recebida (R$):");
    editRecebido = criarCampoValor();
    form->addRow(lblRecebido, editRecebido);

    lblTrocoTitulo = new QLabel("Troco (R$):");
    lblTroco = new QLabel("0,00");
    QFont negrito = lblTroco->font();
    negrito.setBold(true);
    lblTroco->setFont(negrito);
    form->addRow(lblTrocoTitulo, lblTroco);

    lblTaxa = new QLabel("Taxa (%):");
    editTaxa = new QLineEdit("0");
    editTaxa->setToolTip("Taxa do cartão em %. É cobrada a mais e não abate a dívida.");
    form->addRow(lblTaxa, editTaxa);

    lblValorFinal = new QLabel("0,00");
    lblValorFinal->setFont(negrito);
    form->addRow("Valor final (R$):", lblValorFinal);

    editData = new QDateTimeEdit(QDateTime::currentDateTime());
    editData->setDisplayFormat("dd/MM/yyyy HH:mm");
    editData->setCalendarPopup(true);
    form->addRow("Data:", editData);

    editObs = new QLineEdit;
    form->addRow("Observação:", editObs);
    layout->addWidget(grupo);

    lblResumo = new QLabel;
    lblResumo->setWordWrap(true);
    layout->addWidget(lblResumo);

    layout->addWidget(new QLabel("<b>Compras em aberto</b> (abatidas da mais antiga para a mais nova)"));
    tabela = new QTableWidget(0, 5);
    tabela->setHorizontalHeaderLabels({"Compra", "Data", "Em aberto", "Abatido", "Fica devendo"});
    tabela->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabela->setSelectionMode(QAbstractItemView::NoSelection);
    tabela->verticalHeader()->setVisible(false);
    tabela->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    layout->addWidget(tabela, 1);

    auto *linhaImp = new QHBoxLayout;
    checkImprimir = new QCheckBox("Imprimir comprovante");
    checkImprimir->setChecked(true);
    cboxFormato = new QComboBox;
    cboxFormato->addItems({"Cupom 80mm", "Folha A4"});
    linhaImp->addWidget(checkImprimir);
    linhaImp->addWidget(cboxFormato);
    linhaImp->addStretch();
    btnConfirmar = new QPushButton("Confirmar Pagamento");
    btnConfirmar->setDefault(true);
    auto *btnCancelar = new QPushButton("Cancelar");
    linhaImp->addWidget(btnConfirmar);
    linhaImp->addWidget(btnCancelar);
    layout->addLayout(linhaImp);

    connect(btnTudo, &QPushButton::clicked, this, [this] {
        editValor->setText(portugues.toString(devido, 'f', 2));
    });
    connect(editValor, &QLineEdit::textChanged, this, &ReceberPagamentoCliente::valorAlterado);
    connect(editRecebido, &QLineEdit::textChanged, this, &ReceberPagamentoCliente::atualizarTroco);
    connect(editTaxa, &QLineEdit::textChanged, this, &ReceberPagamentoCliente::valorAlterado);
    connect(cboxForma, &QComboBox::currentIndexChanged, this, &ReceberPagamentoCliente::formaAlterada);
    connect(checkImprimir, &QCheckBox::toggled, cboxFormato, &QWidget::setEnabled);
    connect(btnConfirmar, &QPushButton::clicked, this, &ReceberPagamentoCliente::confirmar);
    connect(btnCancelar, &QPushButton::clicked, this, &QDialog::reject);

    formaAlterada();
    editValor->setFocus();
}

double ReceberPagamentoCliente::lerNumero(const QString &texto, bool *ok) const
{
    bool conv = false;
    double v = portugues.toDouble(texto.trimmed(), &conv);
    if (!conv)
        v = QLocale::c().toDouble(texto.trimmed(), &conv);
    if (ok)
        *ok = conv;
    return conv ? v : 0;
}

bool ReceberPagamentoCliente::dinheiro() const
{
    return cboxForma->currentText() == "Dinheiro";
}

bool ReceberPagamentoCliente::cartao() const
{
    const QString forma = cboxForma->currentText();
    return forma == "Crédito" || forma == "Débito";
}

// valor a pagar + taxa do cartao, em centavos como no service
double ReceberPagamentoCliente::valorFinal() const
{
    const double valor = lerNumero(editValor->text());
    const double taxa = cartao() ? lerNumero(editTaxa->text()) : 0;
    return std::llround(valor * (1 + taxa / 100.0) * 100.0) / 100.0;
}

void ReceberPagamentoCliente::formaAlterada()
{
    double taxa = 0;
    if (cboxForma->currentText() == "Crédito")
        taxa = config.taxaCreditoFinanceiro;
    else if (cboxForma->currentText() == "Débito")
        taxa = config.taxaDebitoFinanceiro;

    // como na venda: recebido e troco so em dinheiro, taxa so no cartao
    const bool din = dinheiro();
    lblRecebido->setVisible(din);
    editRecebido->setVisible(din);
    lblTrocoTitulo->setVisible(din);
    lblTroco->setVisible(din);
    lblTaxa->setVisible(cartao());
    editTaxa->setVisible(cartao());

    editTaxa->blockSignals(true);
    editTaxa->setText(portugues.toString(taxa));
    editTaxa->blockSignals(false);
    valorAlterado();
}

// como na venda: mudar o valor (ou a taxa) faz o recebido igual ao valor
// final e zera o troco
void ReceberPagamentoCliente::valorAlterado()
{
    const QString final_ = portugues.toString(valorFinal(), 'f', 2);
    lblValorFinal->setText(final_);
    editRecebido->blockSignals(true);
    editRecebido->setText(editValor->text().trimmed().isEmpty() ? QString() : final_);
    editRecebido->blockSignals(false);
    atualizarTroco();
}

void ReceberPagamentoCliente::atualizarTroco()
{
    const double troco = lerNumero(editRecebido->text()) - valorFinal();
    lblTroco->setText(portugues.toString(troco, 'f', 2));
    lblTroco->setStyleSheet(troco < -0.004 ? "color: #c0392b" : "");
    atualizarPrevia();
}

void ReceberPagamentoCliente::atualizarPrevia()
{
    const double valor = lerNumero(editValor->text());
    const auto d = recebServ.simular(idCliente, valor);

    tabela->setRowCount(d.vendas.size());
    for (int i = 0; i < d.vendas.size(); ++i) {
        const AbatimentoDTO &a = d.vendas[i];
        const QStringList cols = {
            QString("nº %1").arg(a.idVenda),
            a.dataVenda.toString("dd/MM/yyyy"),
            portugues.toString(a.saldoAntes, 'f', 2),
            a.valorAbatido > 0 ? portugues.toString(a.valorAbatido, 'f', 2) : QString("-"),
            a.quitada() ? QString("quitada") : portugues.toString(a.saldoDepois, 'f', 2),
        };
        for (int c = 0; c < cols.size(); ++c) {
            auto *item = new QTableWidgetItem(cols[c]);
            if (c >= 2)
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            if (a.valorAbatido > 0)
                item->setBackground(a.quitada() ? QColor(210, 240, 210) : QColor(255, 243, 205));
            tabela->setItem(i, c, item);
        }
    }

    QStringList linhas;
    bool podeConfirmar = d.valorPago > 0 && d.totalDevido > 0;
    if (d.valorPago > 0) {
        linhas << QString("Abate da dívida: <b>%1</b> — fica devendo <b>%2</b>")
                      .arg(reais(d.valorAbatido), reais(d.totalDevido - d.valorAbatido));
        if (d.excedente > 0.004) {
            linhas << QString("<span style='color:#c0392b'>O valor a pagar passa da dívida (%1).</span>")
                          .arg(reais(d.totalDevido));
            podeConfirmar = false;
        }
        if (dinheiro() && RecebimentoCliente_service::centavos(lerNumero(editRecebido->text()))
                              < RecebimentoCliente_service::centavos(valorFinal())) {
            linhas << "<span style='color:#c0392b'>A quantia recebida é menor que o valor a pagar.</span>";
            podeConfirmar = false;
        }
    }
    if (d.totalDevido <= 0) {
        linhas << "Este cliente não tem compras a prazo em aberto.";
        podeConfirmar = false;
    }
    lblResumo->setText(linhas.join("<br>"));
    btnConfirmar->setEnabled(podeConfirmar);
}

void ReceberPagamentoCliente::confirmar()
{
    bool ok = false;
    RecebimentoCliente_service::DadosPagamento dados;
    dados.idCliente      = idCliente;
    dados.valor          = lerNumero(editValor->text(), &ok);
    dados.formaPagamento = cboxForma->currentText();
    dados.dataHora       = editData->dateTime().toString("yyyy-MM-dd HH:mm:ss");
    dados.observacao     = editObs->text();
    if (!ok) {
        QMessageBox::warning(this, "Erro", "Informe um valor válido.");
        return;
    }
    if (dinheiro()) {
        dados.valorRecebido = lerNumero(editRecebido->text(), &ok);
        if (!ok) {
            QMessageBox::warning(this, "Erro", "Informe uma quantia recebida válida.");
            return;
        }
    } else if (cartao()) {
        dados.taxa = lerNumero(editTaxa->text(), &ok);
        if (!ok) {
            QMessageBox::warning(this, "Erro", "Informe uma taxa válida.");
            return;
        }
    }

    const auto r = recebServ.receber(dados);
    if (!r.ok) {
        QMessageBox::warning(this, "Erro", r.msg);
        return;
    }

    QString msg = QString("Pagamento de %1 registrado.").arg(reais(r.distribuicao.valorAbatido));
    if (r.troco > 0.004)
        msg += QString("\n\nTroco: %1").arg(reais(r.troco));
    QMessageBox::information(this, "Pagamento", msg);

    emit pagamentoRegistrado(r.idPagamento);

    if (checkImprimir->isChecked()) {
        const bool cupom = cboxFormato->currentIndex() == 0;
        const auto comp = recebServ.comprovante(r.idPagamento);
        ImpressaoDocumento::imprimir(RecebimentoCliente_service::htmlComprovante(comp, config, cupom),
                                     cupom, this);
    }
    accept();
}
