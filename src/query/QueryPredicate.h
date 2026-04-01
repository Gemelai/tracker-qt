#pragma once

#include <QString>
#include <QVariant>
#include <QList>

class QueryPredicate {
public:
    enum Mode { ByName, ByAttribute, ByFormula };

    struct AttributeRow {
        QString attrName;
        QString op;       // "=", "!=", "<", ">", "contains", "starts_with"
        QVariant value;
    };

    void setMode(Mode mode) { m_mode = mode; }
    Mode mode() const { return m_mode; }

    void setNamePattern(const QString &pattern) { m_namePattern = pattern; }
    void addAttributeRow(const AttributeRow &row) { m_attrRows.append(row); }
    void clearAttributeRows() { m_attrRows.clear(); }
    void setFormula(const QString &sql) { m_formula = sql; }
    void setSearchPaths(const QStringList &paths) { m_searchPaths = paths; }
    void setMimeTypeFilter(const QString &mime) { m_mimeFilter = mime; }

    QString toSqlWhere() const;
    QStringList searchPaths() const { return m_searchPaths; }

private:
    Mode m_mode = ByName;
    QString m_namePattern;
    QList<AttributeRow> m_attrRows;
    QString m_formula;
    QStringList m_searchPaths;
    QString m_mimeFilter;
};
