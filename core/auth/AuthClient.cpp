#include "auth/AuthClient.h"

#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>

namespace {
constexpr auto tokenKey = "auth/sessionToken";
QByteArray credentialsJson(const QString &email, const QString &password) {
    return QJsonDocument(QJsonObject{{QStringLiteral("email"), email}, {QStringLiteral("password"), password}})
        .toJson(QJsonDocument::Compact);
};

bool requestSucceeded(QNetworkReply *reply) {
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    return reply->error() == QNetworkReply::NoError && status >= 200 && status < 300;
};
} // namespace

AuthClient::AuthClient(const Configuration &configuration, QObject *parent)
    : QObject(parent), configuration(configuration), networkManager(new QNetworkAccessManager(this)),
      settings(configuration.settingsFilePath.isEmpty()
                   ? new QSettings(this)
                   : new QSettings(configuration.settingsFilePath, QSettings::IniFormat, this)) {};

AuthClient::State AuthClient::state() const {
    return currentState;
};

bool AuthClient::busy() const {
    return currentState != SignedOut && currentState != Authenticated;
};

bool AuthClient::authenticated() const {
    return currentState == Authenticated;
};

QString AuthClient::userId() const {
    return profile.id;
};

QString AuthClient::email() const {
    return profile.email;
};

QString AuthClient::username() const {
    return profile.username;
};

QString AuthClient::sessionToken() const {
    return authenticated() ? token : QString();
};

void AuthClient::setState(State state) {
    if (currentState == state) {
        return;
    }
    currentState = state;
    emit stateChanged();
};

void AuthClient::setProfile(const UserProfile &newProfile) {
    if (profile.id == newProfile.id && profile.email == newProfile.email && profile.username == newProfile.username) {
        return;
    }
    profile = newProfile;
    emit profileChanged();
};

void AuthClient::cancelActiveRequest() {
    if (!activeReply) {
        return;
    }

    auto *reply = activeReply.data();
    activeReply.clear();
    reply->disconnect(this);
    reply->abort();
    reply->deleteLater();
};

QUrl AuthClient::apiUrl(const QString &path) const {
    QUrl url = configuration.baseUrl;
    QString basePath = url.path();
    while (basePath.endsWith('/')) {
        basePath.chop(1);
    }

    url.setPath(basePath + path);
    return url;
}

QNetworkReply *AuthClient::sendRequest(const QString &path, bool post, const QByteArray &body, const QString &bearer) {
    QNetworkRequest request(apiUrl(path));
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(configuration.requestTimeoutMs);

    if (!bearer.isEmpty()) {
        request.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + bearer.toUtf8());
    }
    if (post) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    }

    QNetworkReply *reply = post ? networkManager->post(request, body) : networkManager->get(request);
    activeReply = reply;
    return reply;
};

void AuthClient::registerUser(const QString &email, const QString &password) {
    if (busy() || authenticated()) {
        return;
    }
    setState(Registering);

    auto *reply = sendRequest("/auth/register", true, credentialsJson(email, password));
    connect(reply, &QNetworkReply::finished, this, [this, reply, email, password]() {
        if (activeReply == reply) {
            activeReply.clear();
        }
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool success = requestSucceeded(reply);
        reply->deleteLater();

        if (success) {
            setState(LoggingIn);
            startLogin(email, password, true);
            return;
        }
        qWarning() << "Registration failed:" << status << reply->error() << reply->errorString();
        setState(SignedOut);

        if (status == 409 || status == 400) {
            emit errorOccurred("registration_error", status == 409 ? tr("Аккаунт уже существует.")
                                                                   : tr("Проверьте правильность почты и пароля."));
        } else if (status == 0) {
            emit errorOccurred("network_error",
                               tr("Не удалось подключиться к серверу. Проверьте интернет-соединение."));
        } else {
            emit errorOccurred("server_error", tr("Внутренняя ошибка сервера."));
        }
    });
};

void AuthClient::login(const QString &email, const QString &password) {
    if (busy() || authenticated()) {
        return;
    }
    setState(LoggingIn);
    startLogin(email, password, false);
};

