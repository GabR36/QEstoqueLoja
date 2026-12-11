#include "filtrocategoriacombo.h"
#include <QSignalBlocker>
#include "../services/Produto_service.h"

FiltroCategoriaCombo::FiltroCategoriaCombo(QWidget *parent)
    : QComboBox(parent)
{
    setToolTip("Filtrar os produtos por categoria");

    connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &FiltroCategoriaCombo::filtroAlterado);
}

qlonglong FiltroCategoriaCombo::idCategoria() const
{
    return currentData().toLongLong();
}

void FiltroCategoriaCombo::recarregar()
{
    if (!service)
        return;

    const qlonglong atual = idCategoria();

    {
        QSignalBlocker bloqueio(this); // recarregar nao e trocar de filtro
        clear();
        addItem("Todas as categorias", 0LL);
        addItem("Sem categoria", Produto_Repository::FiltroSemCategoria);
        for (const CategoriaDTO &c : service->listarCategorias())
            addItem(c.nome, c.id);

        const int idx = findData(atual);
        setCurrentIndex(idx >= 0 ? idx : 0);
    }

    // a categoria filtrada foi excluida: voltou para "Todas"
    if (atual != 0 && idCategoria() != atual)
        emit filtroAlterado();
}

void FiltroCategoriaCombo::showPopup()
{
    recarregar();
    QComboBox::showPopup();
}

void FiltroCategoriaCombo::inicializar()
{
    if (!service)
        service = new Produto_Service(this);

    recarregar();
}
