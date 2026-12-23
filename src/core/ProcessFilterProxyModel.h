#pragma once

#include "ProcessInfo.h"

#include <QList>
#include <QSortFilterProxyModel>
#include <QString>

namespace procpilot {

class ProcessTableModel;

/**
 * Filtering + sorting proxy for the process table.
 *
 * Query grammar (all terms are combined with AND, case-insensitive):
 *   free text        pid / name / user / path / status substring match
 *   1337             matches PIDs containing "1337", or names/users/paths
 *   pid:1337         exact PID            (pid:13* matches PIDs starting with 13)
 *   name:chrome*     wildcard name        (trailing/embedded * supported)
 *   user:root        owning user substring
 *   path:system32    executable path substring
 *   status:suspended status name substring
 *   cmd:--port       command-line substring
 *   -name:svchost    negation (any field or free text can be negated)
 */
class ProcessFilterProxyModel : public QSortFilterProxyModel {
    Q_OBJECT

public:
    enum class Scope {
        All = 0,
        UserProcesses = 1,
        SystemProcesses = 2,
    };

    explicit ProcessFilterProxyModel(QObject *parent = nullptr);

    void setQuery(const QString &query);
    QString query() const { return m_query; }

    void setScope(Scope scope);
    Scope scope() const { return m_scope; }

    /** Optional status filter: -1 = any status, otherwise a ProcessStatus value. */
    void setStatusFilter(int status);
    int statusFilter() const { return m_statusFilter; }

    /** Pure, reusable matching logic (also exercised by unit tests). */
    static bool matches(const ProcessInfo &info, const QString &query, Scope scope);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &sourceLeft, const QModelIndex &sourceRight) const override;

private:
    struct Term {
        bool negate = false;
        QString field;   ///< empty for free-text terms
        QString value;
    };

    static QList<Term> parseQuery(const QString &query);
    static bool termMatches(const ProcessInfo &info, const Term &term);

    QString m_query;
    QList<Term> m_terms;
    Scope m_scope = Scope::All;
    int m_statusFilter = -1;
};

} // namespace procpilot