void AuthClient::startLogin(const QString &email, const QString &password, bool afterRegistration) {
    auto *reply = sendRequest("/auth/login", true, credentialsJson(email, password));
    connect(reply, &QNetworkReply::finished, this, [this, reply, afterRegistration]() {
        if (activeReply == reply) {
            activeReply.clear();
        }
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

        const bool success = requestSucceeded(reply);
        const auto document = QJsonDocument::fromJson(reply->readAll());
        const auto object = document.object();
        reply->deleteLater();

        if (success) {
            const QString newToken = object.value("token").toString();
            const auto user = object.value("user").toObject();
            if (!document.isObject() || newToken.isEmpty() || user.isEmpty()) {
                qWarning() << "Invalid login response: missing token or user object";
                setState(SignedOut);
                emit errorOccurred("server_error", tr("Внутренняя ошибка сервера."));
                return;
            }
            token = newToken;
            settings->setValue(tokenKey, token);
            settings->sync();

            setProfile(
                {user.value("id").toString(), user.value("email").toString(), user.value("username").toString()});
            setState(Authenticated);
            return;
        }
        qWarning() << "Login failed:" << status << reply->error() << reply->errorString();
        setState(SignedOut);

        if (status == 401) {
            emit errorOccurred("auth_error", afterRegistration ? tr("Аккаунт создан. Попробуйте войти снова.")
                                                               : tr("Неверная почта или пароль."));
        } else if (status == 0) {
            emit errorOccurred("network_error",
                               tr("Не удалось подключиться к серверу. Проверьте интернет-соединение."));
        } else {
            emit errorOccurred("server_error", tr("Внутренняя ошибка сервера."));
        }
    });
};

void AuthClient::restoreSession() {
    if (busy() || authenticated()) {
        return;
    }
    settings->sync();
    const QString savedToken = settings->value(tokenKey).toString();

    if (savedToken.isEmpty()) {
        setState(SignedOut);
        return;
    }
    setState(Restoring);
    auto *reply = sendRequest("/auth/me", false, {}, savedToken);

    connect(reply, &QNetworkReply::finished, this, [this, reply, savedToken]() {
        if (activeReply == reply) {
            activeReply.clear();
        }
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool success = requestSucceeded(reply);
        const auto document = QJsonDocument::fromJson(reply->readAll());

        reply->deleteLater();

        if (success) {
            if (!document.isObject()) {
                qWarning() << "Invalid session restore response: expected user object";
                setState(SignedOut);
                emit errorOccurred("server_error", tr("Внутренняя ошибка сервера."));
                return;
            }
            const auto user = document.object();
            token = savedToken;

            setProfile(
                {user.value("id").toString(), user.value("email").toString(), user.value("username").toString()});
            setState(Authenticated);
            return;
        }
        qWarning() << "Session restore failed:" << status << reply->error() << reply->errorString();
        setState(SignedOut);

        if (status == 401) {
            settings->remove(tokenKey);
            settings->sync();
            emit errorOccurred("auth_error", tr("Срок действия сессии истёк. Войдите снова."));
        } else if (status == 0) {
            emit errorOccurred("network_error",
                               tr("Не удалось подключиться к серверу. Проверьте интернет-соединение."));
        } else {
            emit errorOccurred("server_error", tr("Внутренняя ошибка сервера."));
        }
    });
};

void AuthClient::logout() {
    if (currentState == LoggingOut) {
        return;
    }

    cancelActiveRequest();
    const QString logoutToken = token.isEmpty() ? settings->value(tokenKey).toString() : token;
    setState(LoggingOut);
    emit sessionEnding();

    token.clear();
    settings->remove(tokenKey);
    settings->sync();
    setProfile({});

    if (logoutToken.isEmpty()) {
        setState(SignedOut);
        return;
    }
    auto *reply = sendRequest("/auth/logout", true, {}, logoutToken);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (activeReply == reply) {
            activeReply.clear();
        }
        reply->deleteLater();
        setState(SignedOut);
    });
};
