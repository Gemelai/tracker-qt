#include "QueryPredicate.h"
#include <QRegularExpression>

QString QueryPredicate::toSqlWhere() const
{
    switch (m_mode) {
    case ByName: {
        // Convert glob pattern to SQL LIKE
        QString like = m_namePattern;
        like.replace('*', '%').replace('?', '_');
        QString where = "name LIKE '" + like + "'";
        if (!m_mimeFilter.isEmpty())
            where += " AND mime_type = '" + m_mimeFilter + "'";
        return where;
    }
    case ByAttribute: {
        QStringList conditions;
        for (auto &row : m_attrRows) {
            QString cond;
            if (row.op == "contains")
                cond = row.attrName + " LIKE '%" + row.value.toString() + "%'";
            else if (row.op == "starts_with")
                cond = row.attrName + " LIKE '" + row.value.toString() + "%'";
            else
                cond = row.attrName + " " + row.op + " '" + row.value.toString() + "'";
            conditions.append(cond);
        }
        if (!m_mimeFilter.isEmpty())
            conditions.append("mime_type = '" + m_mimeFilter + "'");
        return conditions.join(" AND ");
    }
    case ByFormula:
        return m_formula;
    }
    return {};
}
