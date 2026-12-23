#ifndef CHATMODEL_H
#define CHATMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QSet>
#include <QString>

struct ChatMessage {
    QString id;
    QString text;
    qint64 ts = 0;
    QString username;
    bool isOwn = false;
};

class ChatModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum ChatRoles {
        IdRole = Qt::UserRole + 1,
        TextRole,
        TimestampRole,
        UsernameRole,
        IsOwnRole
    };
    ChatModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool addMessage(const ChatMessage &message);
    void clear();
private:
    QList<ChatMessage> messages;
    QSet<QString> messageIds;
};
#endif