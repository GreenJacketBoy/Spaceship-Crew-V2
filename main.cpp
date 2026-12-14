#include "engineering_interaction.hpp"
#include "game_state.hpp"
#include "medical_interaction.hpp"
#include "room.hpp"
#include "room_type.hpp"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QAbstractListModel>
#include <cassert>
#include <cstddef>
#include <memory>
#include <optional>
#include <qobject.h>
#include <qqmlcontext.h>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    auto room1 = std::unique_ptr<Room>(new Room( "Mega Room 1 yolo yolo yolo yolo yolo", 1, 1, 1, RoomTypeEnum::QUARTER, {}));
    auto room2 = std::unique_ptr<Room>(new Room( "Mega Room 2 yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo yolo", 1, 1, 1, RoomTypeEnum::QUARTER, {}));
    auto room3 = std::unique_ptr<Room>(new Room( "Mega Room 3", 1, 1, 1, RoomTypeEnum::QUARTER, {}));
    auto room4 = std::unique_ptr<Room>(new Room( "Mega Room 4", 1, 1, 1, RoomTypeEnum::QUARTER, {}));
    auto room5 = std::unique_ptr<Room>(new Room( "Mega Room 5", 1, 1, 1, RoomTypeEnum::QUARTER, {}));
    std::map<size_t, std::unique_ptr<Room>> idToRoom_map;
    idToRoom_map.insert({room1->getId(), std::move(room1)});
    idToRoom_map.insert({room2->getId(), std::move(room2)});
    idToRoom_map.insert({room3->getId(), std::move(room3)});
    idToRoom_map.insert({room4->getId(), std::move(room4)});
    idToRoom_map.insert({room5->getId(), std::move(room5)});

    GameState *gameState = &GameState::getInstance();

    gameState->triggerSubscriptions();
    gameState->getSpaceShip().get()->value().getRoomMap().swap(idToRoom_map);

    auto crewMemberId = gameState->getEventManager()->getCreateCrewMemberEvent().createCrewMember("James", "Pilot", 0, {});
    assert(crewMemberId);
    gameState->getInteractionManager()->addInteraction(std::make_unique<EngineeringInteraction>(0, 0, 7, EngineeringDetail::UNSPECIFIED));
    gameState->getInteractionManager()->tick();
    gameState->getInteractionManager()->tick();

    engine.rootContext()->setContextProperty("roomListModel", gameState->getRoomListModel().get());
    engine.rootContext()->setContextProperty("crewListModel", gameState->getCrewListModel().get());
    engine.rootContext()->setContextProperty("roomTypeModel", gameState->getRoomTypeModel().get());
    engine.rootContext()->setContextProperty("addAdjacentRoomModel", gameState->getAddAdjacentRoomModel().get());
    engine.rootContext()->setContextProperty("adjacentRoomsListCreateRoomModel", gameState->getAdjacentRoomsListCreateRoomModel().get());
    engine.rootContext()->setContextProperty("addSkillModel", gameState->getAddSkillModel().get());
    engine.rootContext()->setContextProperty("skillsListCreateCrewMemberModel", gameState->getSkillsListCreateCrewMemberModel().get());
    engine.rootContext()->setContextProperty("adjacentRoomListRoomDetailsModel", gameState->getAdjacentRoomListRoomDetailsModel().get());
    engine.rootContext()->setContextProperty("currentRoomModel", gameState->getCurrentRoomModel().get());
    engine.rootContext()->setContextProperty("crewMemberInRoomDetailsModel", gameState->getCrewMemberInRoomDetailsModel().get());
    engine.rootContext()->setContextProperty("nextImmediateRoomsCrewMemberDetailsModel", gameState->getNextImmediateRoomsCrewMemberDetailsModel().get());
    engine.rootContext()->setContextProperty("skillsCrewMemberDetailsModel", gameState->getSkillsCrewMemberDetailsModel().get());
    engine.rootContext()->setContextProperty("editCurrentRoomModel", gameState->getEditCurrentRoomModel().get());
    engine.rootContext()->setContextProperty("editRoomTypeModel", gameState->getEditRoomTypeModel().get());
    engine.rootContext()->setContextProperty("statusCrewMemberDetailsModel", gameState->getStatusCrewMemberDetailsModel().get());
    engine.rootContext()->setContextProperty("statusRoomDetailsModel", gameState->getStatusRoomDetailsModel().get());
    engine.rootContext()->setContextProperty("infoRoomDetailsMap", gameState->getInfoRoomDetailsMap().get());
    engine.rootContext()->setContextProperty("infoCrewMemberDetailsMap", gameState->getInfoCrewMemberDetailsMap().get());
    engine.rootContext()->setContextProperty("selectedEntitiesMap", gameState->getSelectedEntitiesMap().get());
    engine.rootContext()->setContextProperty("editInfoCrewMemberDetailsMap", gameState->getEditInfoCrewMemberDetailsMap().get());
    engine.rootContext()->setContextProperty("editInfoRoomDetailsMap", gameState->getEditInfoRoomDetailsMap().get());
    engine.rootContext()->setContextProperty("crewMemberDetailsAddSkillMap", gameState->getCrewMemberDetailsAddSkillMap().get());
    engine.rootContext()->setContextProperty("roomDetailsEditAdjacentRoomsMap", gameState->getRoomDetailsEditAdjacentRoomsMap().get());
    engine.rootContext()->setContextProperty("createRoomEvent", &gameState->getEventManager().get()->getCreateRoomEvent());
    engine.rootContext()->setContextProperty("createCrewMemberEvent", &gameState->getEventManager().get()->getCreateCrewMemberEvent());
    engine.rootContext()->setContextProperty("roomSelectedEvent", &gameState->getEventManager().get()->getRoomSelectedEvent());
    engine.rootContext()->setContextProperty("crewMemberSelectedEvent", &gameState->getEventManager().get()->getCrewMemberSelectedEvent());
    engine.rootContext()->setContextProperty("crewMemberDeletedEvent", &gameState->getEventManager().get()->getCrewMemberDeletedEvent());
    engine.rootContext()->setContextProperty("roomDeletedEvent", &gameState->getEventManager().get()->getRoomDeletedEvent());
    engine.load(QUrl(QStringLiteral("qrc:/qml/main/main.qml")));

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
