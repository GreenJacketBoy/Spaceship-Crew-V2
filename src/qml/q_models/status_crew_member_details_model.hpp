#ifndef STATUS_CREW_MEMBER_DETAILS_MODEL_HPP
#define STATUS_CREW_MEMBER_DETAILS_MODEL_HPP

#include "crew_member_selected_event.hpp"
#include "crew_member_status_updated_event.hpp"
#include <cstddef>
#include <QAbstractListModel>
#include <qhashfunctions.h>
#include <qnamespace.h>
#include <qvariant.h>

class StatusCrewMemberDetailsModel : public QAbstractListModel, public CrewMemberSelectedSubscriber, public CrewMemberStatusUpdatedSubscriber {
public:
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    QHash<int, QByteArray> roleNames() const override;

    void handleCrewMemberSelected(size_t &crewMemberId) override;

    void handleCrewMemberStatusUpdated(CrewMemberStatusUpdatedPayload &payload) override;

    void triggerSubscriptions();

private:
    enum ModelRoles {
        StatusRole = Qt::UserRole + 1,
    };
};

#endif // !STATUS_CREW_MEMBER_DETAILS_MODEL_HPP
