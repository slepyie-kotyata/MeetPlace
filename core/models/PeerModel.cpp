#include "PeerModel.h"
#include <qtmetamacros.h>

PeerModel::PeerModel(QObject *parent) : QAbstractListModel(parent) {}

int PeerModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return peers.size();
};

QVariant PeerModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= peers.size()) {
        return QVariant();
    }
    const Peer &peer = peers.at(index.row());

    switch (role) {
    case PeerIdRole:
        return peer.peerId;
    case NameRole:
        return peer.name;
    case MicRole:
        return peer.isMicOn;
    case CameraRole:
        return peer.isCameraOn;
    case SpeakingRole:
        return peer.isSpeaking;
    default:
        return QVariant();
    }
};

QHash<int, QByteArray> PeerModel::roleNames() const {
    QHash<int, QByteArray> roles;

    roles[PeerIdRole] = "peerId";
    roles[NameRole] = "name";
    roles[MicRole] = "isMicOn";
    roles[CameraRole] = "isCameraOn";
    roles[SpeakingRole] = "isSpeaking";
    return roles;
};

int PeerModel::findPeer(const QString &peerId) const {
    for (int i = 0; i < peers.size(); ++i) {
        if (peers[i].peerId == peerId) {
            return i;
        }
    }
    return -1;
};

void PeerModel::addPeer(const QString &peerId, const QString &name) {
    if (findPeer(peerId) != -1) {
        return;
    }
    int row = peers.size();

    beginInsertRows(QModelIndex(), row, row);
    Peer peer;
    peer.peerId = peerId;
    peer.name = name;
    peer.isCameraOn = false;
    peer.isMicOn = false;
    peers.append(peer);
    endInsertRows();
};

void PeerModel::removePeer(const QString &peerId) {
    int row = findPeer(peerId);
    if (row == -1) {
        return;
    }

    beginRemoveRows(QModelIndex(), row, row);
    peers.removeAt(row);
    endRemoveRows();
};

void PeerModel::setPeerMic(const QString &peerId, bool micOn) {
    int row = findPeer(peerId);

    if (row == -1) {
        return;
    } else if (peers[row].isMicOn == micOn) {
        return;
    }
    peers[row].isMicOn = micOn;
    if (!micOn && peers[row].isSpeaking) {
        peers[row].isSpeaking = false;
        const auto changed = index(row);
        emit dataChanged(changed, changed, {MicRole, SpeakingRole});
    } else {
        notifyPeerChanged(row, MicRole);
    }
}

void PeerModel::setPeerSpeaking(const QString &peerId, bool speaking) {
    const int row = findPeer(peerId);
    if (row == -1)
        return;
    speaking = speaking && peers[row].isMicOn;
    if (peers[row].isSpeaking == speaking)
        return;
    peers[row].isSpeaking = speaking;
    notifyPeerChanged(row, SpeakingRole);
}

void PeerModel::setPeerCamera(const QString &peerId, bool cameraOn) {
    int row = findPeer(peerId);

    if (row == -1) {
        return;
    } else if (peers[row].isCameraOn == cameraOn) {
        return;
    } else {
        peers[row].isCameraOn = cameraOn;
        notifyPeerChanged(row, CameraRole);
    }
};

void PeerModel::notifyPeerChanged(int row, int role) {
    QModelIndex idx = index(row);
    emit dataChanged(idx, idx, {role});
};
