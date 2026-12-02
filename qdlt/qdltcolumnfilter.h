// SPDX-License-Identifier: MPL-2.0
#ifndef QDLTCOLUMNFILTER_H
#define QDLTCOLUMNFILTER_H

#include <QMap>
#include <QSet>
#include <QString>
#include "fieldnames.h"
#include "qdltmsg.h"

// Value-based column constraints: OR within a column, AND between columns.
// An absent column means all values; a present empty set means no values.
class QDltColumnFilter
{
public:
    QMap<int, QSet<QString>> selections;

    static QString value(const QDltMsg &msg, int column)
    {
        switch (column) {
        case FieldNames::Index: return QString::number(msg.getIndex());
        case FieldNames::Time:
            return msg.getTimeString() + '.' + QString::number(msg.getMicroseconds()).rightJustified(6, '0');
        case FieldNames::TimeStamp:
            return QString::number(msg.getTimestamp() / 10000) + '.' +
                   QString::number(msg.getTimestamp() % 10000).rightJustified(4, '0');
        case FieldNames::Counter: return QString::number(msg.getMessageCounter());
        case FieldNames::EcuId: return msg.getEcuid();
        case FieldNames::AppId: return msg.getApid();
        case FieldNames::ContextId: return msg.getCtid();
        case FieldNames::SessionId: return QString::number(msg.getSessionid());
        case FieldNames::Type: return msg.getTypeString();
        case FieldNames::Subtype: return msg.getSubtypeString();
        case FieldNames::Mode: return msg.getModeString();
        case FieldNames::MessageId: return QString::number(msg.getMessageId());
        case FieldNames::ArgCount: return QString::number(msg.getNumberOfArguments());
        case FieldNames::Payload: return msg.toStringPayload().simplified().remove(QChar::Null);
        default:
            if (column >= FieldNames::Arg0) {
                QDltArgument argument;
                if (msg.getArgument(column - FieldNames::Arg0, argument))
                    return argument.toString();
                return QStringLiteral(" - ");
            }
            return QString();
        }
    }

    bool matches(const QDltMsg &msg) const
    {
        for (auto it = selections.cbegin(); it != selections.cend(); ++it)
            if (!it.value().contains(value(msg, it.key())))
                return false;
        return true;
    }
};
#endif
