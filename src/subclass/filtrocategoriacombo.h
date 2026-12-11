#ifndef FILTROCATEGORIACOMBO_H
#define FILTROCATEGORIACOMBO_H

#include <QComboBox>

class Produto_Service;

// Combo de filtro por categoria das listas de produtos:
// "Todas as categorias", "Sem categoria" e cada categoria cadastrada.
// Recarrega as categorias ao abrir, porque elas podem ser criadas/excluidas
// nas janelas de produto. Emite filtroAlterado() quando o filtro muda.
class FiltroCategoriaCombo : public QComboBox
{
    Q_OBJECT
public:
    explicit FiltroCategoriaCombo(QWidget *parent = nullptr);

    // 0 = todas, Produto_Repository::FiltroSemCategoria = sem categoria,
    // >0 = id da categoria (o mesmo valor aceito por listarProdutos/pesquisar)
    qlonglong idCategoria() const;
    void recarregar();

    void showPopup() override;

    void inicializar();
signals:
    void filtroAlterado();

private:
    Produto_Service *service = nullptr;
};

#endif // FILTROCATEGORIACOMBO_H
