#ifndef IMPRESSAODOCUMENTO_H
#define IMPRESSAODOCUMENTO_H

#include <QDialog>
#include <functional>

class QTextBrowser;
class QComboBox;
class QVBoxLayout;

// Previa de um documento HTML com escolha de formato (A4 ou cupom 80mm),
// imprimir e salvar em PDF. O HTML e gerado de novo ao trocar o formato.
class ImpressaoDocumento : public QDialog
{
    Q_OBJECT
public:
    using Gerador = std::function<QString(bool cupom80mm)>;

    ImpressaoDocumento(const QString &titulo, Gerador gerador, bool cupomPadrao,
                       QWidget *parent = nullptr);

    // controles extras acima da previa (ex.: periodo do extrato)
    QVBoxLayout *areaOpcoes() const { return opcoes; }
    bool cupom80mm() const;

    // imprime sem abrir a janela: cupom vai direto para a impressora
    // configurada (pergunta se nao houver), A4 abre o dialogo de impressao
    static bool imprimir(const QString &html, bool cupom80mm, QWidget *parent);
    static bool salvarPdf(const QString &html, bool cupom80mm, const QString &arquivo);

public slots:
    void atualizar();

private:
    Gerador gerador;
    QTextBrowser *previa;
    QComboBox *formato;
    QVBoxLayout *opcoes;
    QString titulo;
};

#endif // IMPRESSAODOCUMENTO_H
