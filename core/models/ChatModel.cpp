#include "ChatModel.h"

ChatModel::ChatModel(QObject *parent) : QAbstractListModel(parent) {}

int ChatModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : messages.size();
}

QVariant ChatModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.column() != 0 || index.row() < 0 || index.row() >= messages.size()) {
        return {};
    }

    const auto &message = messages.at(index.row());
    switch (role) {
    case IdRole:
        return message.id;
    case TextRole:
        return message.text;
    case TimestampRole:
        return message.ts;
    case UsernameRole:
        return message.username;
    case IsOwnRole:
        return message.isOwn;
    default:
        return {};
    }
}

QHash<int, QByteArray> ChatModel::roleNames() const {
    return {
        {IdRole, "id"}, {TextRole, "text"}, {TimestampRole, "ts"}, {UsernameRole, "username"}, {IsOwnRole, "isOwn"}};
}

bool ChatModel::addMessage(const ChatMessage &message) {
    if (message.id.isEmpty() || messageIds.contains(message.id)) {
        return false;
    }

    const int row = messages.size();
    beginInsertRows({}, row, row);
    messages.append(message);
    messageIds.insert(message.id);
    endInsertRows();
    return true;
}

void ChatModel::clear() {
    if (messages.isEmpty()) {
        return;
    }

    beginResetModel();
    messages.clear();
    messageIds.clear();
    endResetModel();
}
