#include "categoriasselector.h"
#include <QFrame>
#include <QInputDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include "../services/Produto_service.h"

static constexpr int RoleId = Qt::UserRole;

CategoriasSelector::CategoriasSelector(QWidget *parent)
    : QWidget(parent)
    , service(new Produto_Service(this))
{
    // --- linha compacta ---
    auto *lbl = new QLabel("Categorias:", this);
    btnResumo = new QToolButton(this);
    btnResumo->setToolButtonStyle(Qt::ToolButtonTextOnly);
    btnResumo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    btnResumo->setToolTip("Clique para escolher as categorias do produto");
    btnResumo->setStyleSheet("QToolButton { text-align: left; padding: 2px 6px; }");

    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(lbl);
    lay->addWidget(btnResumo, 1);

    // --- painel suspenso ---
    painel = new QFrame(this, Qt::Popup);
    painel->setFrameShape(QFrame::StyledPanel);

    lista = new QListWidget(painel);
    // lado a lado, quebrando linha, para todas aparecerem
    lista->setFlow(QListView::LeftToRight);
    lista->setWrapping(true);
    lista->setResizeMode(QListView::Adjust);
    lista->setSpacing(2);
    lista->setSelectionMode(QAbstractItemView::NoSelection);
    lista->setToolTip("Clique para marcar/desmarcar.");

    ledNova = new QLineEdit(painel);
    ledNova->setPlaceholderText("Nova categoria");
    ledNova->setMaxLength(40);
    btnAdicionar = new QPushButton("Adicionar", painel);
    btnExcluir = new QPushButton("Excluir...", painel);
    btnExcluir->setToolTip("Excluir uma categoria da lista");
    lblAviso = new QLabel(painel);
    lblAviso->setStyleSheet("color: #b00020;");
    lblAviso->hide();

    linhaEdicao = new QWidget(painel);
    auto *linhaNova = new QHBoxLayout(linhaEdicao);
    linhaNova->setContentsMargins(0, 0, 0, 0);
    linhaNova->addWidget(ledNova, 1);
    linhaNova->addWidget(btnAdicionar);
    linhaNova->addWidget(btnExcluir);

    auto *layPainel = new QVBoxLayout(painel);
    layPainel->setContentsMargins(6, 6, 6, 6);
    layPainel->addWidget(lista);
    layPainel->addWidget(linhaEdicao);
    layPainel->addWidget(lblAviso);

    connect(btnResumo, &QToolButton::clicked, this, &CategoriasSelector::abrirPainel);
    connect(btnAdicionar, &QPushButton::clicked, this, &CategoriasSelector::adicionarCategoria);
    connect(ledNova, &QLineEdit::returnPressed, this, &CategoriasSelector::adicionarCategoria);
    connect(ledNova, &QLineEdit::textEdited, lblAviso, &QLabel::hide);
    connect(btnExcluir, &QPushButton::clicked, this, &CategoriasSelector::excluirCategoria);
    // clicar no quadrado ou no nome marca/desmarca
    connect(lista, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (somenteLeitura) return;
        item->setCheckState(item->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
        atualizarResumo();
    });

    recarregar();
}

void CategoriasSelector::abrirPainel()
{
    lblAviso->hide();
    const int largura = qMax(width(), 340);
    painel->resize(largura, 200);

    // abre logo abaixo da linha; se nao couber na tela, abre acima
    QPoint pos = mapToGlobal(QPoint(0, height()));
    if (QScreen *tela = screen()) {
        const QRect area = tela->availableGeometry();
        if (pos.y() + painel->height() > area.bottom())
            pos.setY(mapToGlobal(QPoint(0, 0)).y() - painel->height());
        if (pos.x() + largura > area.right())
            pos.setX(area.right() - largura);
    }
    painel->move(pos);
    painel->show();
    if (lista->count() == 0 && !somenteLeitura)
        ledNova->setFocus();
    else
        lista->setFocus();
}

