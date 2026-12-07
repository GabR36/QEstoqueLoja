#ifndef MODELOVENDASRASCUNHO_H
#define MODELOVENDASRASCUNHO_H

#include <QAbstractTableModel>
#include <QSqlQueryModel>
#include <QPointer>
#include <QDateTime>
#include <QSqlRecord>
#include <functional>

// Envolve o model da listagem de vendas e coloca o rascunho (venda em
// andamento, tabela rascunho_venda) como primeira linha, destacada.
// As demais linhas sao repassadas do model de origem com deslocamento.
class ModeloVendasRascunho : public QAbstractTableModel
{
    Q_OBJECT
public:
    // data(RascunhoRole) == true na linha do rascunho
    static constexpr int RascunhoRole = Qt::UserRole + 100;

    struct LinhaRascunho {
        bool existe = false;
        double valorFinal = 0;
        QString formaPagamento;
        QDateTime dataHora;
        QString cliente;
        double total = 0;
    };

    explicit ModeloVendasRascunho(QSqlQueryModel *origem, QObject *parent = nullptr);

    // valor exibido numa coluna calculado a partir da linha do banco
    // (ex.: valor final do orcamento). Funcao vazia desliga.
    using CalculoColuna = std::function<QVariant(const QSqlRecord &)>;
    void setCalculoColuna(int coluna, CalculoColuna calculo);

    void setRascunho(const LinhaRascunho &rascunho);
    bool temRascunho() const { return m_rascunho.existe; }
    bool ehRascunho(int row) const { return m_rascunho.existe && row == 0; }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;

private:
    QPointer<QSqlQueryModel> m_origem;
    LinhaRascunho m_rascunho;
    int m_colunaCalculada = -1;
    CalculoColuna m_calculo;

    int deslocamento() const { return m_rascunho.existe ? 1 : 0; }
    QVariant dadoRascunho(int column, int role) const;
};

#endif // MODELOVENDASRASCUNHO_H
