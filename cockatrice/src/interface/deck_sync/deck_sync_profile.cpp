#include "deck_sync_profile.h"

#include <QCryptographicHash>

DeckSyncProfile::DeckSyncProfile(const QString &_host, int _port, const QString &_username)
    : host(_host), port(_port), username(_username)
{
}

bool DeckSyncProfile::isValid() const
{
    return !host.isEmpty() && port > 0 && !username.isEmpty();
}

QString DeckSyncProfile::key() const
{
    if (!isValid()) {
        return {};
    }
    // NUL separators keep host, port and username from colliding. Lowercasing
    // is safe because DNS names and Servatrice usernames are both
    // case-insensitive.
    QByteArray blob = host.trimmed().toLower().toUtf8();
    blob.append('\0');
    blob.append(QByteArray::number(port));
    blob.append('\0');
    blob.append(username.trimmed().toLower().toUtf8());
    return QCryptographicHash::hash(blob, QCryptographicHash::Sha1).toHex();
}