void CategoriasSelector::recarregar()
{
    const QList<qlonglong> marcadas = selecionadas();
    lista->clear();
    for (const CategoriaDTO &c : service->listarCategorias()) {
        auto *item = new QListWidgetItem(c.nome, lista);
        item->setData(RoleId, c.id);
        // sem ItemIsUserCheckable: o clique e tratado no itemClicked,
        // para nao alternar duas vezes
        item->setFlags(Qt::ItemIsEnabled);
        item->setCheckState(marcadas.contains(c.id) ? Qt::Checked : Qt::Unchecked);
    }
    atualizarResumo();
}

void CategoriasSelector::setSelecionadas(const QList<qlonglong> &ids)
{
    for (int i = 0; i < lista->count(); ++i) {
        QListWidgetItem *item = lista->item(i);
        item->setCheckState(ids.contains(item->data(RoleId).toLongLong())
                                ? Qt::Checked : Qt::Unchecked);
    }
    atualizarResumo();
}

QList<qlonglong> CategoriasSelector::selecionadas() const
{
    QList<qlonglong> ids;
    for (int i = 0; i < lista->count(); ++i) {
        QListWidgetItem *item = lista->item(i);
        if (item->checkState() == Qt::Checked)
            ids.append(item->data(RoleId).toLongLong());
    }
    return ids;
}

void CategoriasSelector::atualizarResumo()
{
    QStringList nomes;
    for (int i = 0; i < lista->count(); ++i)
        if (lista->item(i)->checkState() == Qt::Checked)
            nomes << lista->item(i)->text();

    const QString texto = nomes.isEmpty() ? "Nenhuma" : nomes.join(", ");
    const int espaco = qMax(40, btnResumo->width() - 30);
    btnResumo->setText(btnResumo->fontMetrics().elidedText(texto, Qt::ElideRight, espaco)
                       + "  ▾");
    btnResumo->setToolTip(nomes.isEmpty() ? "Clique para escolher as categorias do produto"
                                          : nomes.join("\n"));
}

void CategoriasSelector::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    atualizarResumo();
}

void CategoriasSelector::adicionarCategoria()
{
    qlonglong novoId = 0;
    auto r = service->criarCategoria(ledNova->text(), &novoId);
    if (!r.ok) {
        // aviso dentro do painel: uma caixa de mensagem fecharia o painel
        lblAviso->setText(r.msg);
        lblAviso->show();
        return;
    }
    QList<qlonglong> marcadas = selecionadas();
    marcadas.append(novoId); // a categoria criada ja vem marcada
    recarregar();
    setSelecionadas(marcadas);
    ledNova->clear();
    lblAviso->hide();
}

void CategoriasSelector::excluirCategoria()
{
    QStringList nomes;
    QList<qlonglong> ids;
    for (int i = 0; i < lista->count(); ++i) {
        nomes << lista->item(i)->text();
        ids << lista->item(i)->data(RoleId).toLongLong();
    }
    if (nomes.isEmpty()) {
        lblAviso->setText("Não há categorias para excluir.");
        lblAviso->show();
        return;
    }

    // o painel e um popup e fecharia sozinho ao abrir outra janela:
    // fecha antes, pergunta, e reabre depois
    painel->hide();

    bool ok = false;
    const QString nome = QInputDialog::getItem(this, "Excluir categoria",
                                               "Categoria a excluir:", nomes, 0, false, &ok);
    if (ok && !nome.isEmpty()) {
        const qlonglong id = ids.at(nomes.indexOf(nome));
        const int qtd = service->contarProdutosNaCategoria(id);
        QString texto = "Excluir a categoria \"" + nome + "\"?";
        if (qtd > 0)
            texto += QString("\n\nEla será removida de %1 produto(s). "
                             "Os produtos não são apagados.").arg(qtd);

        if (QMessageBox::question(this, "Excluir categoria", texto,
                                  QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
            auto r = service->deletarCategoria(id);
            if (!r.ok)
                QMessageBox::warning(this, "Categoria", r.msg);
            else
                recarregar();
        }
    }
    QTimer::singleShot(0, this, &CategoriasSelector::abrirPainel);
}

void CategoriasSelector::setSomenteLeitura(bool valor)
{
    somenteLeitura = valor;
    linhaEdicao->setVisible(!valor);
    lista->setToolTip(valor ? QString() : QString("Clique para marcar/desmarcar."));
}
