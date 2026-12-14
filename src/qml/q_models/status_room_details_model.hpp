#ifndef STATUS_ROOM_DETAILS_MODEL_HPP
#define STATUS_ROOM_DETAILS_MODEL_HPP

#include "room_selected_event.hpp"
#include "room_status_updated_event.hpp"
#include <cstddef>
#include <QAbstractListModel>
#include <qhashfunctions.h>
#include <qnamespace.h>
#include <qvariant.h>

class StatusRoomDetailsModel : public QAbstractListModel, public RoomSelectedSubscriber, public RoomStatusUpdatedSubscriber {
public:
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    QHash<int, QByteArray> roleNames() const override;

    void handleRoomSelected(size_t &crewMemberId) override;

    void handleRoomStatusUpdated(RoomStatusUpdatedPayload &payload) override;

    void triggerSubscriptions();

private:
    enum ModelRoles {
        StatusRole = Qt::UserRole + 1,
    };
};

#endif // !STATUS_ROOM_DETAILS_MODEL_HPP
