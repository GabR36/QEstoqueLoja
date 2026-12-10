#include "impressaodocumento.h"
#include "services/config_service.h"
#include <QTextBrowser>
#include <QTextDocument>
#include <QAbstractTextDocumentLayout>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPrinter>
#include <QPrintDialog>
#include <QPrinterInfo>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>

namespace {

constexpr double LARGURA_CUPOM_MM = 80.0;
constexpr double MARGEM_CUPOM_MM  = 3.0;

// monta o documento no tamanho da pagina da impressora; no cupom a altura
// da pagina acompanha o conteudo
void prepararEImprimir(QTextDocument &doc, QPrinter &printer, bool cupom)
{
    doc.documentLayout()->setPaintDevice(&printer);
    const double ppm = printer.resolution() / 25.4;   // pixels por mm

    if (cupom) {
        const double largura = (LARGURA_CUPOM_MM - 2 * MARGEM_CUPOM_MM) * ppm;
        doc.setDocumentMargin(0);
        doc.setTextWidth(largura);
        const double alturaMm = doc.size().height() / ppm + 2 * MARGEM_CUPOM_MM + 10;
        printer.setPageSize(QPageSize(QSizeF(LARGURA_CUPOM_MM, alturaMm), QPageSize::Millimeter,
                                      "Cupom", QPageSize::ExactMatch));
        printer.setPageMargins(QMarginsF(MARGEM_CUPOM_MM, MARGEM_CUPOM_MM, MARGEM_CUPOM_MM, MARGEM_CUPOM_MM),
                               QPageLayout::Millimeter);
        doc.setPageSize(QSizeF(largura, (alturaMm - 2 * MARGEM_CUPOM_MM) * ppm));
    } else {
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
        doc.setPageSize(printer.pageRect(QPrinter::DevicePixel).size());
    }
    doc.print(&printer);
}

} // namespace

ImpressaoDocumento::ImpressaoDocumento(const QString &titulo_, Gerador gerador_, bool cupomPadrao,
                                       QWidget *parent)
    : QDialog(parent), gerador(std::move(gerador_)), titulo(titulo_)
{
    setWindowTitle(titulo + " - QEstoqueLoja");
    setAttribute(Qt::WA_DeleteOnClose);
    resize(760, 720);

    auto *layout = new QVBoxLayout(this);
    opcoes = new QVBoxLayout;
    layout->addLayout(opcoes);

    auto *linhaFormato = new QHBoxLayout;
    linhaFormato->addWidget(new QLabel("Formato:"));
    formato = new QComboBox;
    formato->addItem("Folha A4");
    formato->addItem("Cupom 80mm");
    formato->setCurrentIndex(cupomPadrao ? 1 : 0);
    linhaFormato->addWidget(formato);
    linhaFormato->addStretch();
    layout->addLayout(linhaFormato);

    previa = new QTextBrowser;
    layout->addWidget(previa, 1);

    auto *botoes = new QHBoxLayout;
    auto *btnPdf = new QPushButton(QIcon::fromTheme("document-save"), "Salvar PDF");
    auto *btnImprimir = new QPushButton(QIcon::fromTheme("document-print"), "Imprimir");
    auto *btnFechar = new QPushButton("Fechar");
    btnImprimir->setDefault(true);
    botoes->addStretch();
    botoes->addWidget(btnPdf);
    botoes->addWidget(btnImprimir);
    botoes->addWidget(btnFechar);
    layout->addLayout(botoes);

    connect(formato, &QComboBox::currentIndexChanged, this, &ImpressaoDocumento::atualizar);
    connect(btnFechar, &QPushButton::clicked, this, &QDialog::close);
    connect(btnImprimir, &QPushButton::clicked, this, [this] {
        imprimir(gerador(cupom80mm()), cupom80mm(), this);
    });
    connect(btnPdf, &QPushButton::clicked, this, [this] {
        const QString pasta = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        QString nome = titulo + ".pdf";
        nome.replace('/', '-');
        const QString arquivo = QFileDialog::getSaveFileName(this, "Salvar PDF",
                                                             QDir(pasta).filePath(nome), "PDF (*.pdf)");
        if (arquivo.isEmpty())
            return;
        if (salvarPdf(gerador(cupom80mm()), cupom80mm(), arquivo))
            QMessageBox::information(this, "PDF", "PDF salvo em:\n" + arquivo);
        else
            QMessageBox::warning(this, "PDF", "Não foi possível salvar o PDF.");
    });

    atualizar();
}

bool ImpressaoDocumento::cupom80mm() const
{
    return formato->currentIndex() == 1;
}

void ImpressaoDocumento::atualizar()
{
    // previa do cupom numa coluna estreita, como sai no papel
    QString html = gerador(cupom80mm());
    if (cupom80mm())
        html = "<table align='center' width='320' cellpadding='8' style='background:#fff'>"
               "<tr><td>" + html + "</td></tr></table>";
    previa->setHtml(html);
}

bool ImpressaoDocumento::imprimir(const QString &html, bool cupom, QWidget *parent)
{
    QPrinter printer(QPrinter::HighResolution);
    if (cupom) {
        Config_service confServ;
        const QString nome = confServ.carregarTudo().impressoraNomeDispositivo;
        bool achou = false;
        for (const QPrinterInfo &info : QPrinterInfo::availablePrinters())
            achou = achou || info.printerName() == nome;
        if (achou) {
            printer.setPrinterName(nome);
        } else {
            // impressora do cupom nao configurada: deixa o usuario escolher
            QPrintDialog dialogo(&printer, parent);
            if (dialogo.exec() != QDialog::Accepted)
                return false;
        }
    } else {
        printer.setPageSize(QPageSize(QPageSize::A4));
        QPrintDialog dialogo(&printer, parent);
        if (dialogo.exec() != QDialog::Accepted)
            return false;
    }

    QTextDocument doc;
    doc.setHtml(html);
    prepararEImprimir(doc, printer, cupom);
    return true;
}

bool ImpressaoDocumento::salvarPdf(const QString &html, bool cupom, const QString &arquivo)
{
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(arquivo);
    QTextDocument doc;
    doc.setHtml(html);
    prepararEImprimir(doc, printer, cupom);
    return QFileInfo::exists(arquivo);
}
