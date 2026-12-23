#include "ProcessFilterProxyModel.h"

#include "ProcessTableModel.h"

#include <QRegularExpression>

namespace procpilot {
namespace {

bool wildcardMatch(const QString &haystack, const QString &pattern)
{
    QString regexPattern = QRegularExpression::escape(pattern);
    regexPattern.replace(QLatin1String("\\*"), QLatin1String(".*"));
    const QRegularExpression re(QRegularExpression::anchoredPattern(regexPattern),
                                QRegularExpression::CaseInsensitiveOption);
    return re.match(haystack).hasMatch();
}

bool valueMatch(const QString &haystack, const QString &value, bool exactWhenNoWildcard)
{
    if (value.isEmpty()) {
        return true;
    }
    if (value.contains(QLatin1Char('*'))) {
        return wildcardMatch(haystack, value);
    }
    if (exactWhenNoWildcard) {
        return haystack.compare(value, Qt::CaseInsensitive) == 0;
    }
    return haystack.contains(value, Qt::CaseInsensitive);
}

QString commandLineOf(const ProcessInfo &info)
{
    QString commandLine = info.commandLine;
    if (commandLine.isEmpty()) {
        commandLine = info.path;
    }
    return commandLine;
}

} // namespace

ProcessFilterProxyModel::ProcessFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
}

void ProcessFilterProxyModel::setQuery(const QString &query)
{
    const QString trimmed = query.trimmed();
    if (trimmed == m_query) {
        return;
    }
    m_query = trimmed;
    m_terms = parseQuery(m_query);
    invalidateFilter();
}

void ProcessFilterProxyModel::setScope(Scope scope)
{
    if (scope == m_scope) {
        return;
    }
    m_scope = scope;
    invalidateFilter();
}

void ProcessFilterProxyModel::setStatusFilter(int status)
{
    if (status == m_statusFilter) {
        return;
    }
    m_statusFilter = status;
    invalidateFilter();
}

QList<ProcessFilterProxyModel::Term> ProcessFilterProxyModel::parseQuery(const QString &query)
{
    static const QStringList fields = {
        QStringLiteral("pid"), QStringLiteral("ppid"), QStringLiteral("name"),
        QStringLiteral("user"), QStringLiteral("path"), QStringLiteral("status"),
        QStringLiteral("cmd"),
    };

    QList<Term> terms;
    const QStringList rawTerms = query.split(QRegularExpression(QStringLiteral("\\s+")),
                                              Qt::SkipEmptyParts);
    for (QString raw : rawTerms) {
        Term term;
        if (raw.size() > 1 && raw.startsWith(QLatin1Char('-'))) {
            term.negate = true;
            raw.remove(0, 1);
        }
        const int colon = raw.indexOf(QLatin1Char(':'));
        if (colon > 0) {
            const QString candidateField = raw.left(colon).toLower();
            const QString candidateValue = raw.mid(colon + 1);
            if (fields.contains(candidateField) && !candidateValue.isEmpty()) {
                term.field = candidateField;
                term.value = candidateValue;
                terms.append(term);
                continue;
            }
        }
        term.field.clear();
        term.value = raw;
        if (!term.value.isEmpty()) {
            terms.append(term);
        }
    }
    return terms;
}

bool ProcessFilterProxyModel::termMatches(const ProcessInfo &info, const Term &term)
{
    const QString &value = term.value;
    bool result = false;

    if (term.field == QLatin1String("pid")) {
        result = valueMatch(QString::number(info.pid), value, true);
    } else if (term.field == QLatin1String("ppid")) {
        result = valueMatch(QString::number(info.ppid), value, true);
    } else if (term.field == QLatin1String("name")) {
        result = valueMatch(info.name, value, false);
    } else if (term.field == QLatin1String("user")) {
        result = valueMatch(info.user, value, false);
    } else if (term.field == QLatin1String("path")) {
        result = valueMatch(info.path, value, false);
    } else if (term.field == QLatin1String("status")) {
        result = valueMatch(statusToString(info.status), value, false);
    } else if (term.field == QLatin1String("cmd")) {
        result = valueMatch(commandLineOf(info), value, false);
    } else {
        // Free text: matches the PID, name, user, path or status.
        const QString pid = QString::number(info.pid);
        if (value.contains(QLatin1Char('*'))) {
            result = wildcardMatch(pid, value) || wildcardMatch(info.name, value)
                     || wildcardMatch(info.user, value) || wildcardMatch(info.path, value)
                     || wildcardMatch(statusToString(info.status), value);
        } else {
            result = pid.contains(value, Qt::CaseInsensitive)
                     || info.name.contains(value, Qt::CaseInsensitive)
                     || info.user.contains(value, Qt::CaseInsensitive)
                     || info.path.contains(value, Qt::CaseInsensitive)
                     || statusToString(info.status).contains(value, Qt::CaseInsensitive);
        }
    }

    return term.negate ? !result : result;
}

bool ProcessFilterProxyModel::matches(const ProcessInfo &info, const QString &query, Scope scope)
{
    if (scope == Scope::UserProcesses && info.system) {
        return false;
    }
    if (scope == Scope::SystemProcesses && !info.system) {
        return false;
    }
    const QList<Term> terms = parseQuery(query.trimmed());
    for (const Term &term : terms) {
        if (!termMatches(info, term)) {
            return false;
        }
    }
    return true;
}

bool ProcessFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    Q_UNUSED(sourceParent);
    const auto *model = qobject_cast<const ProcessTableModel *>(sourceModel());
    if (!model) {
        return false;
    }
    const ProcessInfo *info = model->infoAt(sourceRow);
    if (!info) {
        return false;
    }
    if (m_statusFilter >= 0 && static_cast<int>(info->status) != m_statusFilter) {
        return false;
    }
    return matches(*info, m_query, m_scope);
}

bool ProcessFilterProxyModel::lessThan(const QModelIndex &sourceLeft,
                                       const QModelIndex &sourceRight) const
{
    const int column = sourceLeft.column();
    if (column != sourceRight.column()) {
        return sourceLeft.column() < sourceRight.column();
    }

    switch (column) {
    case ProcessTableModel::PidColumn:
        return sourceLeft.data(PidRole).toLongLong() < sourceRight.data(PidRole).toLongLong();
    case ProcessTableModel::CpuColumn:
        return sourceLeft.data(CpuRole).toDouble() < sourceRight.data(CpuRole).toDouble();
    case ProcessTableModel::MemoryColumn:
        return sourceLeft.data(MemoryRole).toULongLong() < sourceRight.data(MemoryRole).toULongLong();
    case ProcessTableModel::ThreadsColumn:
        return sourceLeft.data(ThreadsRole).toInt() < sourceRight.data(ThreadsRole).toInt();
    case ProcessTableModel::NameColumn:
        return QString::compare(sourceLeft.data(NameRole).toString(),
                                sourceRight.data(NameRole).toString(), Qt::CaseInsensitive) < 0;
    case ProcessTableModel::UserColumn:
        return QString::compare(sourceLeft.data(UserRole).toString(),
                                sourceRight.data(UserRole).toString(), Qt::CaseInsensitive) < 0;
    case ProcessTableModel::StatusColumn:
        return QString::compare(sourceLeft.data(StatusTextRole).toString(),
                                sourceRight.data(StatusTextRole).toString(), Qt::CaseInsensitive) < 0;
    case ProcessTableModel::PathColumn:
        return QString::compare(sourceLeft.data(PathRole).toString(),
                                sourceRight.data(PathRole).toString(), Qt::CaseInsensitive) < 0;
    default:
        break;
    }
    return false;
}

} // namespace procpilot
