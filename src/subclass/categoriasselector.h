#ifndef CATEGORIASSELECTOR_H
#define CATEGORIASSELECTOR_H

#include <QWidget>
#include <QList>

class QFrame;
class QLabel;
class QListWidget;
class QLineEdit;
class QPushButton;
class QToolButton;
class Produto_Service;

// Linha compacta "Categorias: [resumo ▾]". O botao abre um painel suspenso
// com todas as categorias em caixas de marcar; o usuario marca as que se
// encaixam no produto. No painel da para criar uma categoria nova e excluir
// uma existente (botao "Excluir...").
class CategoriasSelector : public QWidget
{
    Q_OBJECT
public:
    explicit CategoriasSelector(QWidget *parent = nullptr);

    void recarregar();
    void setSelecionadas(const QList<qlonglong> &ids);
    QList<qlonglong> selecionadas() const;
    // so mostra as categorias do produto, sem marcar/criar/excluir
    void setSomenteLeitura(bool somenteLeitura);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void abrirPainel();
    void adicionarCategoria();
    void excluirCategoria();

private:
    void atualizarResumo();

    QToolButton *btnResumo;
    QFrame *painel;
    QListWidget *lista;
    QLineEdit *ledNova;
    QPushButton *btnAdicionar;
    QPushButton *btnExcluir;
    QWidget *linhaEdicao;
    bool somenteLeitura = false;
    QLabel *lblAviso;
    Produto_Service *service;
};

#endif // CATEGORIASSELECTOR_H
