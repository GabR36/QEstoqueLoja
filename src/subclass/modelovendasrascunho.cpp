#include "modelovendasrascunho.h"
#include <QColor>
#include <QFont>

ModeloVendasRascunho::ModeloVendasRascunho(QSqlQueryModel *origem, QObject *parent)
    : QAbstractTableModel(parent), m_origem(origem)
{
    // QSqlQueryModel muda por reset (setQuery) e por insercao (fetchMore)
    connect(origem, &QAbstractItemModel::modelAboutToBeReset, this, [this]() { beginResetModel(); });
    connect(origem, &QAbstractItemModel::modelReset, this, [this]() { endResetModel(); });

    connect(origem, &QAbstractItemModel::rowsAboutToBeInserted, this,
            [this](const QModelIndex &, int first, int last) {
                beginInsertRows(QModelIndex(), first + deslocamento(), last + deslocamento());
            });
    connect(origem, &QAbstractItemModel::rowsInserted, this, [this]() { endInsertRows(); });

    connect(origem, &QAbstractItemModel::rowsAboutToBeRemoved, this,
            [this](const QModelIndex &, int first, int last) {
                beginRemoveRows(QModelIndex(), first + deslocamento(), last + deslocamento());
            });
    connect(origem, &QAbstractItemModel::rowsRemoved, this, [this]() { endRemoveRows(); });

    connect(origem, &QAbstractItemModel::columnsAboutToBeInserted, this,
            [this](const QModelIndex &, int first, int last) { beginInsertColumns(QModelIndex(), first, last); });
    connect(origem, &QAbstractItemModel::columnsInserted, this, [this]() { endInsertColumns(); });
    connect(origem, &QAbstractItemModel::columnsAboutToBeRemoved, this,
            [this](const QModelIndex &, int first, int last) { beginRemoveColumns(QModelIndex(), first, last); });
    connect(origem, &QAbstractItemModel::columnsRemoved, this, [this]() { endRemoveColumns(); });

    connect(origem, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &a, const QModelIndex &b, const QList<int> &roles) {
                emit dataChanged(index(a.row() + deslocamento(), a.column()),
                                 index(b.row() + deslocamento(), b.column()), roles);
            });
    connect(origem, &QAbstractItemModel::headerDataChanged, this, &QAbstractItemModel::headerDataChanged);
    connect(origem, &QAbstractItemModel::layoutAboutToBeChanged, this, [this]() { emit layoutAboutToBeChanged(); });
    connect(origem, &QAbstractItemModel::layoutChanged, this, [this]() { emit layoutChanged(); });
}

void ModeloVendasRascunho::setCalculoColuna(int coluna, CalculoColuna calculo)
{
    m_colunaCalculada = calculo ? coluna : -1;
    m_calculo = calculo;
    if (rowCount() > 0 && columnCount() > 0)
        emit dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
}

void ModeloVendasRascunho::setRascunho(const LinhaRascunho &rascunho)
{
    if (rascunho.existe == m_rascunho.existe) {
        m_rascunho = rascunho;
        if (rascunho.existe && columnCount() > 0)
            emit dataChanged(index(0, 0), index(0, columnCount() - 1));
        return;
    }

    if (rascunho.existe) {
        beginInsertRows(QModelIndex(), 0, 0);
        m_rascunho = rascunho;
        endInsertRows();
    } else {
        beginRemoveRows(QModelIndex(), 0, 0);
        m_rascunho = LinhaRascunho();
        endRemoveRows();
    }
}

int ModeloVendasRascunho::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() || !m_origem) return 0;
    return m_origem->rowCount() + deslocamento();
}

int ModeloVendasRascunho::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid() || !m_origem) return 0;
    return m_origem->columnCount();
}

QVariant ModeloVendasRascunho::dadoRascunho(int column, int role) const
{
    switch (role) {
    case RascunhoRole:
        return true;
    case Qt::BackgroundRole:
        return QColor(255, 236, 179);
    case Qt::ForegroundRole:
        return QColor(102, 60, 0);
    case Qt::FontRole: {
        QFont fonte;
        fonte.setBold(true);
        fonte.setItalic(true);
        return fonte;
    }
    case Qt::ToolTipRole:
        return QString("Venda não finalizada (rascunho salvo automaticamente).\n"
                       "Clique duas vezes para continuar de onde parou.");
    case Qt::DisplayRole:
    case Qt::EditRole:
        switch (column) {
        case 0: return QString("✎ Rascunho");
        case 1: return m_rascunho.valorFinal;
        case 2: return m_rascunho.formaPagamento;
        case 3: return m_rascunho.dataHora;
        case 4: return m_rascunho.cliente;
        case 5: return QString("—");
        case 6: return m_rascunho.total;
        default: return QVariant();
        }
    default:
        return QVariant();
    }
}

QVariant ModeloVendasRascunho::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || !m_origem)
        return QVariant();

    if (ehRascunho(index.row()))
        return dadoRascunho(index.column(), role);

    if (role == RascunhoRole)
        return false;

    const int linhaOrigem = index.row() - deslocamento();
    if (index.column() == m_colunaCalculada && m_calculo
        && (role == Qt::DisplayRole || role == Qt::EditRole))
        return m_calculo(m_origem->record(linhaOrigem));

    return m_origem->data(m_origem->index(linhaOrigem, index.column()), role);
}

QVariant ModeloVendasRascunho::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (!m_origem) return QVariant();
    if (orientation == Qt::Vertical) {
        if (role == Qt::DisplayRole)
            return section + 1;
        return QVariant();
    }
    return m_origem->headerData(section, orientation, role);
}

bool ModeloVendasRascunho::canFetchMore(const QModelIndex &parent) const
{
    return !parent.isValid() && m_origem && m_origem->canFetchMore(QModelIndex());
}

void ModeloVendasRascunho::fetchMore(const QModelIndex &parent)
{
    if (!parent.isValid() && m_origem)
        m_origem->fetchMore(QModelIndex());
}
