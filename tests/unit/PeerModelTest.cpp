#include <QtTest>

#include "models/PeerModel.h"

class PeerModelTest : public QObject
{
    Q_OBJECT

private slots:
    void addPeerExposesRoles()
    {
        PeerModel model;
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);

        model.addPeer(QStringLiteral("peer-1"), QStringLiteral("Alice"));

        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(inserted.count(), 1);
        const QModelIndex peer = model.index(0);
        QCOMPARE(model.data(peer, PeerModel::PeerIdRole).toString(), QStringLiteral("peer-1"));
        QCOMPARE(model.data(peer, PeerModel::NameRole).toString(), QStringLiteral("Alice"));
        QCOMPARE(model.data(peer, PeerModel::MicRole).toBool(), false);
        QCOMPARE(model.data(peer, PeerModel::CameraRole).toBool(), false);
    }

    void duplicatePeerIsIgnored()
    {
        PeerModel model;
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);

        model.addPeer(QStringLiteral("peer-1"), QStringLiteral("Alice"));
        model.addPeer(QStringLiteral("peer-1"), QStringLiteral("Alice Again"));

        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(inserted.count(), 1);
    }

    void mediaChangesEmitDataChanged()
    {
        PeerModel model;
        model.addPeer(QStringLiteral("peer-1"), QStringLiteral("Alice"));
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);

        model.setPeerMic(QStringLiteral("peer-1"), true);
        model.setPeerCamera(QStringLiteral("peer-1"), true);

        QCOMPARE(changed.count(), 2);
        QCOMPARE(model.data(model.index(0), PeerModel::MicRole).toBool(), true);
        QCOMPARE(model.data(model.index(0), PeerModel::CameraRole).toBool(), true);
    }

    void removePeerUpdatesRows()
    {
        PeerModel model;
        model.addPeer(QStringLiteral("peer-1"), QStringLiteral("Alice"));
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);

        model.removePeer(QStringLiteral("peer-1"));

        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(removed.count(), 1);
    }
};

QTEST_GUILESS_MAIN(PeerModelTest)
#include "PeerModelTest.moc"
