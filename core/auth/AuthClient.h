#ifndef AUTHCLIENT_H
#define AUTHCLIENT_H
#include <QObject>
#include <QPointer>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;
class QSettings;
struct UserProfile {
    QString id;
    QString email;
    QString username;
};

class AuthClient : public QObject {
    Q_OBJECT
  public:
    enum State { SignedOut, Restoring, Registering, LoggingIn, Authenticated, LoggingOut };
    Q_ENUM(State)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool authenticated READ authenticated NOTIFY stateChanged)
    Q_PROPERTY(QString userId READ userId NOTIFY profileChanged)
    Q_PROPERTY(QString email READ email NOTIFY profileChanged)
    Q_PROPERTY(QString username READ username NOTIFY profileChanged)
    struct Configuration {
        QUrl baseUrl;
        int requestTimeoutMs = 10000;
        QString settingsFilePath;
    };
    explicit AuthClient(const Configuration &configuration, QObject *parent = nullptr);
    State state() const;
    bool busy() const;
    bool authenticated() const;
    QString userId() const;
    QString email() const;
    QString username() const;
    QString sessionToken() const;
    QUrl apiUrl(const QString &path) const;
    Q_INVOKABLE void registerUser(const QString &email, const QString &password);
    Q_INVOKABLE void login(const QString &email, const QString &password);
    Q_INVOKABLE void restoreSession();
    Q_INVOKABLE void logout();
  signals:
    void stateChanged();
    void profileChanged();
    void errorOccurred(const QString &code, const QString &message);
    void sessionEnding();

  private:
    void setState(State state);
    void setProfile(const UserProfile &profile);
    void cancelActiveRequest();
    QNetworkReply *sendRequest(const QString &path, bool post, const QByteArray &body = {}, const QString &bearer = {});
    void startLogin(const QString &email, const QString &password, bool afterRegistration);
    Configuration configuration;
    QNetworkAccessManager *networkManager;
    QSettings *settings;
    QPointer<QNetworkReply> activeReply;
    State currentState = SignedOut;
    UserProfile profile;
    QString token;
};
#endif
