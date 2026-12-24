#ifndef TEST_ORCAMENTO_SERVICE_H
#define TEST_ORCAMENTO_SERVICE_H

#include <QObject>
#include <QSqlDatabase>

class TestOrcamentoService : public QObject
{
    Q_OBJECT
private:
    QSqlDatabase db;

private slots:
    void init();
    void cleanup();
    void salvar_com_valores_monetarios_ptbr();
};

#endif // TEST_ORCAMENTO_SERVICE_H
