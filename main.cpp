#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QDialog>
#include <QDialogButtonBox>
#include <QCloseEvent>
#include <QInputDialog>
#include <QTime>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QDateTimeEdit>
#include <QDateEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QMessageBox>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QSaveFile>
#include <QSplitter>
#include <QFrame>
#include <QListWidget>
#include <QGroupBox>
#include <QDateTime>
#include <QSet>
#include <QUuid>
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QScrollArea>
#include <QStatusBar>
#include <QMenuBar>
#include <QAction>
#include <QMap>
#include <QStringList>
#include <algorithm>
#include <functional>

namespace {

QString makeId() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString dateTimeText(const QDateTime &value) {
    return value.toString("dd.MM.yyyy HH:mm");
}

QDateTime readDateTime(const QJsonValue &value, const QDateTime &fallback = QDateTime::currentDateTime()) {
    const QDateTime parsed = QDateTime::fromString(value.toString(), Qt::ISODate);
    return parsed.isValid() ? parsed : fallback;
}

QJsonArray stringsToJson(const QStringList &values) {
    QJsonArray result;
    for (const QString &value : values) result.append(value);
    return result;
}

QStringList stringsFromJson(const QJsonValue &value) {
    QStringList result;
    for (const QJsonValue &item : value.toArray()) result.append(item.toString());
    return result;
}

QString statusText(bool value, const QString &yesText = "Да", const QString &noText = "Нет") {
    return value ? yesText : noText;
}

struct Site {
    QString id, name, description;
};

struct Room {
    QString id, siteId, name, description;
};

struct Equipment {
    QString id, name, description;
    bool broken = false;
};

struct Organizer {
    QString id, name, phone, comment;
};

struct Booking {
    QString id, resourceType, resourceId, organizerId, comment;
    QDateTime start, end;
    bool closed = false;
};

struct Volunteer {
    QString id, fullName, phone, comment;
};

struct VolunteerPosition {
    QString id, name, description;
};

struct Shift {
    QString id, name, siteId, roomId, description;
    QDateTime start, end;
    QStringList positionIds;
};

struct AssignmentLine {
    QString positionId;
    QStringList volunteerIds;
};

struct Assignment {
    QString id, shiftId;
    QList<AssignmentLine> lines;
};

struct WorkType {
    QString id, name;
};

struct Employee {
    QString id, fullName, phone;
};

struct HelpRequest {
    QString id, status, workTypeId, siteId, roomId;
    QString responsibleType, responsibleId, description;
    QDateTime created, expected;
    bool urgent = false;
    bool done = false;
};

struct LostItem {
    QString id, name, roomId, description, status, returnedTo;
    QDateTime foundAt, returnedAt;
};

class DataStore {
public:
    QList<Site> sites;
    QList<Room> rooms;
    QList<Equipment> equipment;
    QList<Organizer> organizers;
    QList<Booking> bookings;
    QList<Volunteer> volunteers;
    QList<VolunteerPosition> positions;
    QList<Shift> shifts;
    QList<Assignment> assignments;
    QList<WorkType> workTypes;
    QList<Employee> employees;
    QList<HelpRequest> helpRequests;
    QList<LostItem> lostItems;

    QString filePath() const {
        const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(base);
        return base + "/organizer_data.json";
    }

    bool load() {
        QFile file(filePath());
        if (!file.exists() || !file.open(QIODevice::ReadOnly)) return false;
        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
        file.close();
        if (error.error != QJsonParseError::NoError || !document.isObject()) return false;
        const QJsonObject root = document.object();

        for (const QJsonValue &value : root.value("sites").toArray()) {
            const QJsonObject o = value.toObject();
            sites.append({o.value("id").toString(), o.value("name").toString(), o.value("description").toString()});
        }
        for (const QJsonValue &value : root.value("rooms").toArray()) {
            const QJsonObject o = value.toObject();
            rooms.append({o.value("id").toString(), o.value("siteId").toString(), o.value("name").toString(), o.value("description").toString()});
        }
        for (const QJsonValue &value : root.value("equipment").toArray()) {
            const QJsonObject o = value.toObject();
            equipment.append({o.value("id").toString(), o.value("name").toString(), o.value("description").toString(), o.value("broken").toBool()});
        }
        for (const QJsonValue &value : root.value("organizers").toArray()) {
            const QJsonObject o = value.toObject();
            organizers.append({o.value("id").toString(), o.value("name").toString(), o.value("phone").toString(), o.value("comment").toString()});
        }
        for (const QJsonValue &value : root.value("bookings").toArray()) {
            const QJsonObject o = value.toObject();
            Booking item;
            item.id = o.value("id").toString(); item.resourceType = o.value("resourceType").toString();
            item.resourceId = o.value("resourceId").toString(); item.organizerId = o.value("organizerId").toString();
            item.comment = o.value("comment").toString(); item.start = readDateTime(o.value("start"));
            item.end = readDateTime(o.value("end")); item.closed = o.value("closed").toBool();
            bookings.append(item);
        }
        for (const QJsonValue &value : root.value("volunteers").toArray()) {
            const QJsonObject o = value.toObject();
            volunteers.append({o.value("id").toString(), o.value("fullName").toString(), o.value("phone").toString(), o.value("comment").toString()});
        }
        for (const QJsonValue &value : root.value("positions").toArray()) {
            const QJsonObject o = value.toObject();
            positions.append({o.value("id").toString(), o.value("name").toString(), o.value("description").toString()});
        }
        for (const QJsonValue &value : root.value("shifts").toArray()) {
            const QJsonObject o = value.toObject();
            Shift item;
            item.id = o.value("id").toString(); item.name = o.value("name").toString();
            item.siteId = o.value("siteId").toString(); item.roomId = o.value("roomId").toString();
            item.description = o.value("description").toString(); item.start = readDateTime(o.value("start"));
            item.end = readDateTime(o.value("end")); item.positionIds = stringsFromJson(o.value("positionIds"));
            shifts.append(item);
        }
        for (const QJsonValue &value : root.value("assignments").toArray()) {
            const QJsonObject o = value.toObject();
            Assignment item; item.id = o.value("id").toString(); item.shiftId = o.value("shiftId").toString();
            for (const QJsonValue &lineValue : o.value("lines").toArray()) {
                const QJsonObject lineObject = lineValue.toObject();
                item.lines.append({lineObject.value("positionId").toString(), stringsFromJson(lineObject.value("volunteerIds"))});
            }
            assignments.append(item);
        }
        for (const QJsonValue &value : root.value("workTypes").toArray()) {
            const QJsonObject o = value.toObject(); workTypes.append({o.value("id").toString(), o.value("name").toString()});
        }
        for (const QJsonValue &value : root.value("employees").toArray()) {
            const QJsonObject o = value.toObject(); employees.append({o.value("id").toString(), o.value("fullName").toString(), o.value("phone").toString()});
        }
        for (const QJsonValue &value : root.value("helpRequests").toArray()) {
            const QJsonObject o = value.toObject(); HelpRequest item;
            item.id = o.value("id").toString(); item.status = o.value("status").toString();
            item.workTypeId = o.value("workTypeId").toString(); item.siteId = o.value("siteId").toString();
            item.roomId = o.value("roomId").toString(); item.responsibleType = o.value("responsibleType").toString();
            item.responsibleId = o.value("responsibleId").toString(); item.description = o.value("description").toString();
            item.created = readDateTime(o.value("created")); item.expected = readDateTime(o.value("expected"));
            item.urgent = o.value("urgent").toBool(); item.done = o.value("done").toBool(); helpRequests.append(item);
        }
        for (const QJsonValue &value : root.value("lostItems").toArray()) {
            const QJsonObject o = value.toObject(); LostItem item;
            item.id = o.value("id").toString(); item.name = o.value("name").toString(); item.roomId = o.value("roomId").toString();
            item.description = o.value("description").toString(); item.status = o.value("status").toString();
            item.returnedTo = o.value("returnedTo").toString(); item.foundAt = readDateTime(o.value("foundAt"));
            item.returnedAt = readDateTime(o.value("returnedAt"), QDateTime()); lostItems.append(item);
        }
        return true;
    }

    bool save() const {
        QJsonObject root;
        QJsonArray array;
        for (const Site &item : sites) array.append(QJsonObject{{"id", item.id}, {"name", item.name}, {"description", item.description}});
        root.insert("sites", array); array = QJsonArray();
        for (const Room &item : rooms) array.append(QJsonObject{{"id", item.id}, {"siteId", item.siteId}, {"name", item.name}, {"description", item.description}});
        root.insert("rooms", array); array = QJsonArray();
        for (const Equipment &item : equipment) array.append(QJsonObject{{"id", item.id}, {"name", item.name}, {"description", item.description}, {"broken", item.broken}});
        root.insert("equipment", array); array = QJsonArray();
        for (const Organizer &item : organizers) array.append(QJsonObject{{"id", item.id}, {"name", item.name}, {"phone", item.phone}, {"comment", item.comment}});
        root.insert("organizers", array); array = QJsonArray();
        for (const Booking &item : bookings) array.append(QJsonObject{{"id", item.id}, {"resourceType", item.resourceType}, {"resourceId", item.resourceId}, {"organizerId", item.organizerId}, {"comment", item.comment}, {"start", item.start.toString(Qt::ISODate)}, {"end", item.end.toString(Qt::ISODate)}, {"closed", item.closed}});
        root.insert("bookings", array); array = QJsonArray();
        for (const Volunteer &item : volunteers) array.append(QJsonObject{{"id", item.id}, {"fullName", item.fullName}, {"phone", item.phone}, {"comment", item.comment}});
        root.insert("volunteers", array); array = QJsonArray();
        for (const VolunteerPosition &item : positions) array.append(QJsonObject{{"id", item.id}, {"name", item.name}, {"description", item.description}});
        root.insert("positions", array); array = QJsonArray();
        for (const Shift &item : shifts) array.append(QJsonObject{{"id", item.id}, {"name", item.name}, {"siteId", item.siteId}, {"roomId", item.roomId}, {"description", item.description}, {"start", item.start.toString(Qt::ISODate)}, {"end", item.end.toString(Qt::ISODate)}, {"positionIds", stringsToJson(item.positionIds)}});
        root.insert("shifts", array); array = QJsonArray();
        for (const Assignment &item : assignments) {
            QJsonArray lines;
            for (const AssignmentLine &line : item.lines) lines.append(QJsonObject{{"positionId", line.positionId}, {"volunteerIds", stringsToJson(line.volunteerIds)}});
            array.append(QJsonObject{{"id", item.id}, {"shiftId", item.shiftId}, {"lines", lines}});
        }
        root.insert("assignments", array); array = QJsonArray();
        for (const WorkType &item : workTypes) array.append(QJsonObject{{"id", item.id}, {"name", item.name}});
        root.insert("workTypes", array); array = QJsonArray();
        for (const Employee &item : employees) array.append(QJsonObject{{"id", item.id}, {"fullName", item.fullName}, {"phone", item.phone}});
        root.insert("employees", array); array = QJsonArray();
        for (const HelpRequest &item : helpRequests) array.append(QJsonObject{{"id", item.id}, {"status", item.status}, {"workTypeId", item.workTypeId}, {"siteId", item.siteId}, {"roomId", item.roomId}, {"responsibleType", item.responsibleType}, {"responsibleId", item.responsibleId}, {"description", item.description}, {"created", item.created.toString(Qt::ISODate)}, {"expected", item.expected.toString(Qt::ISODate)}, {"urgent", item.urgent}, {"done", item.done}});
        root.insert("helpRequests", array); array = QJsonArray();
        for (const LostItem &item : lostItems) array.append(QJsonObject{{"id", item.id}, {"name", item.name}, {"roomId", item.roomId}, {"description", item.description}, {"status", item.status}, {"returnedTo", item.returnedTo}, {"foundAt", item.foundAt.toString(Qt::ISODate)}, {"returnedAt", item.returnedAt.toString(Qt::ISODate)}});
        root.insert("lostItems", array);

        QSaveFile file(filePath());
        if (!file.open(QIODevice::WriteOnly)) return false;
        const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
        if (file.write(payload) != payload.size()) return false;
        return file.commit();
    }

    void seedDemo() {
        const QDateTime now = QDateTime::currentDateTime();
        const QString mainSite = makeId();
        const QString greenSite = makeId();
        sites.append({mainSite, "Главная территория", "Центральная площадка фестиваля с основной сценой и павильонами."});
        sites.append({greenSite, "Зелёный берег", "Открытая зона мастер-классов и семейных активностей."});
        const QString mainRoom = makeId();
        const QString techRoom = makeId();
        const QString greenRoom = makeId();
        rooms.append({mainRoom, mainSite, "Павильон № 1", "Главный крытый павильон мероприятия."});
        rooms.append({techRoom, mainSite, "Техническая комната", "Помещение для хранения и настройки оборудования."});
        rooms.append({greenRoom, greenSite, "Шатёр мастер-классов", "Площадка для образовательных активностей."});

        const QString projector = makeId();
        equipment.append({projector, "Проектор Epson", "Проектор для презентаций на главной площадке.", false});
        equipment.append({makeId(), "Микшерный пульт", "Звуковое оборудование сцены.", false});
        equipment.append({makeId(), "Удлинитель 20 м", "Кабельный комплект.", true});

        const QString org = makeId();
        organizers.append({org, "Мария Соколова", "+7 900 111-22-33", "Координатор площадок"});
        organizers.append({makeId(), "Алексей Орлов", "+7 900 222-33-44", "Технический организатор"});

        bookings.append({makeId(), "Помещение", mainRoom, org, "Подготовка главной зоны фестиваля", now.addDays(-1), now.addDays(2), false});
        bookings.append({makeId(), "Оборудование", projector, org, "Демонстрационная бронь проектора", now.addDays(1), now.addDays(1).addHours(4), false});

        const QString vol1 = makeId();
        const QString vol2 = makeId();
        const QString vol3 = makeId();
        volunteers.append({vol1, "Анна Смирнова", "+7 901 100-10-10", "Опыт работы на фестивалях, регистрация гостей."});
        volunteers.append({vol2, "Илья Кузнецов", "+7 901 200-20-20", "Техническая помощь и навигация."});
        volunteers.append({vol3, "Дарья Волкова", "+7 901 300-30-30", "Помощь на мастер-классах."});

        const QString pos1 = makeId();
        const QString pos2 = makeId();
        const QString pos3 = makeId();
        positions.append({pos1, "Регистрация гостей", "Встреча участников и выдача браслетов."});
        positions.append({pos2, "Техническая поддержка", "Помощь с оборудованием и подключением."});
        positions.append({pos3, "Навигация", "Подсказки гостям и направление потоков."});

        const QString shift1 = makeId();
        const QString shift2 = makeId();

        // Создаём смены по полям, чтобы даты имели явный тип QDateTime.
        // Это также не позволяет компилятору трактовать даты как пары QString.
        Shift morningShift;
        morningShift.id = shift1;
        morningShift.name = QStringLiteral("Утренняя смена — главная площадка");
        morningShift.siteId = mainSite;
        morningShift.roomId = mainRoom;
        morningShift.description = QStringLiteral("Открытие фестиваля и встреча гостей.");
        morningShift.start = now.addDays(1).addHours(8);
        morningShift.end = now.addDays(1).addHours(14);
        morningShift.positionIds = QStringList{pos1, pos2, pos3};
        shifts.append(morningShift);

        Shift eveningShift;
        eveningShift.id = shift2;
        eveningShift.name = QStringLiteral("Вечерняя смена — мастер-классы");
        eveningShift.siteId = greenSite;
        eveningShift.roomId = greenRoom;
        eveningShift.description = QStringLiteral("Сопровождение вечерней программы.");
        eveningShift.start = now.addDays(1).addHours(16);
        eveningShift.end = now.addDays(1).addHours(21);
        eveningShift.positionIds = QStringList{pos1, pos3};
        shifts.append(eveningShift);

        assignments.append({makeId(), shift1, {{pos1, {vol1}}, {pos2, {vol2}}}});

        workTypes.append({makeId(), "Настройка оборудования"});
        workTypes.append({makeId(), "Уборка помещения"});
        workTypes.append({makeId(), "Помощь посетителям"});
        const QString employee1 = makeId();
        const QString employee2 = makeId();
        employees.append({employee1, "Сергей Павлов", "+7 902 444-55-66"});
        employees.append({employee2, "Елена Морозова", "+7 902 555-66-77"});

        helpRequests.append({makeId(), "Новая", workTypes[0].id, mainSite, techRoom, "Сотрудник", employee1,
                             "Проверить кабель подключения и подготовить проектор к программе.", now.addSecs(-3600), now.addDays(1), true, false});
        helpRequests.append({makeId(), "В работе", workTypes[1].id, greenSite, greenRoom, "Волонтёр", vol3,
                             "Проверить чистоту шатра перед открытием мастер-классов.", now.addSecs(-7200), now.addSecs(-1800), false, false});
        helpRequests.append({makeId(), "Новая", workTypes[2].id, mainSite, mainRoom, "", "",
                             "Нужен помощник у входа в павильон.", now, now.addDays(2), false, false});

        lostItems.append({makeId(), "Синяя бутылка для воды", mainRoom, "Найдена у входа в павильон.", "На хранении", "", now.addSecs(-5400), QDateTime()});
        lostItems.append({makeId(), "Зонт чёрный складной", greenRoom, "Оставлен возле стойки регистрации.", "Возвращена владельцу", "Ольга", now.addSecs(-86400), now.addSecs(-43200)});
    }

    QString siteName(const QString &id) const {
        for (const Site &item : sites) if (item.id == id) return item.name;
        return "—";
    }
    QString roomName(const QString &id) const {
        for (const Room &item : rooms) if (item.id == id) return item.name;
        return "—";
    }
    QString positionName(const QString &id) const {
        for (const VolunteerPosition &item : positions) if (item.id == id) return item.name;
        return "—";
    }
    QString volunteerName(const QString &id) const {
        for (const Volunteer &item : volunteers) if (item.id == id) return item.fullName;
        return "—";
    }
    QString organizerName(const QString &id) const {
        for (const Organizer &item : organizers) if (item.id == id) return item.name;
        return "—";
    }
    QString workTypeName(const QString &id) const {
        for (const WorkType &item : workTypes) if (item.id == id) return item.name;
        return "—";
    }
    QString employeeName(const QString &id) const {
        for (const Employee &item : employees) if (item.id == id) return item.fullName;
        return "";
    }
    QString responsibleName(const HelpRequest &request) const {
        if (request.responsibleType == "Сотрудник") {
            const QString name = employeeName(request.responsibleId);
            return name.isEmpty() ? "Не назначен" : name;
        }
        if (request.responsibleType == "Волонтёр") {
            const QString name = volunteerName(request.responsibleId);
            return name == "—" ? "Не назначен" : name;
        }
        return "Не назначен";
    }
    QString resourceName(const QString &type, const QString &id) const {
        if (type == "Площадка") return siteName(id);
        if (type == "Помещение") return roomName(id);
        for (const Equipment &item : equipment) if (item.id == id) return item.name;
        return "—";
    }
    const Shift *shiftById(const QString &id) const {
        for (const Shift &item : shifts) if (item.id == id) return &item;
        return nullptr;
    }
    const Assignment *assignmentForShift(const QString &shiftId, const QString &excludeId = QString()) const {
        for (const Assignment &item : assignments) if (item.shiftId == shiftId && item.id != excludeId) return &item;
        return nullptr;
    }
};

class TextDescriptionDialog : public QDialog {
public:
    QLineEdit *nameEdit;
    QTextEdit *descriptionEdit;
    TextDescriptionDialog(QWidget *parent, const QString &title, const QString &nameLabel,
                          const QString &name = QString(), const QString &description = QString()) : QDialog(parent) {
        setWindowTitle(title); setMinimumWidth(440);
        auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
        nameEdit = new QLineEdit(name); descriptionEdit = new QTextEdit; descriptionEdit->setPlainText(description);
        descriptionEdit->setMinimumHeight(100);
        form->addRow(nameLabel, nameEdit); form->addRow("Описание", descriptionEdit); layout->addLayout(form);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            if (nameEdit->text().trimmed().isEmpty()) { QMessageBox::warning(this, "Проверка", "Заполните наименование."); return; }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }
};

class RoomDialog : public QDialog {
public:
    QLineEdit *nameEdit;
    QTextEdit *descriptionEdit;
    QComboBox *siteCombo;
    RoomDialog(QWidget *parent, const DataStore &data, const Room *room = nullptr) : QDialog(parent) {
        setWindowTitle(room ? "Редактирование помещения" : "Новое помещение"); setMinimumWidth(450);
        auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
        siteCombo = new QComboBox; for (const Site &site : data.sites) siteCombo->addItem(site.name, site.id);
        nameEdit = new QLineEdit; descriptionEdit = new QTextEdit; descriptionEdit->setMinimumHeight(90);
        form->addRow("Площадка", siteCombo); form->addRow("Наименование", nameEdit); form->addRow("Описание", descriptionEdit); layout->addLayout(form);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel); layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] { if (nameEdit->text().trimmed().isEmpty() || siteCombo->currentIndex() < 0) { QMessageBox::warning(this, "Проверка", "Укажите площадку и название помещения."); return; } accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        if (room) { siteCombo->setCurrentIndex(siteCombo->findData(room->siteId)); nameEdit->setText(room->name); descriptionEdit->setPlainText(room->description); }
    }
};

class EquipmentDialog : public QDialog {
public:
    QLineEdit *nameEdit; QTextEdit *descriptionEdit; QCheckBox *brokenCheck;
    EquipmentDialog(QWidget *parent, const Equipment *item = nullptr) : QDialog(parent) {
        setWindowTitle(item ? "Редактирование оборудования" : "Новое оборудование"); setMinimumWidth(440);
        auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
        nameEdit = new QLineEdit; descriptionEdit = new QTextEdit; descriptionEdit->setMinimumHeight(90); brokenCheck = new QCheckBox("Оборудование неисправно");
        form->addRow("Наименование", nameEdit); form->addRow("Описание", descriptionEdit); form->addRow("Состояние", brokenCheck); layout->addLayout(form);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel); layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] { if (nameEdit->text().trimmed().isEmpty()) { QMessageBox::warning(this, "Проверка", "Введите наименование."); return; } accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        if (item) { nameEdit->setText(item->name); descriptionEdit->setPlainText(item->description); brokenCheck->setChecked(item->broken); }
    }
};

class ContactDialog : public QDialog {
public:
    QLineEdit *nameEdit; QLineEdit *phoneEdit; QTextEdit *commentEdit;
    ContactDialog(QWidget *parent, const QString &title, const QString &nameLabel, const QString &name = QString(),
                  const QString &phone = QString(), const QString &comment = QString()) : QDialog(parent) {
        setWindowTitle(title); setMinimumWidth(440); auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
        nameEdit = new QLineEdit(name); phoneEdit = new QLineEdit(phone); commentEdit = new QTextEdit; commentEdit->setPlainText(comment); commentEdit->setMinimumHeight(80);
        form->addRow(nameLabel, nameEdit); form->addRow("Телефон", phoneEdit); form->addRow("Комментарий", commentEdit); layout->addLayout(form);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel); layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] { if (nameEdit->text().trimmed().isEmpty()) { QMessageBox::warning(this, "Проверка", "Введите имя или ФИО."); return; } accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }
};

class BookingDialog : public QDialog {
public:
    QComboBox *typeCombo; QComboBox *resourceCombo; QDateTimeEdit *startEdit; QDateTimeEdit *endEdit;
    QComboBox *organizerCombo; QTextEdit *commentEdit;
    BookingDialog(QWidget *parent, const DataStore &data, const Booking *booking = nullptr) : QDialog(parent), m_data(data) {
        setWindowTitle(booking ? "Редактирование бронирования" : "Новое бронирование"); setMinimumWidth(480);
        auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
        typeCombo = new QComboBox; typeCombo->addItems({"Площадка", "Помещение", "Оборудование"});
        resourceCombo = new QComboBox; startEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(3600)); endEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(7200));
        for (QDateTimeEdit *edit : {startEdit, endEdit}) { edit->setCalendarPopup(true); edit->setDisplayFormat("dd.MM.yyyy HH:mm"); }
        organizerCombo = new QComboBox; for (const Organizer &item : data.organizers) organizerCombo->addItem(item.name, item.id);
        commentEdit = new QTextEdit; commentEdit->setMinimumHeight(75);
        form->addRow("Что бронируется", typeCombo); form->addRow("Ресурс", resourceCombo); form->addRow("Дата и время выдачи", startEdit);
        form->addRow("Дата и время окончания", endEdit); form->addRow("Получатель", organizerCombo); form->addRow("Комментарий", commentEdit); layout->addLayout(form);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel); layout->addWidget(buttons);
        connect(typeCombo, &QComboBox::currentTextChanged, this, [this](const QString &) { fillResources(); });
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            if (resourceCombo->currentIndex() < 0 || organizerCombo->currentIndex() < 0) { QMessageBox::warning(this, "Проверка", "Добавьте ресурс и организатора перед бронированием."); return; }
            if (startEdit->dateTime() >= endEdit->dateTime()) { QMessageBox::warning(this, "Проверка", "Окончание бронирования должно быть позже начала."); return; }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        if (booking) { typeCombo->setCurrentText(booking->resourceType); fillResources(); resourceCombo->setCurrentIndex(resourceCombo->findData(booking->resourceId)); organizerCombo->setCurrentIndex(organizerCombo->findData(booking->organizerId)); startEdit->setDateTime(booking->start); endEdit->setDateTime(booking->end); commentEdit->setPlainText(booking->comment); }
    }
    QString resourceType() const { return typeCombo->currentText(); }
    QString resourceId() const { return resourceCombo->currentData().toString(); }
    QString organizerId() const { return organizerCombo->currentData().toString(); }
    QDateTime start() const { return startEdit->dateTime(); }
    QDateTime end() const { return endEdit->dateTime(); }
    QString comment() const { return commentEdit->toPlainText(); }
private:
    const DataStore &m_data;
    void fillResources() {
        const QString selected = resourceCombo->currentData().toString(); resourceCombo->clear();
        const QString type = typeCombo->currentText();
        if (type == "Площадка") for (const Site &item : m_data.sites) resourceCombo->addItem(item.name, item.id);
        if (type == "Помещение") for (const Room &item : m_data.rooms) resourceCombo->addItem(item.name + " · " + m_data.siteName(item.siteId), item.id);
        if (type == "Оборудование") for (const Equipment &item : m_data.equipment) resourceCombo->addItem(item.name + (item.broken ? " · НЕИСПРАВНО" : ""), item.id);
        const int index = resourceCombo->findData(selected); if (index >= 0) resourceCombo->setCurrentIndex(index);
    }
};

class ShiftDialog : public QDialog {
public:
    QLineEdit *nameEdit; QComboBox *siteCombo; QComboBox *roomCombo; QDateTimeEdit *startEdit; QDateTimeEdit *endEdit;
    QListWidget *positionsList; QTextEdit *descriptionEdit;
    ShiftDialog(QWidget *parent, const DataStore &data, const Shift *shift = nullptr) : QDialog(parent), m_data(data) {
        setWindowTitle(shift ? "Редактирование смены" : "Новая смена"); setMinimumWidth(520);
        auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
        nameEdit = new QLineEdit; siteCombo = new QComboBox; roomCombo = new QComboBox;
        for (const Site &item : data.sites) siteCombo->addItem(item.name, item.id);
        QDateTime defaultStart = QDateTime::currentDateTime().addDays(1); defaultStart.setTime(QTime(9, 0));
        QDateTime defaultEnd = QDateTime::currentDateTime().addDays(1); defaultEnd.setTime(QTime(15, 0));
        startEdit = new QDateTimeEdit(defaultStart);
        endEdit = new QDateTimeEdit(defaultEnd);
        for (QDateTimeEdit *edit : {startEdit, endEdit}) { edit->setCalendarPopup(true); edit->setDisplayFormat("dd.MM.yyyy HH:mm"); }
        positionsList = new QListWidget; positionsList->setMaximumHeight(120);
        for (const VolunteerPosition &position : data.positions) { auto *item = new QListWidgetItem(position.name, positionsList); item->setData(Qt::UserRole, position.id); item->setFlags(item->flags() | Qt::ItemIsUserCheckable); item->setCheckState(Qt::Unchecked); }
        descriptionEdit = new QTextEdit; descriptionEdit->setMinimumHeight(65);
        form->addRow("Наименование", nameEdit); form->addRow("Площадка", siteCombo); form->addRow("Помещение", roomCombo);
        form->addRow("Начало смены", startEdit); form->addRow("Окончание смены", endEdit); form->addRow("Позиции волонтёров", positionsList); form->addRow("Описание", descriptionEdit);
        layout->addLayout(form); auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel); layout->addWidget(buttons);
        connect(siteCombo, &QComboBox::currentIndexChanged, this, [this](int) { fillRooms(); });
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            if (nameEdit->text().trimmed().isEmpty() || siteCombo->currentIndex() < 0 || roomCombo->currentIndex() < 0) { QMessageBox::warning(this, "Проверка", "Заполните наименование, площадку и помещение."); return; }
            if (startEdit->dateTime() >= endEdit->dateTime()) { QMessageBox::warning(this, "Проверка", "Окончание смены должно быть позже начала."); return; }
            if (checkedPositions().isEmpty()) { QMessageBox::warning(this, "Проверка", "Выберите хотя бы одну позицию волонтёра."); return; }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        fillRooms();
        if (shift) {
            nameEdit->setText(shift->name); siteCombo->setCurrentIndex(siteCombo->findData(shift->siteId)); fillRooms();
            roomCombo->setCurrentIndex(roomCombo->findData(shift->roomId)); startEdit->setDateTime(shift->start); endEdit->setDateTime(shift->end); descriptionEdit->setPlainText(shift->description);
            for (int i = 0; i < positionsList->count(); ++i) if (shift->positionIds.contains(positionsList->item(i)->data(Qt::UserRole).toString())) positionsList->item(i)->setCheckState(Qt::Checked);
        }
    }
    QStringList checkedPositions() const {
        QStringList result; for (int i = 0; i < positionsList->count(); ++i) if (positionsList->item(i)->checkState() == Qt::Checked) result.append(positionsList->item(i)->data(Qt::UserRole).toString()); return result;
    }
private:
    const DataStore &m_data;
    void fillRooms() {
        const QString selected = roomCombo->currentData().toString(); roomCombo->clear();
        for (const Room &item : m_data.rooms) if (item.siteId == siteCombo->currentData().toString()) roomCombo->addItem(item.name, item.id);
        const int index = roomCombo->findData(selected); if (index >= 0) roomCombo->setCurrentIndex(index);
    }
};

class AssignmentDialog : public QDialog {
public:
    QComboBox *shiftCombo;
    Assignment value;
    AssignmentDialog(QWidget *parent, const DataStore &data, const Assignment *assignment = nullptr, const QString &initialShiftId = QString()) : QDialog(parent), m_data(data) {
        setWindowTitle(assignment ? "Редактирование назначения" : "Назначение волонтёров на смену"); setMinimumWidth(520); resize(560, 560);
        auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout; shiftCombo = new QComboBox;
        for (const Shift &item : data.shifts) shiftCombo->addItem(item.name + " · " + dateTimeText(item.start), item.id);
        form->addRow("Смена", shiftCombo); layout->addLayout(form);
        shiftInfo = new QLabel; shiftInfo->setObjectName("muted"); layout->addWidget(shiftInfo);
        if (!initialShiftId.isEmpty()) shiftCombo->setCurrentIndex(shiftCombo->findData(initialShiftId));
        groupsLayout = new QVBoxLayout; auto *scrollContent = new QWidget; scrollContent->setLayout(groupsLayout);
        auto *scroll = new QScrollArea; scroll->setWidgetResizable(true); scroll->setWidget(scrollContent); layout->addWidget(scroll, 1);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel); layout->addWidget(buttons);
        if (assignment) { value = *assignment; shiftCombo->setCurrentIndex(shiftCombo->findData(assignment->shiftId)); }
        connect(shiftCombo, &QComboBox::currentIndexChanged, this, [this](int) { rebuildPositionLists(); });
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            if (shiftCombo->currentIndex() < 0) { QMessageBox::warning(this, "Проверка", "Сначала создайте смену."); return; }
            value.shiftId = shiftCombo->currentData().toString(); value.lines.clear();
            for (auto it = positionLists.constBegin(); it != positionLists.constEnd(); ++it) {
                AssignmentLine line; line.positionId = it.key();
                QListWidget *list = it.value();
                for (int i = 0; i < list->count(); ++i) if (list->item(i)->checkState() == Qt::Checked) line.volunteerIds.append(list->item(i)->data(Qt::UserRole).toString());
                value.lines.append(line);
            }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        rebuildPositionLists();
    }
private:
    const DataStore &m_data;
    QVBoxLayout *groupsLayout = nullptr;
    QLabel *shiftInfo = nullptr;
    QMap<QString, QListWidget *> positionLists;
    void clearLists() {
        positionLists.clear();
        while (QLayoutItem *item = groupsLayout->takeAt(0)) { if (item->widget()) item->widget()->deleteLater(); delete item; }
    }
    void rebuildPositionLists() {
        clearLists();
        const Shift *shift = m_data.shiftById(shiftCombo->currentData().toString());
        if (!shift) { shiftInfo->setText("Сначала добавьте смену и позиции волонтёров."); groupsLayout->addWidget(new QLabel("Сначала добавьте смену и позиции волонтёров.")); return; }
        shiftInfo->setText("Период: " + dateTimeText(shift->start) + " — " + dateTimeText(shift->end) + "   ·   " + m_data.siteName(shift->siteId) + " / " + m_data.roomName(shift->roomId));
        const Assignment *existing = m_data.assignmentForShift(shift->id, value.id);
        for (const QString &positionId : shift->positionIds) {
            auto *group = new QGroupBox(m_data.positionName(positionId)); auto *groupLayout = new QVBoxLayout(group);
            auto *list = new QListWidget; list->setMaximumHeight(105);
            QStringList checked;
            for (const AssignmentLine &line : value.lines) if (line.positionId == positionId) checked = line.volunteerIds;
            if (existing && value.id.isEmpty()) for (const AssignmentLine &line : existing->lines) if (line.positionId == positionId) checked = line.volunteerIds;
            for (const Volunteer &volunteer : m_data.volunteers) {
                auto *item = new QListWidgetItem(volunteer.fullName, list); item->setData(Qt::UserRole, volunteer.id);
                item->setFlags(item->flags() | Qt::ItemIsUserCheckable); item->setCheckState(checked.contains(volunteer.id) ? Qt::Checked : Qt::Unchecked);
            }
            groupLayout->addWidget(list); groupsLayout->addWidget(group); positionLists.insert(positionId, list);
        }
        groupsLayout->addStretch();
    }
};

class HelpRequestDialog : public QDialog {
public:
    QDateTimeEdit *createdEdit; QComboBox *statusCombo; QComboBox *workTypeCombo; QComboBox *siteCombo; QComboBox *roomCombo;
    QDateTimeEdit *expectedEdit; QCheckBox *urgentCheck; QComboBox *responsibleCombo; QLineEdit *phoneEdit; QTextEdit *descriptionEdit; QCheckBox *doneCheck;
    HelpRequestDialog(QWidget *parent, const DataStore &data, const HelpRequest *request = nullptr) : QDialog(parent), m_data(data) {
        setWindowTitle(request ? "Редактирование заявки" : "Новая заявка на помощь"); setMinimumWidth(520); resize(540, 650);
        auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
        createdEdit = new QDateTimeEdit(QDateTime::currentDateTime()); expectedEdit = new QDateTimeEdit(QDateTime::currentDateTime().addDays(1));
        for (QDateTimeEdit *edit : {createdEdit, expectedEdit}) { edit->setCalendarPopup(true); edit->setDisplayFormat("dd.MM.yyyy HH:mm"); }
        statusCombo = new QComboBox; statusCombo->addItems({"Новая", "Назначена", "В работе", "Ожидает", "Выполнена", "Отменена"});
        workTypeCombo = new QComboBox; for (const WorkType &item : data.workTypes) workTypeCombo->addItem(item.name, item.id);
        siteCombo = new QComboBox; for (const Site &item : data.sites) siteCombo->addItem(item.name, item.id);
        roomCombo = new QComboBox; responsibleCombo = new QComboBox; phoneEdit = new QLineEdit; phoneEdit->setReadOnly(true);
        urgentCheck = new QCheckBox("Срочная заявка"); descriptionEdit = new QTextEdit; descriptionEdit->setMinimumHeight(100); doneCheck = new QCheckBox("Работа выполнена");
        form->addRow("Дата и время", createdEdit); form->addRow("Статус", statusCombo); form->addRow("Вид работ", workTypeCombo);
        form->addRow("Площадка", siteCombo); form->addRow("Помещение", roomCombo); form->addRow("Ожидаемая дата", expectedEdit);
        form->addRow("Приоритет", urgentCheck); form->addRow("Ответственный", responsibleCombo); form->addRow("Телефон ответственного", phoneEdit);
        form->addRow("Описание", descriptionEdit); form->addRow("Выполнение", doneCheck); layout->addLayout(form);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel); layout->addWidget(buttons);
        connect(siteCombo, &QComboBox::currentIndexChanged, this, [this](int) { fillRooms(); });
        connect(responsibleCombo, &QComboBox::currentIndexChanged, this, [this](int) { updatePhone(); });
        connect(statusCombo, &QComboBox::currentTextChanged, this, [this](const QString &status) {
            doneCheck->setChecked(status == "Выполнена");
        });
        connect(doneCheck, &QCheckBox::toggled, this, [this](bool checked) { if (checked) statusCombo->setCurrentText("Выполнена"); else if (statusCombo->currentText() == "Выполнена") statusCombo->setCurrentText("В работе"); });
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            if (workTypeCombo->currentIndex() < 0 || siteCombo->currentIndex() < 0 || roomCombo->currentIndex() < 0) { QMessageBox::warning(this, "Проверка", "Создайте вид работ, площадку и помещение перед регистрацией заявки."); return; }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        fillResponsible(); fillRooms();
        if (request) {
            createdEdit->setDateTime(request->created); statusCombo->setCurrentText(request->status); workTypeCombo->setCurrentIndex(workTypeCombo->findData(request->workTypeId));
            siteCombo->setCurrentIndex(siteCombo->findData(request->siteId)); fillRooms(); roomCombo->setCurrentIndex(roomCombo->findData(request->roomId));
            expectedEdit->setDateTime(request->expected); urgentCheck->setChecked(request->urgent); descriptionEdit->setPlainText(request->description); doneCheck->setChecked(request->done);
            const QString key = request->responsibleType + ":" + request->responsibleId; responsibleCombo->setCurrentIndex(responsibleCombo->findData(key));
        }
        updatePhone();
    }
    QString responsibleType() const { return responsibleCombo->currentData().toString().section(':', 0, 0); }
    QString responsibleId() const { return responsibleCombo->currentData().toString().section(':', 1); }
private:
    const DataStore &m_data;
    void fillRooms() {
        const QString selected = roomCombo->currentData().toString(); roomCombo->clear();
        for (const Room &item : m_data.rooms) if (item.siteId == siteCombo->currentData().toString()) roomCombo->addItem(item.name, item.id);
        const int index = roomCombo->findData(selected);
        if (index >= 0) roomCombo->setCurrentIndex(index);
    }
    void fillResponsible() {
        responsibleCombo->clear(); responsibleCombo->addItem("Не назначен", "");
        for (const Employee &item : m_data.employees) responsibleCombo->addItem(item.fullName + " · сотрудник", "Сотрудник:" + item.id);
        for (const Volunteer &item : m_data.volunteers) responsibleCombo->addItem(item.fullName + " · волонтёр", "Волонтёр:" + item.id);
    }
    void updatePhone() {
        const QString key = responsibleCombo->currentData().toString(); const QString type = key.section(':', 0, 0); const QString id = key.section(':', 1);
        phoneEdit->clear();
        if (type == "Сотрудник") for (const Employee &item : m_data.employees) if (item.id == id) phoneEdit->setText(item.phone);
        if (type == "Волонтёр") for (const Volunteer &item : m_data.volunteers) if (item.id == id) phoneEdit->setText(item.phone);
    }
};

class LostItemDialog : public QDialog {
public:
    QDateTimeEdit *foundEdit; QLineEdit *nameEdit; QComboBox *roomCombo; QTextEdit *descriptionEdit; QComboBox *statusCombo;
    QDateTimeEdit *returnedEdit; QLineEdit *returnedToEdit;
    LostItemDialog(QWidget *parent, const DataStore &data, const LostItem *item = nullptr) : QDialog(parent) {
        setWindowTitle(item ? "Редактирование находки" : "Регистрация потерянной вещи"); setMinimumWidth(480);
        auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
        foundEdit = new QDateTimeEdit(QDateTime::currentDateTime()); foundEdit->setCalendarPopup(true); foundEdit->setDisplayFormat("dd.MM.yyyy HH:mm");
        nameEdit = new QLineEdit; roomCombo = new QComboBox; for (const Room &room : data.rooms) roomCombo->addItem(room.name, room.id);
        descriptionEdit = new QTextEdit; descriptionEdit->setMinimumHeight(80); statusCombo = new QComboBox; statusCombo->addItems({"На хранении", "Возвращена владельцу"});
        returnedEdit = new QDateTimeEdit(QDateTime::currentDateTime()); returnedEdit->setCalendarPopup(true); returnedEdit->setDisplayFormat("dd.MM.yyyy HH:mm"); returnedToEdit = new QLineEdit;
        returnedFields = new QWidget; auto *returnedForm = new QFormLayout(returnedFields); returnedForm->setContentsMargins(0, 0, 0, 0);
        returnedForm->addRow("Дата и время возврата", returnedEdit); returnedForm->addRow("Кому возвращена", returnedToEdit);
        form->addRow("Когда найдена", foundEdit); form->addRow("Название", nameEdit); form->addRow("Помещение", roomCombo);
        form->addRow("Описание", descriptionEdit); form->addRow("Статус", statusCombo); form->addRow(returnedFields); layout->addLayout(form);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel); layout->addWidget(buttons);
        connect(statusCombo, &QComboBox::currentTextChanged, this, [this](const QString &status) { returnedFields->setVisible(status == "Возвращена владельцу"); });
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            if (nameEdit->text().trimmed().isEmpty() || roomCombo->currentIndex() < 0) { QMessageBox::warning(this, "Проверка", "Укажите название вещи и помещение."); return; }
            if (statusCombo->currentText() == "Возвращена владельцу" && returnedToEdit->text().trimmed().isEmpty()) { QMessageBox::warning(this, "Проверка", "Укажите, кому возвращена вещь."); return; }
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        if (item) { foundEdit->setDateTime(item->foundAt); nameEdit->setText(item->name); roomCombo->setCurrentIndex(roomCombo->findData(item->roomId)); descriptionEdit->setPlainText(item->description); statusCombo->setCurrentText(item->status); returnedEdit->setDateTime(item->returnedAt.isValid() ? item->returnedAt : QDateTime::currentDateTime()); returnedToEdit->setText(item->returnedTo); }
        returnedFields->setVisible(statusCombo->currentText() == "Возвращена владельцу");
    }
private:
    QWidget *returnedFields = nullptr;
};

class MainWindow : public QMainWindow {
public:
    MainWindow() {
        setWindowTitle("Пульт организатора — Открытый берег"); resize(1380, 850); setMinimumSize(1080, 700);
        setStyleSheet(styleSheetText());
        bool initialSaveSucceeded = true;
        if (!data.load() || data.sites.isEmpty()) {
            data = DataStore();
            data.seedDemo();
            initialSaveSucceeded = data.save();
        }
        buildInterface(); refreshAll();
        auto *timer = new QTimer(this); connect(timer, &QTimer::timeout, this, [this] { refreshDashboard(); refreshReports(); }); timer->start(60000);
        statusBar()->showMessage("Данные сохраняются автоматически · Офлайн-режим", 5000);
        if (!initialSaveSucceeded) {
            QTimer::singleShot(0, this, [this] {
                QMessageBox::critical(this, "Ошибка сохранения", "Не удалось сохранить начальные демонстрационные данные. Проверьте доступ к папке данных.");
            });
        }
    }
private:
    DataStore data;
    QTabWidget *mainTabs = nullptr;
    QTableWidget *sitesTable = nullptr, *roomsTable = nullptr, *equipmentTable = nullptr, *organizersTable = nullptr, *bookingsTable = nullptr;
    QTableWidget *volunteersTable = nullptr, *positionsTable = nullptr, *shiftsTable = nullptr, *assignmentsTable = nullptr;
    QTableWidget *workTypesTable = nullptr, *employeesTable = nullptr, *requestsTable = nullptr, *lostItemsTable = nullptr;
    QTableWidget *dashboardTable = nullptr, *unfilledTable = nullptr, *lostReportTable = nullptr, *equipmentReportTable = nullptr, *bookingReportTable = nullptr;
    QLabel *kpiRequests = nullptr, *kpiUrgent = nullptr, *kpiUnfilled = nullptr, *kpiLost = nullptr;
    QComboBox *dashboardSiteFilter = nullptr, *dashboardRoomFilter = nullptr, *dashboardResponsibleFilter = nullptr;
    QComboBox *unfilledSiteFilter = nullptr, *equipmentFilter = nullptr, *bookingSiteFilter = nullptr, *bookingRoomFilter = nullptr;
    QDateTimeEdit *bookingFromFilter = nullptr, *bookingToFilter = nullptr;

    static QString styleSheetText() {
        return R"(
            QWidget { background: #F4F6FA; color: #202B3C; font-family: "Segoe UI"; font-size: 10pt; }
            QMainWindow { background: #F4F6FA; }
            QTabWidget::pane { border: 1px solid #DDE3EC; background: #FFFFFF; border-radius: 10px; top: -1px; }
            QTabBar::tab { background: #E8EDF4; color: #43536A; padding: 11px 18px; margin-right: 4px; border-top-left-radius: 8px; border-top-right-radius: 8px; }
            QTabBar::tab:selected { background: #263B52; color: #FFFFFF; }
            QTableWidget { background: #FFFFFF; alternate-background-color: #F7F9FC; gridline-color: #E8EDF3; border: 1px solid #E1E6EE; border-radius: 8px; selection-background-color: #DCE8F5; selection-color: #1D2D40; }
            QHeaderView::section { background: #EAF0F6; color: #34465C; border: none; border-bottom: 1px solid #D6DFEA; padding: 9px; font-weight: 600; }
            QPushButton { background: #E8EDF4; border: 1px solid #D8E0EA; border-radius: 7px; padding: 8px 13px; color: #263B52; font-weight: 600; }
            QPushButton:hover { background: #DCE5EF; } QPushButton:pressed { background: #CCD8E6; }
            QPushButton#primary { background: #263B52; color: white; border: 0; } QPushButton#primary:hover { background: #36516F; }
            QPushButton#danger { color: #A83245; background: #FCEBED; border-color: #F5D4DA; }
            QLineEdit, QTextEdit, QComboBox, QDateTimeEdit, QDateEdit { background: #FFFFFF; border: 1px solid #D5DDE7; border-radius: 6px; padding: 7px; selection-background-color: #C6D9EF; }
            QComboBox QAbstractItemView { background: white; selection-background-color: #DCE8F5; }
            QLabel#pageTitle { font-size: 19pt; font-weight: 700; color: #22364D; }
            QLabel#muted { color: #718096; }
            QFrame#card { background: white; border: 1px solid #E1E7EF; border-radius: 10px; }
            QLabel#cardValue { font-size: 22pt; font-weight: 700; color: #263B52; }
            QLabel#cardLabel { color: #718096; font-size: 9pt; }
            QGroupBox { background: white; border: 1px solid #DDE4ED; border-radius: 8px; margin-top: 10px; padding: 10px; font-weight: 600; }
            QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
            QStatusBar { background: #263B52; color: white; }
        )";
    }

    QWidget *createTablePage(QTableWidget **tableOut, const QStringList &headers, const QList<QPair<QString, std::function<void()>>> &actions) {
        auto *page = new QWidget; auto *layout = new QVBoxLayout(page); layout->setContentsMargins(16, 16, 16, 16); layout->setSpacing(10);
        auto *buttons = new QHBoxLayout;
        for (int i = 0; i < actions.size(); ++i) {
            auto *button = new QPushButton(actions[i].first);
            if (i == 0) button->setObjectName("primary");
            if (actions[i].first == "Удалить") button->setObjectName("danger");
            connect(button, &QPushButton::clicked, this, actions[i].second); buttons->addWidget(button);
        }
        buttons->addStretch(); layout->addLayout(buttons);
        auto *table = new QTableWidget; table->setColumnCount(headers.size()); table->setHorizontalHeaderLabels(headers);
        prepareTable(table); layout->addWidget(table, 1); *tableOut = table; return page;
    }

    void prepareTable(QTableWidget *table) {
        table->setAlternatingRowColors(true); table->setSelectionBehavior(QAbstractItemView::SelectRows); table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers); table->verticalHeader()->setVisible(false); table->horizontalHeader()->setStretchLastSection(true);
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); table->setSortingEnabled(false); table->setShowGrid(false);
    }

    void setRow(QTableWidget *table, int row, const QStringList &values, const QString &id, const QColor &background = QColor()) {
        table->insertRow(row);
        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values[column]);
            if (column == 0) item->setData(Qt::UserRole, id);
            if (background.isValid()) item->setBackground(QBrush(background));
            table->setItem(row, column, item);
        }
        table->setRowHeight(row, 34);
    }

    QString selectedId(QTableWidget *table) const {
        if (!table || table->currentRow() < 0 || !table->item(table->currentRow(), 0)) return QString();
        return table->item(table->currentRow(), 0)->data(Qt::UserRole).toString();
    }

    bool requireSelection(QTableWidget *table, const QString &action) {
        if (!selectedId(table).isEmpty()) return true;
        QMessageBox::information(this, action, "Сначала выберите запись в таблице."); return false;
    }

    void buildInterface() {
        auto *central = new QWidget; auto *layout = new QVBoxLayout(central); layout->setContentsMargins(18, 14, 18, 14);
        auto *header = new QHBoxLayout; auto *brand = new QVBoxLayout;
        auto *title = new QLabel("ПУЛЬТ ОРГАНИЗАТОРА"); title->setStyleSheet("font-size: 21pt; font-weight: 800; color: #263B52;");
        auto *subtitle = new QLabel("ФЕСТИВАЛЬ «ОТКРЫТЫЙ БЕРЕГ»  ·  ЕДИНОЕ ПРОСТРАНСТВО УПРАВЛЕНИЯ"); subtitle->setObjectName("muted");
        brand->addWidget(title); brand->addWidget(subtitle); header->addLayout(brand); header->addStretch();
        auto *saveButton = new QPushButton("Сохранить сейчас"); connect(saveButton, &QPushButton::clicked, this, [this] {
            if (data.save()) statusBar()->showMessage("Данные успешно сохранены", 3000);
            else QMessageBox::critical(this, "Ошибка сохранения", "Не удалось записать файл данных. Проверьте доступ к папке приложения и свободное место на диске.");
        }); header->addWidget(saveButton);
        layout->addLayout(header);
        mainTabs = new QTabWidget; layout->addWidget(mainTabs, 1);
        mainTabs->addTab(buildDashboardPage(), "Обзор");
        mainTabs->addTab(buildResourcesPage(), "Ресурсы и бронирования");
        mainTabs->addTab(buildVolunteersPage(), "Волонтёры и смены");
        mainTabs->addTab(buildRequestsPage(), "Заявки и находки");
        mainTabs->addTab(buildReportsPage(), "Отчёты");
        setCentralWidget(central);

        auto *fileMenu = menuBar()->addMenu("Файл");
        QAction *saveAction = fileMenu->addAction("Сохранить данные"); connect(saveAction, &QAction::triggered, this, [this] {
            if (data.save()) statusBar()->showMessage("Данные сохранены", 3000);
            else QMessageBox::critical(this, "Ошибка сохранения", "Не удалось записать файл данных. Проверьте доступ к папке приложения и свободное место на диске.");
        });
        QAction *openFolderAction = fileMenu->addAction("Где хранятся данные"); connect(openFolderAction, &QAction::triggered, this, [this] { QMessageBox::information(this, "Хранение данных", "Файл данных:\n" + data.filePath()); });
        fileMenu->addSeparator(); QAction *exitAction = fileMenu->addAction("Выход"); connect(exitAction, &QAction::triggered, this, &QWidget::close);
    }

    QWidget *buildDashboardPage() {
        auto *page = new QWidget; auto *layout = new QVBoxLayout(page); layout->setContentsMargins(16, 16, 16, 16); layout->setSpacing(12);
        auto *welcome = new QHBoxLayout; auto *title = new QLabel("Состояние мероприятия"); title->setObjectName("pageTitle"); welcome->addWidget(title); welcome->addStretch();
        auto *dateLabel = new QLabel(QDate::currentDate().toString("dddd, d MMMM yyyy")); dateLabel->setObjectName("muted"); welcome->addWidget(dateLabel); layout->addLayout(welcome);
        auto *cards = new QGridLayout; cards->setSpacing(10);
        auto addCard = [cards](int column, const QString &label, QLabel **value) {
            auto *frame = new QFrame; frame->setObjectName("card"); auto *box = new QVBoxLayout(frame); box->setContentsMargins(16, 12, 16, 12);
            *value = new QLabel("0"); (*value)->setObjectName("cardValue"); auto *caption = new QLabel(label); caption->setObjectName("cardLabel"); box->addWidget(*value); box->addWidget(caption); cards->addWidget(frame, 0, column);
        };
        addCard(0, "Открытые заявки", &kpiRequests); addCard(1, "Срочные и просроченные", &kpiUrgent); addCard(2, "Незаполненные позиции", &kpiUnfilled); addCard(3, "Вещи на хранении", &kpiLost);
        layout->addLayout(cards);
        auto *filterBox = new QHBoxLayout; filterBox->addWidget(new QLabel("Площадка:")); dashboardSiteFilter = new QComboBox; dashboardSiteFilter->addItem("Все площадки", ""); filterBox->addWidget(dashboardSiteFilter);
        filterBox->addWidget(new QLabel("Помещение:")); dashboardRoomFilter = new QComboBox; dashboardRoomFilter->addItem("Все помещения", ""); filterBox->addWidget(dashboardRoomFilter);
        filterBox->addWidget(new QLabel("Ответственный:")); dashboardResponsibleFilter = new QComboBox; dashboardResponsibleFilter->addItem("Все", ""); filterBox->addWidget(dashboardResponsibleFilter);
        auto *reset = new QPushButton("Сбросить фильтры"); filterBox->addWidget(reset); filterBox->addStretch(); layout->addLayout(filterBox);
        dashboardTable = new QTableWidget; dashboardTable->setColumnCount(7); dashboardTable->setHorizontalHeaderLabels({"Вид работ", "Срок выполнения", "Ответственный", "Статус", "Площадка", "Помещение", "Приоритет"}); prepareTable(dashboardTable); layout->addWidget(dashboardTable, 1);
        auto *hint = new QLabel("Новые заявки отмечены жёлтым, срочные — бледно-красным, просроченные — бледно-оранжевым. Дважды щёлкните по строке, чтобы открыть заявку."); hint->setObjectName("muted"); layout->addWidget(hint);
        connect(dashboardSiteFilter, &QComboBox::currentIndexChanged, this, [this](int) { refillDashboardRoomFilter(); refreshDashboard(); });
        connect(dashboardRoomFilter, &QComboBox::currentIndexChanged, this, [this](int) { refreshDashboard(); });
        connect(dashboardResponsibleFilter, &QComboBox::currentIndexChanged, this, [this](int) { refreshDashboard(); });
        connect(reset, &QPushButton::clicked, this, [this] { dashboardSiteFilter->setCurrentIndex(0); dashboardRoomFilter->setCurrentIndex(0); dashboardResponsibleFilter->setCurrentIndex(0); });
        connect(dashboardTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { const QString id = dashboardTable->item(row, 0)->data(Qt::UserRole).toString(); editHelpRequest(id); });
        return page;
    }

    QWidget *buildResourcesPage() {
        auto *tabs = new QTabWidget;
        tabs->addTab(createTablePage(&sitesTable, {"Площадка", "Описание"}, {
            {"Добавить", [this] { addSite(); }}, {"Изменить", [this] { editSite(); }}, {"Копировать", [this] { copySite(); }}, {"Удалить", [this] { deleteSite(); }} }), "Площадки");
        tabs->addTab(createTablePage(&roomsTable, {"Помещение", "Площадка", "Описание"}, {
            {"Добавить", [this] { addRoom(); }}, {"Изменить", [this] { editRoom(); }}, {"Копировать", [this] { copyRoom(); }}, {"Удалить", [this] { deleteRoom(); }} }), "Помещения");
        tabs->addTab(createTablePage(&equipmentTable, {"Оборудование", "Состояние", "Описание"}, {
            {"Добавить", [this] { addEquipment(); }}, {"Изменить", [this] { editEquipment(); }}, {"Копировать", [this] { copyEquipment(); }}, {"Удалить", [this] { deleteEquipment(); }} }), "Оборудование");
        tabs->addTab(createTablePage(&organizersTable, {"Организатор", "Телефон", "Комментарий"}, {
            {"Добавить", [this] { addOrganizer(); }}, {"Изменить", [this] { editOrganizer(); }}, {"Копировать", [this] { copyOrganizer(); }}, {"Удалить", [this] { deleteOrganizer(); }} }), "Организаторы");
        tabs->addTab(createTablePage(&bookingsTable, {"Ресурс", "Тип", "Начало", "Окончание", "Получатель", "Состояние", "Комментарий"}, {
            {"Забронировать", [this] { addBooking(); }}, {"Изменить", [this] { editBooking(); }}, {"Копировать", [this] { copyBooking(); }}, {"Закрыть / вернуть", [this] { closeBooking(); }}, {"Удалить", [this] { deleteBooking(); }} }), "Бронирования");
        return tabs;
    }

    QWidget *buildVolunteersPage() {
        auto *tabs = new QTabWidget;
        tabs->addTab(createTablePage(&volunteersTable, {"ФИО", "Телефон", "Комментарий"}, {
            {"Добавить", [this] { addVolunteer(); }}, {"Изменить", [this] { editVolunteer(); }}, {"Копировать", [this] { copyVolunteer(); }}, {"Удалить", [this] { deleteVolunteer(); }} }), "Волонтёры");
        tabs->addTab(createTablePage(&positionsTable, {"Позиция", "Описание"}, {
            {"Добавить", [this] { addPosition(); }}, {"Изменить", [this] { editPosition(); }}, {"Копировать", [this] { copyPosition(); }}, {"Удалить", [this] { deletePosition(); }} }), "Задачи волонтёров");
        tabs->addTab(createTablePage(&shiftsTable, {"Смена", "Начало", "Окончание", "Площадка", "Помещение", "Позиции"}, {
            {"Добавить", [this] { addShift(); }}, {"Изменить", [this] { editShift(); }}, {"Копировать", [this] { copyShift(); }}, {"Удалить", [this] { deleteShift(); }} }), "Смены");
        tabs->addTab(createTablePage(&assignmentsTable, {"Смена", "Период", "Позиции и назначенные волонтёры"}, {
            {"Назначить", [this] { addAssignment(); }}, {"Изменить", [this] { editAssignment(); }}, {"Удалить", [this] { deleteAssignment(); }} }), "Назначения");
        return tabs;
    }

    QWidget *buildRequestsPage() {
        auto *tabs = new QTabWidget;
        tabs->addTab(createTablePage(&workTypesTable, {"Вид работ"}, {
            {"Добавить", [this] { addWorkType(); }}, {"Изменить", [this] { editWorkType(); }}, {"Копировать", [this] { copyWorkType(); }}, {"Удалить", [this] { deleteWorkType(); }} }), "Виды работ");
        tabs->addTab(createTablePage(&employeesTable, {"Сотрудник", "Телефон"}, {
            {"Добавить", [this] { addEmployee(); }}, {"Изменить", [this] { editEmployee(); }}, {"Копировать", [this] { copyEmployee(); }}, {"Удалить", [this] { deleteEmployee(); }} }), "Сотрудники");
        tabs->addTab(createTablePage(&requestsTable, {"Вид работ", "Создана", "Статус", "Площадка", "Помещение", "Срок", "Срочная", "Ответственный", "Телефон"}, {
            {"Добавить", [this] { addHelpRequest(); }}, {"Изменить", [this] { editHelpRequest(); }}, {"Копировать", [this] { copyHelpRequest(); }}, {"Удалить", [this] { deleteHelpRequest(); }}, {"Отметить выполненной", [this] { completeHelpRequest(); }} }), "Заявки на помощь");
        tabs->addTab(createTablePage(&lostItemsTable, {"Находка", "Когда найдена", "Помещение", "Статус", "Дата возврата", "Кому возвращена", "Описание"}, {
            {"Добавить", [this] { addLostItem(); }}, {"Изменить", [this] { editLostItem(); }}, {"Копировать", [this] { copyLostItem(); }}, {"Удалить", [this] { deleteLostItem(); }} }), "Бюро находок");
        return tabs;
    }

    QWidget *buildReportsPage() {
        auto *tabs = new QTabWidget;
        auto *unfilledPage = new QWidget; auto *unfilledLayout = new QVBoxLayout(unfilledPage); auto *unfilledFilters = new QHBoxLayout;
        unfilledFilters->addWidget(new QLabel("Площадка:")); unfilledSiteFilter = new QComboBox; unfilledSiteFilter->addItem("Все площадки", ""); unfilledFilters->addWidget(unfilledSiteFilter); unfilledFilters->addStretch();
        auto *openAssignment = new QPushButton("Открыть назначение"); openAssignment->setObjectName("primary"); unfilledFilters->addWidget(openAssignment); unfilledLayout->addLayout(unfilledFilters);
        unfilledTable = new QTableWidget; unfilledTable->setColumnCount(5); unfilledTable->setHorizontalHeaderLabels({"Смена", "Площадка", "Помещение", "Позиция волонтёра", "Время смены"}); prepareTable(unfilledTable); unfilledLayout->addWidget(unfilledTable, 1);
        connect(unfilledSiteFilter, &QComboBox::currentIndexChanged, this, [this](int) { refreshUnfilledReport(); });
        connect(openAssignment, &QPushButton::clicked, this, [this] { openAssignmentFromReport(); });
        connect(unfilledTable, &QTableWidget::cellDoubleClicked, this, [this](int, int) { openAssignmentFromReport(); });
        tabs->addTab(unfilledPage, "Незаполненные позиции");

        auto *lostPage = new QWidget; auto *lostLayout = new QVBoxLayout(lostPage); lostReportTable = new QTableWidget; lostReportTable->setColumnCount(5);
        lostReportTable->setHorizontalHeaderLabels({"Вещь", "Найдена", "Помещение", "Статус", "Описание"}); prepareTable(lostReportTable); lostLayout->addWidget(lostReportTable); tabs->addTab(lostPage, "Невозвращённые вещи");

        auto *equipmentPage = new QWidget; auto *equipmentLayout = new QVBoxLayout(equipmentPage); auto *equipmentFilters = new QHBoxLayout;
        equipmentFilters->addWidget(new QLabel("Показать:")); equipmentFilter = new QComboBox; equipmentFilter->addItems({"Всё занятое и неисправное", "Только неисправное", "Только невозвращённое"}); equipmentFilters->addWidget(equipmentFilter); equipmentFilters->addStretch(); equipmentLayout->addLayout(equipmentFilters);
        equipmentReportTable = new QTableWidget; equipmentReportTable->setColumnCount(5); equipmentReportTable->setHorizontalHeaderLabels({"Оборудование", "Состояние", "Бронь до", "Получатель", "Описание"}); prepareTable(equipmentReportTable); equipmentLayout->addWidget(equipmentReportTable); tabs->addTab(equipmentPage, "Оборудование");
        connect(equipmentFilter, &QComboBox::currentIndexChanged, this, [this](int) { refreshEquipmentReport(); });

        auto *bookingPage = new QWidget; auto *bookingLayout = new QVBoxLayout(bookingPage); auto *bookingFilters = new QHBoxLayout;
        bookingFilters->addWidget(new QLabel("С периода:")); bookingFromFilter = new QDateTimeEdit(QDateTime::currentDateTime().addMonths(-1)); bookingFromFilter->setCalendarPopup(true); bookingFromFilter->setDisplayFormat("dd.MM.yyyy HH:mm"); bookingFilters->addWidget(bookingFromFilter);
        bookingFilters->addWidget(new QLabel("По:")); bookingToFilter = new QDateTimeEdit(QDateTime::currentDateTime().addMonths(3)); bookingToFilter->setCalendarPopup(true); bookingToFilter->setDisplayFormat("dd.MM.yyyy HH:mm"); bookingFilters->addWidget(bookingToFilter);
        bookingSiteFilter = new QComboBox; bookingSiteFilter->addItem("Все площадки", ""); bookingFilters->addWidget(bookingSiteFilter);
        bookingRoomFilter = new QComboBox; bookingRoomFilter->addItem("Все помещения", ""); bookingFilters->addWidget(bookingRoomFilter);
        bookingLayout->addLayout(bookingFilters); bookingReportTable = new QTableWidget; bookingReportTable->setColumnCount(7);
        bookingReportTable->setHorizontalHeaderLabels({"Ресурс", "Тип", "Площадка", "Начало", "Окончание", "Получатель", "Статус"}); prepareTable(bookingReportTable); bookingLayout->addWidget(bookingReportTable, 1);
        connect(bookingFromFilter, &QDateTimeEdit::dateTimeChanged, this, [this] { refreshBookingReport(); });
        connect(bookingToFilter, &QDateTimeEdit::dateTimeChanged, this, [this] { refreshBookingReport(); });
        connect(bookingSiteFilter, &QComboBox::currentIndexChanged, this, [this] { refillBookingRoomFilter(); refreshBookingReport(); });
        connect(bookingRoomFilter, &QComboBox::currentIndexChanged, this, [this] { refreshBookingReport(); });
        tabs->addTab(bookingPage, "Бронирования площадок и помещений");
        return tabs;
    }

    void refreshAll() {
        refreshSites(); refreshRooms(); refreshEquipment(); refreshOrganizers(); refreshBookings(); refreshVolunteers(); refreshPositions(); refreshShifts(); refreshAssignments();
        refreshWorkTypes(); refreshEmployees(); refreshRequests(); refreshLostItems(); refillDashboardSiteFilter(); refillDashboardResponsibleFilter();
        refillUnfilledSiteFilter(); refillBookingSiteFilter(); refreshDashboard(); refreshReports();
    }

    template <typename T>
    int findIndex(const QList<T> &list, const QString &id) const {
        for (int i = 0; i < list.size(); ++i) if (list[i].id == id) return i;
        return -1;
    }

    void refreshSites() {
        sitesTable->setRowCount(0); int row = 0; for (const Site &item : data.sites) setRow(sitesTable, row++, {item.name, item.description}, item.id);
        sitesTable->resizeColumnsToContents();
    }
    void refreshRooms() {
        roomsTable->setRowCount(0); int row = 0; for (const Room &item : data.rooms) setRow(roomsTable, row++, {item.name, data.siteName(item.siteId), item.description}, item.id);
        roomsTable->resizeColumnsToContents();
    }
    void refreshEquipment() {
        equipmentTable->setRowCount(0); int row = 0; for (const Equipment &item : data.equipment) setRow(equipmentTable, row++, {item.name, item.broken ? "Неисправно" : "Исправно", item.description}, item.id, item.broken ? QColor("#FCEBED") : QColor());
        equipmentTable->resizeColumnsToContents();
    }
    void refreshOrganizers() {
        organizersTable->setRowCount(0); int row = 0; for (const Organizer &item : data.organizers) setRow(organizersTable, row++, {item.name, item.phone, item.comment}, item.id);
    }
    void refreshBookings() {
        bookingsTable->setRowCount(0); int row = 0; for (const Booking &item : data.bookings) setRow(bookingsTable, row++, {data.resourceName(item.resourceType, item.resourceId), item.resourceType, dateTimeText(item.start), dateTimeText(item.end), data.organizerName(item.organizerId), item.closed ? "Закрыто / возвращено" : "Активно", item.comment}, item.id, item.closed ? QColor("#F0F2F5") : QColor());
        bookingsTable->resizeColumnsToContents();
    }
    void refreshVolunteers() {
        volunteersTable->setRowCount(0); int row = 0; for (const Volunteer &item : data.volunteers) setRow(volunteersTable, row++, {item.fullName, item.phone, item.comment}, item.id);
    }
    void refreshPositions() {
        positionsTable->setRowCount(0); int row = 0; for (const VolunteerPosition &item : data.positions) setRow(positionsTable, row++, {item.name, item.description}, item.id);
    }
    void refreshShifts() {
        shiftsTable->setRowCount(0); int row = 0; for (const Shift &item : data.shifts) {
            QStringList names; for (const QString &positionId : item.positionIds) names.append(data.positionName(positionId));
            setRow(shiftsTable, row++, {item.name, dateTimeText(item.start), dateTimeText(item.end), data.siteName(item.siteId), data.roomName(item.roomId), names.join(", ")}, item.id);
        }
        shiftsTable->resizeColumnsToContents();
    }
    QString assignmentSummary(const Assignment &item) const {
        QStringList parts;
        for (const AssignmentLine &line : item.lines) {
            QStringList names; for (const QString &volunteerId : line.volunteerIds) names.append(data.volunteerName(volunteerId));
            parts.append(data.positionName(line.positionId) + ": " + (names.isEmpty() ? "не назначен" : names.join(", ")));
        }
        return parts.join("; ");
    }
    void refreshAssignments() {
        assignmentsTable->setRowCount(0); int row = 0; for (const Assignment &item : data.assignments) {
            const Shift *shift = data.shiftById(item.shiftId); if (!shift) continue;
            setRow(assignmentsTable, row++, {shift->name, dateTimeText(shift->start) + " — " + dateTimeText(shift->end), assignmentSummary(item)}, item.id);
        }
        assignmentsTable->resizeColumnsToContents();
    }
    void refreshWorkTypes() {
        workTypesTable->setRowCount(0); int row = 0; for (const WorkType &item : data.workTypes) setRow(workTypesTable, row++, {item.name}, item.id);
    }
    void refreshEmployees() {
        employeesTable->setRowCount(0); int row = 0; for (const Employee &item : data.employees) setRow(employeesTable, row++, {item.fullName, item.phone}, item.id);
    }
    void refreshRequests() {
        requestsTable->setRowCount(0); int row = 0; for (const HelpRequest &item : data.helpRequests) {
            QString phone;
            if (item.responsibleType == "Сотрудник") for (const Employee &employee : data.employees) if (employee.id == item.responsibleId) phone = employee.phone;
            if (item.responsibleType == "Волонтёр") for (const Volunteer &volunteer : data.volunteers) if (volunteer.id == item.responsibleId) phone = volunteer.phone;
            setRow(requestsTable, row++, {data.workTypeName(item.workTypeId), dateTimeText(item.created), item.status, data.siteName(item.siteId), data.roomName(item.roomId), dateTimeText(item.expected), statusText(item.urgent), data.responsibleName(item), phone}, item.id, item.done ? QColor("#F0F2F5") : QColor());
        }
        requestsTable->resizeColumnsToContents();
    }
    void refreshLostItems() {
        lostItemsTable->setRowCount(0); int row = 0; for (const LostItem &item : data.lostItems) setRow(lostItemsTable, row++, {item.name, dateTimeText(item.foundAt), data.roomName(item.roomId), item.status, item.returnedAt.isValid() ? dateTimeText(item.returnedAt) : "—", item.returnedTo.isEmpty() ? "—" : item.returnedTo, item.description}, item.id, item.status == "На хранении" ? QColor("#FFF7DF") : QColor("#F0F2F5"));
        lostItemsTable->resizeColumnsToContents();
    }

    void refillDashboardSiteFilter() {
        if (!dashboardSiteFilter) return; const QString selected = dashboardSiteFilter->currentData().toString(); dashboardSiteFilter->blockSignals(true); dashboardSiteFilter->clear(); dashboardSiteFilter->addItem("Все площадки", "");
        for (const Site &item : data.sites) dashboardSiteFilter->addItem(item.name, item.id); dashboardSiteFilter->setCurrentIndex(qMax(0, dashboardSiteFilter->findData(selected))); dashboardSiteFilter->blockSignals(false); refillDashboardRoomFilter();
    }
    void refillDashboardRoomFilter() {
        if (!dashboardRoomFilter) return; const QString selected = dashboardRoomFilter->currentData().toString(); dashboardRoomFilter->blockSignals(true); dashboardRoomFilter->clear(); dashboardRoomFilter->addItem("Все помещения", "");
        const QString siteId = dashboardSiteFilter ? dashboardSiteFilter->currentData().toString() : QString();
        for (const Room &item : data.rooms) if (siteId.isEmpty() || item.siteId == siteId) dashboardRoomFilter->addItem(item.name, item.id);
        dashboardRoomFilter->setCurrentIndex(qMax(0, dashboardRoomFilter->findData(selected))); dashboardRoomFilter->blockSignals(false);
    }
    void refillDashboardResponsibleFilter() {
        if (!dashboardResponsibleFilter) return; const QString selected = dashboardResponsibleFilter->currentData().toString(); dashboardResponsibleFilter->blockSignals(true); dashboardResponsibleFilter->clear(); dashboardResponsibleFilter->addItem("Все", ""); dashboardResponsibleFilter->addItem("Не назначен", "unassigned");
        for (const Employee &item : data.employees) dashboardResponsibleFilter->addItem(item.fullName, "Сотрудник:" + item.id);
        for (const Volunteer &item : data.volunteers) dashboardResponsibleFilter->addItem(item.fullName, "Волонтёр:" + item.id);
        dashboardResponsibleFilter->setCurrentIndex(qMax(0, dashboardResponsibleFilter->findData(selected))); dashboardResponsibleFilter->blockSignals(false);
    }
    bool requestOverdue(const HelpRequest &item) const { return !item.done && item.status != "Выполнена" && item.status != "Отменена" && item.expected < QDateTime::currentDateTime(); }
    int requestPriority(const HelpRequest &item) const {
        if (requestOverdue(item)) return 0;
        if (item.urgent) return 1;
        if (item.status == "Новая") return 2;
        return 3;
    }
    QList<HelpRequest> sortedOpenRequests() const {
        QList<HelpRequest> result; for (const HelpRequest &item : data.helpRequests) if (!item.done && item.status != "Выполнена" && item.status != "Отменена" && (item.status == "Новая" || item.urgent || requestOverdue(item))) result.append(item);
        std::stable_sort(result.begin(), result.end(), [this](const HelpRequest &a, const HelpRequest &b) {
            const bool aUnassigned = a.responsibleId.isEmpty(); const bool bUnassigned = b.responsibleId.isEmpty();
            if (aUnassigned != bUnassigned) return aUnassigned;
            const int aPriority = requestPriority(a); const int bPriority = requestPriority(b);
            if (aPriority != bPriority) return aPriority < bPriority;
            return a.expected < b.expected;
        });
        return result;
    }
    int countUnfilledPositions() const {
        int count = 0;
        for (const Shift &shift : data.shifts) {
            const Assignment *assignment = data.assignmentForShift(shift.id);
            for (const QString &positionId : shift.positionIds) {
                bool filled = false;
                if (assignment) for (const AssignmentLine &line : assignment->lines) if (line.positionId == positionId && !line.volunteerIds.isEmpty()) filled = true;
                if (!filled) ++count;
            }
        }
        return count;
    }
    QColor requestColor(const HelpRequest &item) const {
        if (requestOverdue(item)) return QColor("#FCE8D5");
        if (item.urgent) return QColor("#FBE5E7");
        if (item.status == "Новая") return QColor("#FFF4CC");
        return QColor();
    }
    void refreshDashboard() {
        if (!dashboardTable) return;
        const QList<HelpRequest> open = sortedOpenRequests(); int urgentCount = 0; int lostCount = 0;
        for (const HelpRequest &item : open) if (item.urgent || requestOverdue(item)) ++urgentCount;
        for (const LostItem &item : data.lostItems) if (item.status == "На хранении") ++lostCount;
        kpiRequests->setText(QString::number(open.size())); kpiUrgent->setText(QString::number(urgentCount)); kpiUnfilled->setText(QString::number(countUnfilledPositions())); kpiLost->setText(QString::number(lostCount));
        dashboardTable->setRowCount(0); int row = 0;
        for (const HelpRequest &item : open) {
            if (!dashboardSiteFilter->currentData().toString().isEmpty() && item.siteId != dashboardSiteFilter->currentData().toString()) continue;
            if (!dashboardRoomFilter->currentData().toString().isEmpty() && item.roomId != dashboardRoomFilter->currentData().toString()) continue;
            const QString responsibleFilter = dashboardResponsibleFilter->currentData().toString();
            if (responsibleFilter == "unassigned" && !item.responsibleId.isEmpty()) continue;
            if (!responsibleFilter.isEmpty() && responsibleFilter != "unassigned" && responsibleFilter != item.responsibleType + ":" + item.responsibleId) continue;
            const QString priority = requestOverdue(item) ? "Просрочена" : (item.urgent ? "Срочная" : "Обычная");
            setRow(dashboardTable, row++, {data.workTypeName(item.workTypeId), dateTimeText(item.expected), data.responsibleName(item), item.status, data.siteName(item.siteId), data.roomName(item.roomId), priority}, item.id, requestColor(item));
        }
        dashboardTable->resizeColumnsToContents();
    }

    void refillUnfilledSiteFilter() {
        if (!unfilledSiteFilter) return; const QString selected = unfilledSiteFilter->currentData().toString(); unfilledSiteFilter->blockSignals(true); unfilledSiteFilter->clear(); unfilledSiteFilter->addItem("Все площадки", ""); for (const Site &item : data.sites) unfilledSiteFilter->addItem(item.name, item.id); unfilledSiteFilter->setCurrentIndex(qMax(0, unfilledSiteFilter->findData(selected))); unfilledSiteFilter->blockSignals(false);
    }
    void refillBookingSiteFilter() {
        if (!bookingSiteFilter) return; const QString selected = bookingSiteFilter->currentData().toString(); bookingSiteFilter->blockSignals(true); bookingSiteFilter->clear(); bookingSiteFilter->addItem("Все площадки", ""); for (const Site &item : data.sites) bookingSiteFilter->addItem(item.name, item.id); bookingSiteFilter->setCurrentIndex(qMax(0, bookingSiteFilter->findData(selected))); bookingSiteFilter->blockSignals(false); refillBookingRoomFilter();
    }
    void refillBookingRoomFilter() {
        if (!bookingRoomFilter) return; const QString selected = bookingRoomFilter->currentData().toString(); bookingRoomFilter->blockSignals(true); bookingRoomFilter->clear(); bookingRoomFilter->addItem("Все помещения", ""); const QString siteId = bookingSiteFilter ? bookingSiteFilter->currentData().toString() : QString();
        for (const Room &item : data.rooms) if (siteId.isEmpty() || item.siteId == siteId) bookingRoomFilter->addItem(item.name, item.id); bookingRoomFilter->setCurrentIndex(qMax(0, bookingRoomFilter->findData(selected))); bookingRoomFilter->blockSignals(false);
    }
    void refreshUnfilledReport() {
        if (!unfilledTable) return; unfilledTable->setRowCount(0); int row = 0; const QString siteFilter = unfilledSiteFilter->currentData().toString();
        for (const Shift &shift : data.shifts) {
            if (!siteFilter.isEmpty() && shift.siteId != siteFilter) continue;
            const Assignment *assignment = data.assignmentForShift(shift.id);
            for (const QString &positionId : shift.positionIds) {
                bool filled = false; if (assignment) for (const AssignmentLine &line : assignment->lines) if (line.positionId == positionId && !line.volunteerIds.isEmpty()) filled = true;
                if (!filled) setRow(unfilledTable, row++, {shift.name, data.siteName(shift.siteId), data.roomName(shift.roomId), data.positionName(positionId), dateTimeText(shift.start) + " — " + dateTimeText(shift.end)}, shift.id, QColor("#FFF4CC"));
            }
        }
        unfilledTable->resizeColumnsToContents();
    }
    void refreshLostReport() {
        if (!lostReportTable) return; lostReportTable->setRowCount(0); int row = 0; for (const LostItem &item : data.lostItems) if (item.status == "На хранении") setRow(lostReportTable, row++, {item.name, dateTimeText(item.foundAt), data.roomName(item.roomId), item.status, item.description}, item.id, QColor("#FFF4CC"));
    }
    const Booking *activeBookingFor(const QString &type, const QString &id) const {
        for (const Booking &item : data.bookings) if (!item.closed && item.resourceType == type && item.resourceId == id) return &item;
        return nullptr;
    }
    void refreshEquipmentReport() {
        if (!equipmentReportTable) return; equipmentReportTable->setRowCount(0); int row = 0; const int filter = equipmentFilter->currentIndex();
        for (const Equipment &item : data.equipment) {
            const Booking *booking = activeBookingFor("Оборудование", item.id); const bool occupied = booking != nullptr;
            if (filter == 1 && !item.broken) continue; if (filter == 2 && !occupied) continue; if (filter == 0 && !item.broken && !occupied) continue;
            setRow(equipmentReportTable, row++, {item.name, item.broken ? "Неисправно" : (occupied ? "Забронировано" : "Исправно"), booking ? dateTimeText(booking->end) : "—", booking ? data.organizerName(booking->organizerId) : "—", item.description}, item.id, item.broken ? QColor("#FBE5E7") : (occupied ? QColor("#FFF4CC") : QColor()));
        }
    }
    void refreshBookingReport() {
        if (!bookingReportTable) return; bookingReportTable->setRowCount(0); int row = 0;
        for (const Booking &item : data.bookings) {
            if (item.resourceType != "Площадка" && item.resourceType != "Помещение") continue;
            if (item.end < bookingFromFilter->dateTime() || item.start > bookingToFilter->dateTime()) continue;
            if (!bookingSiteFilter->currentData().toString().isEmpty()) {
                const QString siteId = item.resourceType == "Площадка" ? item.resourceId : (item.resourceType == "Помещение" ? [&]() { for (const Room &r : data.rooms) if (r.id == item.resourceId) return r.siteId; return QString(); }() : QString());
                if (siteId != bookingSiteFilter->currentData().toString()) continue;
            }
            if (!bookingRoomFilter->currentData().toString().isEmpty() && (item.resourceType != "Помещение" || item.resourceId != bookingRoomFilter->currentData().toString())) continue;
            setRow(bookingReportTable, row++, {data.resourceName(item.resourceType, item.resourceId), item.resourceType, item.resourceType == "Помещение" ? data.siteName([&]() { for (const Room &r : data.rooms) if (r.id == item.resourceId) return r.siteId; return QString(); }()) : (item.resourceType == "Площадка" ? data.siteName(item.resourceId) : "—"), dateTimeText(item.start), dateTimeText(item.end), data.organizerName(item.organizerId), item.closed ? "Закрыто" : "Активно"}, item.id);
        }
    }
    void refreshReports() { refreshUnfilledReport(); refreshLostReport(); refreshEquipmentReport(); refreshBookingReport(); }
    void openAssignmentFromReport() {
        if (unfilledTable->currentRow() < 0) { QMessageBox::information(this, "Отчёт", "Выберите незаполненную позицию."); return; }
        const QString shiftId = unfilledTable->item(unfilledTable->currentRow(), 0)->data(Qt::UserRole).toString();
        const Assignment *existing = data.assignmentForShift(shiftId);
        AssignmentDialog dialog(this, data, existing ? existing : nullptr, shiftId);
        if (dialog.exec() == QDialog::Accepted) saveAssignment(dialog.value, existing ? existing->id : QString());
    }

    void persistAndRefresh() {
        const bool saved = data.save();
        refreshAll();
        if (saved) statusBar()->showMessage("Изменения сохранены", 2500);
        else QMessageBox::critical(this, "Ошибка сохранения", "Не удалось записать файл данных. Проверьте доступ к папке приложения и свободное место на диске.");
    }

    void addSite() { TextDescriptionDialog d(this, "Новая площадка", "Наименование"); if (d.exec() == QDialog::Accepted) { data.sites.append({makeId(), d.nameEdit->text().trimmed(), d.descriptionEdit->toPlainText()}); persistAndRefresh(); } }
    void editSite() { const QString id = selectedId(sitesTable); const int i = findIndex(data.sites, id); if (i < 0) { requireSelection(sitesTable, "Изменение"); return; } TextDescriptionDialog d(this, "Редактирование площадки", "Наименование", data.sites[i].name, data.sites[i].description); if (d.exec() == QDialog::Accepted) { data.sites[i].name = d.nameEdit->text().trimmed(); data.sites[i].description = d.descriptionEdit->toPlainText(); persistAndRefresh(); } }
    void copySite() { const int i = findIndex(data.sites, selectedId(sitesTable)); if (i < 0) { requireSelection(sitesTable, "Копирование"); return; } Site copy = data.sites[i]; copy.id = makeId(); copy.name += " (копия)"; data.sites.append(copy); persistAndRefresh(); }
    void deleteSite() { const int i = findIndex(data.sites, selectedId(sitesTable)); if (i < 0) { requireSelection(sitesTable, "Удаление"); return; } const QString siteId = data.sites[i].id; for (const Room &room : data.rooms) if (room.siteId == siteId) { QMessageBox::warning(this, "Удаление невозможно", "Сначала удалите помещения этой площадки."); return; } for (const Shift &shift : data.shifts) if (shift.siteId == siteId) { QMessageBox::warning(this, "Удаление невозможно", "Площадка используется в смене."); return; } for (const HelpRequest &request : data.helpRequests) if (request.siteId == siteId) { QMessageBox::warning(this, "Удаление невозможно", "Площадка указана в заявке на помощь."); return; } for (const Booking &booking : data.bookings) if (booking.resourceType == "Площадка" && booking.resourceId == siteId) { QMessageBox::warning(this, "Удаление невозможно", "Площадка указана в истории бронирований."); return; } if (QMessageBox::question(this, "Удалить площадку", "Удалить выбранную площадку?") == QMessageBox::Yes) { data.sites.removeAt(i); persistAndRefresh(); } }

    void addRoom() { if (data.sites.isEmpty()) { QMessageBox::warning(this, "Помещения", "Сначала создайте площадку."); return; } RoomDialog d(this, data); if (d.exec() == QDialog::Accepted) { data.rooms.append({makeId(), d.siteCombo->currentData().toString(), d.nameEdit->text().trimmed(), d.descriptionEdit->toPlainText()}); persistAndRefresh(); } }
    void editRoom() { const int i = findIndex(data.rooms, selectedId(roomsTable)); if (i < 0) { requireSelection(roomsTable, "Изменение"); return; } RoomDialog d(this, data, &data.rooms[i]); if (d.exec() == QDialog::Accepted) { data.rooms[i].siteId = d.siteCombo->currentData().toString(); data.rooms[i].name = d.nameEdit->text().trimmed(); data.rooms[i].description = d.descriptionEdit->toPlainText(); persistAndRefresh(); } }
    void copyRoom() { const int i = findIndex(data.rooms, selectedId(roomsTable)); if (i < 0) { requireSelection(roomsTable, "Копирование"); return; } Room copy = data.rooms[i]; copy.id = makeId(); copy.name += " (копия)"; data.rooms.append(copy); persistAndRefresh(); }
    void deleteRoom() { const int i = findIndex(data.rooms, selectedId(roomsTable)); if (i < 0) { requireSelection(roomsTable, "Удаление"); return; } const QString roomId = data.rooms[i].id; for (const Shift &shift : data.shifts) if (shift.roomId == roomId) { QMessageBox::warning(this, "Удаление невозможно", "Помещение используется в смене. Сначала измените смену."); return; } for (const LostItem &item : data.lostItems) if (item.roomId == roomId) { QMessageBox::warning(this, "Удаление невозможно", "В помещении зарегистрирована находка. Сначала измените запись бюро находок."); return; } for (const HelpRequest &request : data.helpRequests) if (request.roomId == roomId) { QMessageBox::warning(this, "Удаление невозможно", "Помещение указано в заявке на помощь."); return; } for (const Booking &booking : data.bookings) if (booking.resourceType == "Помещение" && booking.resourceId == roomId) { QMessageBox::warning(this, "Удаление невозможно", "Помещение указано в истории бронирований."); return; } if (QMessageBox::question(this, "Удалить помещение", "Удалить выбранное помещение?") == QMessageBox::Yes) { data.rooms.removeAt(i); persistAndRefresh(); } }

    void addEquipment() { EquipmentDialog d(this); if (d.exec() == QDialog::Accepted) { data.equipment.append({makeId(), d.nameEdit->text().trimmed(), d.descriptionEdit->toPlainText(), d.brokenCheck->isChecked()}); persistAndRefresh(); } }
    void editEquipment() { const int i = findIndex(data.equipment, selectedId(equipmentTable)); if (i < 0) { requireSelection(equipmentTable, "Изменение"); return; } EquipmentDialog d(this, &data.equipment[i]); if (d.exec() == QDialog::Accepted) { data.equipment[i].name = d.nameEdit->text().trimmed(); data.equipment[i].description = d.descriptionEdit->toPlainText(); data.equipment[i].broken = d.brokenCheck->isChecked(); persistAndRefresh(); } }
    void copyEquipment() { const int i = findIndex(data.equipment, selectedId(equipmentTable)); if (i < 0) { requireSelection(equipmentTable, "Копирование"); return; } Equipment copy = data.equipment[i]; copy.id = makeId(); copy.name += " (копия)"; data.equipment.append(copy); persistAndRefresh(); }
    void deleteEquipment() { const int i = findIndex(data.equipment, selectedId(equipmentTable)); if (i < 0) { requireSelection(equipmentTable, "Удаление"); return; } const QString id = data.equipment[i].id; for (const Booking &booking : data.bookings) if (booking.resourceType == "Оборудование" && booking.resourceId == id) { QMessageBox::warning(this, "Удаление невозможно", "Оборудование указано в истории бронирований. Сначала удалите связанные бронирования."); return; } if (QMessageBox::question(this, "Удалить оборудование", "Удалить выбранное оборудование?") == QMessageBox::Yes) { data.equipment.removeAt(i); persistAndRefresh(); } }

    void addOrganizer() { ContactDialog d(this, "Новый организатор", "ФИО"); if (d.exec() == QDialog::Accepted) { data.organizers.append({makeId(), d.nameEdit->text().trimmed(), d.phoneEdit->text().trimmed(), d.commentEdit->toPlainText()}); persistAndRefresh(); } }
    void editOrganizer() { const int i = findIndex(data.organizers, selectedId(organizersTable)); if (i < 0) { requireSelection(organizersTable, "Изменение"); return; } ContactDialog d(this, "Редактирование организатора", "ФИО", data.organizers[i].name, data.organizers[i].phone, data.organizers[i].comment); if (d.exec() == QDialog::Accepted) { data.organizers[i].name = d.nameEdit->text().trimmed(); data.organizers[i].phone = d.phoneEdit->text().trimmed(); data.organizers[i].comment = d.commentEdit->toPlainText(); persistAndRefresh(); } }
    void copyOrganizer() { const int i = findIndex(data.organizers, selectedId(organizersTable)); if (i < 0) { requireSelection(organizersTable, "Копирование"); return; } Organizer copy = data.organizers[i]; copy.id = makeId(); copy.name += " (копия)"; data.organizers.append(copy); persistAndRefresh(); }
    void deleteOrganizer() { const int i = findIndex(data.organizers, selectedId(organizersTable)); if (i < 0) { requireSelection(organizersTable, "Удаление"); return; } for (const Booking &booking : data.bookings) if (booking.organizerId == data.organizers[i].id) { QMessageBox::warning(this, "Удаление невозможно", "Организатор указан в истории бронирований."); return; } if (QMessageBox::question(this, "Удалить организатора", "Удалить выбранного организатора?") == QMessageBox::Yes) { data.organizers.removeAt(i); persistAndRefresh(); } }

    bool bookingConflict(const QString &type, const QString &resourceId, const QDateTime &start, const QDateTime &end, const QString &excludeId = QString()) const {
        for (const Booking &item : data.bookings) if (item.id != excludeId && !item.closed && item.resourceType == type && item.resourceId == resourceId && start < item.end && end > item.start) return true;
        return false;
    }
    bool validateBooking(const BookingDialog &dialog, const QString &excludeId = QString()) {
        if (dialog.resourceType() == "Оборудование") for (const Equipment &item : data.equipment) if (item.id == dialog.resourceId() && item.broken) { QMessageBox::warning(this, "Бронирование запрещено", "Это оборудование отмечено как неисправное и не может быть забронировано."); return false; }
        if (bookingConflict(dialog.resourceType(), dialog.resourceId(), dialog.start(), dialog.end(), excludeId)) { QMessageBox::warning(this, "Конфликт бронирования", "Выбранный ресурс уже занят на всём или части указанного временного интервала. Бронирование не сохранено."); return false; }
        return true;
    }
    void addBooking() { if (data.organizers.isEmpty()) { QMessageBox::warning(this, "Бронирование", "Сначала добавьте организатора."); return; } BookingDialog d(this, data); if (d.exec() == QDialog::Accepted && validateBooking(d)) { data.bookings.append({makeId(), d.resourceType(), d.resourceId(), d.organizerId(), d.comment(), d.start(), d.end(), false}); persistAndRefresh(); } }
    void editBooking() { const int i = findIndex(data.bookings, selectedId(bookingsTable)); if (i < 0) { requireSelection(bookingsTable, "Изменение"); return; } BookingDialog d(this, data, &data.bookings[i]); if (d.exec() == QDialog::Accepted && validateBooking(d, data.bookings[i].id)) { data.bookings[i].resourceType = d.resourceType(); data.bookings[i].resourceId = d.resourceId(); data.bookings[i].organizerId = d.organizerId(); data.bookings[i].comment = d.comment(); data.bookings[i].start = d.start(); data.bookings[i].end = d.end(); persistAndRefresh(); } }
    void copyBooking() {
        const int i = findIndex(data.bookings, selectedId(bookingsTable));
        if (i < 0) { requireSelection(bookingsTable, "Копирование"); return; }
        Booking copy = data.bookings[i];
        copy.id = makeId();
        copy.closed = false;
        copy.start = QDateTime::currentDateTime().addDays(1);
        copy.end = copy.start.addSecs(data.bookings[i].start.secsTo(data.bookings[i].end));
        if (copy.resourceType == "Оборудование") {
            for (const Equipment &item : data.equipment) {
                if (item.id == copy.resourceId && item.broken) {
                    QMessageBox::warning(this, "Бронирование запрещено", "Нельзя скопировать бронирование неисправного оборудования.");
                    return;
                }
            }
        }
        if (bookingConflict(copy.resourceType, copy.resourceId, copy.start, copy.end)) {
            QMessageBox::warning(this, "Конфликт", "Копия пересекается с существующим бронированием.");
            return;
        }
        data.bookings.append(copy);
        persistAndRefresh();
    }
    void closeBooking() { const int i = findIndex(data.bookings, selectedId(bookingsTable)); if (i < 0) { requireSelection(bookingsTable, "Возврат"); return; } if (data.bookings[i].closed) { QMessageBox::information(this, "Бронирование", "Это бронирование уже закрыто."); return; } if (QMessageBox::question(this, "Завершить бронирование", "Отметить ресурс как возвращённый / освободить площадку или помещение?") == QMessageBox::Yes) { data.bookings[i].closed = true; persistAndRefresh(); } }
    void deleteBooking() { const int i = findIndex(data.bookings, selectedId(bookingsTable)); if (i < 0) { requireSelection(bookingsTable, "Удаление"); return; } if (QMessageBox::question(this, "Удалить бронирование", "Удалить выбранную запись бронирования?") == QMessageBox::Yes) { data.bookings.removeAt(i); persistAndRefresh(); } }

    void addVolunteer() { ContactDialog d(this, "Новый волонтёр", "ФИО"); if (d.exec() == QDialog::Accepted) { data.volunteers.append({makeId(), d.nameEdit->text().trimmed(), d.phoneEdit->text().trimmed(), d.commentEdit->toPlainText()}); persistAndRefresh(); } }
    void editVolunteer() { const int i = findIndex(data.volunteers, selectedId(volunteersTable)); if (i < 0) { requireSelection(volunteersTable, "Изменение"); return; } ContactDialog d(this, "Редактирование волонтёра", "ФИО", data.volunteers[i].fullName, data.volunteers[i].phone, data.volunteers[i].comment); if (d.exec() == QDialog::Accepted) { data.volunteers[i].fullName = d.nameEdit->text().trimmed(); data.volunteers[i].phone = d.phoneEdit->text().trimmed(); data.volunteers[i].comment = d.commentEdit->toPlainText(); persistAndRefresh(); } }
    void copyVolunteer() { const int i = findIndex(data.volunteers, selectedId(volunteersTable)); if (i < 0) { requireSelection(volunteersTable, "Копирование"); return; } Volunteer copy = data.volunteers[i]; copy.id = makeId(); copy.fullName += " (копия)"; data.volunteers.append(copy); persistAndRefresh(); }
    void deleteVolunteer() { const int i = findIndex(data.volunteers, selectedId(volunteersTable)); if (i < 0) { requireSelection(volunteersTable, "Удаление"); return; } const QString id = data.volunteers[i].id; for (const Assignment &a : data.assignments) for (const AssignmentLine &line : a.lines) if (line.volunteerIds.contains(id)) { QMessageBox::warning(this, "Удаление невозможно", "Волонтёр назначен на одну или несколько смен. Сначала снимите назначения."); return; } for (const HelpRequest &request : data.helpRequests) if (request.responsibleType == "Волонтёр" && request.responsibleId == id) { QMessageBox::warning(this, "Удаление невозможно", "Волонтёр указан ответственным в заявке на помощь."); return; } data.volunteers.removeAt(i); persistAndRefresh(); }

    void addPosition() { TextDescriptionDialog d(this, "Новая позиция волонтёра", "Наименование"); if (d.exec() == QDialog::Accepted) { data.positions.append({makeId(), d.nameEdit->text().trimmed(), d.descriptionEdit->toPlainText()}); persistAndRefresh(); } }
    void editPosition() { const int i = findIndex(data.positions, selectedId(positionsTable)); if (i < 0) { requireSelection(positionsTable, "Изменение"); return; } TextDescriptionDialog d(this, "Редактирование позиции", "Наименование", data.positions[i].name, data.positions[i].description); if (d.exec() == QDialog::Accepted) { data.positions[i].name = d.nameEdit->text().trimmed(); data.positions[i].description = d.descriptionEdit->toPlainText(); persistAndRefresh(); } }
    void copyPosition() { const int i = findIndex(data.positions, selectedId(positionsTable)); if (i < 0) { requireSelection(positionsTable, "Копирование"); return; } VolunteerPosition copy = data.positions[i]; copy.id = makeId(); copy.name += " (копия)"; data.positions.append(copy); persistAndRefresh(); }
    void deletePosition() { const int i = findIndex(data.positions, selectedId(positionsTable)); if (i < 0) { requireSelection(positionsTable, "Удаление"); return; } const QString id = data.positions[i].id; for (const Shift &s : data.shifts) if (s.positionIds.contains(id)) { QMessageBox::warning(this, "Удаление невозможно", "Позиция используется в смене. Сначала измените смену."); return; } data.positions.removeAt(i); persistAndRefresh(); }

    void addShift() { if (data.positions.isEmpty() || data.sites.isEmpty()) { QMessageBox::warning(this, "Смены", "Сначала создайте площадку и позиции волонтёров."); return; } ShiftDialog d(this, data); if (d.exec() == QDialog::Accepted) { data.shifts.append({makeId(), d.nameEdit->text().trimmed(), d.siteCombo->currentData().toString(), d.roomCombo->currentData().toString(), d.descriptionEdit->toPlainText(), d.startEdit->dateTime(), d.endEdit->dateTime(), d.checkedPositions()}); persistAndRefresh(); } }
    void editShift() {
        const int i = findIndex(data.shifts, selectedId(shiftsTable));
        if (i < 0) { requireSelection(shiftsTable, "Изменение"); return; }
        ShiftDialog d(this, data, &data.shifts[i]);
        if (d.exec() != QDialog::Accepted) return;

        Shift updated = data.shifts[i];
        updated.name = d.nameEdit->text().trimmed();
        updated.siteId = d.siteCombo->currentData().toString();
        updated.roomId = d.roomCombo->currentData().toString();
        updated.description = d.descriptionEdit->toPlainText();
        updated.start = d.startEdit->dateTime();
        updated.end = d.endEdit->dateTime();
        updated.positionIds = d.checkedPositions();

        if (!validateShiftChange(updated, updated.id)) return;
        data.shifts[i] = updated;

        for (Assignment &assignment : data.assignments) {
            if (assignment.shiftId != updated.id) continue;
            QList<AssignmentLine> keptLines;
            for (const AssignmentLine &line : assignment.lines) {
                if (updated.positionIds.contains(line.positionId)) keptLines.append(line);
            }
            assignment.lines = keptLines;
        }
        persistAndRefresh();
    }
    void copyShift() { const int i = findIndex(data.shifts, selectedId(shiftsTable)); if (i < 0) { requireSelection(shiftsTable, "Копирование"); return; } Shift copy = data.shifts[i]; copy.id = makeId(); copy.name += " (копия)"; copy.start = copy.start.addDays(1); copy.end = copy.end.addDays(1); data.shifts.append(copy); persistAndRefresh(); }
    void deleteShift() { const int i = findIndex(data.shifts, selectedId(shiftsTable)); if (i < 0) { requireSelection(shiftsTable, "Удаление"); return; } for (const Assignment &a : data.assignments) if (a.shiftId == data.shifts[i].id) { QMessageBox::warning(this, "Удаление невозможно", "Сначала удалите назначение волонтёров для этой смены."); return; } if (QMessageBox::question(this, "Удалить смену", "Удалить выбранную смену?") == QMessageBox::Yes) { data.shifts.removeAt(i); persistAndRefresh(); } }

    bool hasVolunteerShiftConflict(const QString &volunteerId, const Shift &candidate, const QString &excludeAssignmentId = QString()) const {
        for (const Assignment &assignment : data.assignments) {
            if (assignment.id == excludeAssignmentId) continue;
            const Shift *otherShift = data.shiftById(assignment.shiftId); if (!otherShift) continue;
            if (!(candidate.start < otherShift->end && candidate.end > otherShift->start)) continue;
            for (const AssignmentLine &line : assignment.lines) if (line.volunteerIds.contains(volunteerId)) return true;
        }
        return false;
    }
    bool validateAssignment(const Assignment &assignment, const QString &excludeId = QString()) {
        const Shift *shift = data.shiftById(assignment.shiftId); if (!shift) return false;
        if (data.assignmentForShift(assignment.shiftId, excludeId)) {
            QMessageBox::warning(this, "Назначение уже существует", "Для выбранной смены уже есть карточка назначения. Откройте её для редактирования.");
            return false;
        }
        for (const AssignmentLine &line : assignment.lines) for (const QString &volunteerId : line.volunteerIds) if (hasVolunteerShiftConflict(volunteerId, *shift, excludeId)) {
            QMessageBox::warning(this, "Конфликт смен", "Нельзя назначить одного и того же волонтёра на пересекающиеся смены.\n\nВолонтёр: " + data.volunteerName(volunteerId) + "\nСмена: " + shift->name);
            return false;
        }
        return true;
    }
    bool validateShiftChange(const Shift &candidate, const QString &shiftId) {
        for (const Assignment &assignment : data.assignments) {
            if (assignment.shiftId != shiftId) continue;
            for (const AssignmentLine &line : assignment.lines) {
                if (!candidate.positionIds.contains(line.positionId) && !line.volunteerIds.isEmpty()) {
                    QMessageBox::warning(this, "Нельзя изменить смену", "Сначала снимите волонтёров с позиций, которые хотите удалить из смены.");
                    return false;
                }
                for (const QString &volunteerId : line.volunteerIds) {
                    if (hasVolunteerShiftConflict(volunteerId, candidate, assignment.id)) {
                        QMessageBox::warning(this, "Конфликт смен", "Изменённое время пересекается с другой сменой волонтёра.\n\nВолонтёр: " + data.volunteerName(volunteerId) + "\nСмена: " + candidate.name);
                        return false;
                    }
                }
            }
        }
        return true;
    }
    void saveAssignment(const Assignment &value, const QString &existingId) {
        if (!validateAssignment(value, existingId)) return;
        const int index = findIndex(data.assignments, existingId);
        if (index >= 0) data.assignments[index] = value; else { Assignment saved = value; if (saved.id.isEmpty()) saved.id = makeId(); data.assignments.append(saved); }
        persistAndRefresh();
    }
    void addAssignment() { if (data.shifts.isEmpty() || data.volunteers.isEmpty()) { QMessageBox::warning(this, "Назначения", "Сначала создайте смены и добавьте волонтёров."); return; } AssignmentDialog d(this, data); if (d.exec() == QDialog::Accepted) { const Assignment *existing = data.assignmentForShift(d.value.shiftId); if (existing) { d.value.id = existing->id; saveAssignment(d.value, existing->id); } else saveAssignment(d.value, QString()); } }
    void editAssignment() { const int i = findIndex(data.assignments, selectedId(assignmentsTable)); if (i < 0) { requireSelection(assignmentsTable, "Изменение"); return; } AssignmentDialog d(this, data, &data.assignments[i]); if (d.exec() == QDialog::Accepted) { d.value.id = data.assignments[i].id; saveAssignment(d.value, data.assignments[i].id); } }
    void copyAssignment() { const int i = findIndex(data.assignments, selectedId(assignmentsTable)); if (i < 0) { requireSelection(assignmentsTable, "Копирование"); return; } Assignment copy = data.assignments[i]; copy.id = makeId(); saveAssignment(copy, QString()); }
    void deleteAssignment() { const int i = findIndex(data.assignments, selectedId(assignmentsTable)); if (i < 0) { requireSelection(assignmentsTable, "Удаление"); return; } if (QMessageBox::question(this, "Удалить назначение", "Удалить выбранное назначение волонтёров?") == QMessageBox::Yes) { data.assignments.removeAt(i); persistAndRefresh(); } }

    void addWorkType() { bool ok = false; const QString name = QInputDialog::getText(this, "Новый вид работ", "Название работ:", QLineEdit::Normal, QString(), &ok); if (ok && !name.trimmed().isEmpty()) { data.workTypes.append({makeId(), name.trimmed()}); persistAndRefresh(); } }
    void editWorkType() { const int i = findIndex(data.workTypes, selectedId(workTypesTable)); if (i < 0) { requireSelection(workTypesTable, "Изменение"); return; } bool ok = false; const QString name = QInputDialog::getText(this, "Изменение вида работ", "Название:", QLineEdit::Normal, data.workTypes[i].name, &ok); if (ok && !name.trimmed().isEmpty()) { data.workTypes[i].name = name.trimmed(); persistAndRefresh(); } }
    void copyWorkType() { const int i = findIndex(data.workTypes, selectedId(workTypesTable)); if (i < 0) { requireSelection(workTypesTable, "Копирование"); return; } WorkType copy = data.workTypes[i]; copy.id = makeId(); copy.name += " (копия)"; data.workTypes.append(copy); persistAndRefresh(); }
    void deleteWorkType() { const int i = findIndex(data.workTypes, selectedId(workTypesTable)); if (i < 0) { requireSelection(workTypesTable, "Удаление"); return; } for (const HelpRequest &r : data.helpRequests) if (r.workTypeId == data.workTypes[i].id) { QMessageBox::warning(this, "Удаление невозможно", "Вид работ используется в заявке."); return; } data.workTypes.removeAt(i); persistAndRefresh(); }

    void addEmployee() { ContactDialog d(this, "Новый сотрудник", "ФИО"); d.commentEdit->hide(); if (d.exec() == QDialog::Accepted) { data.employees.append({makeId(), d.nameEdit->text().trimmed(), d.phoneEdit->text().trimmed()}); persistAndRefresh(); } }
    void editEmployee() { const int i = findIndex(data.employees, selectedId(employeesTable)); if (i < 0) { requireSelection(employeesTable, "Изменение"); return; } ContactDialog d(this, "Редактирование сотрудника", "ФИО", data.employees[i].fullName, data.employees[i].phone); d.commentEdit->hide(); if (d.exec() == QDialog::Accepted) { data.employees[i].fullName = d.nameEdit->text().trimmed(); data.employees[i].phone = d.phoneEdit->text().trimmed(); persistAndRefresh(); } }
    void copyEmployee() { const int i = findIndex(data.employees, selectedId(employeesTable)); if (i < 0) { requireSelection(employeesTable, "Копирование"); return; } Employee copy = data.employees[i]; copy.id = makeId(); copy.fullName += " (копия)"; data.employees.append(copy); persistAndRefresh(); }
    void deleteEmployee() { const int i = findIndex(data.employees, selectedId(employeesTable)); if (i < 0) { requireSelection(employeesTable, "Удаление"); return; } for (const HelpRequest &r : data.helpRequests) if (r.responsibleType == "Сотрудник" && r.responsibleId == data.employees[i].id) { QMessageBox::warning(this, "Удаление невозможно", "Сотрудник указан ответственным в заявке на помощь."); return; } data.employees.removeAt(i); persistAndRefresh(); }

    void addHelpRequest() { if (data.workTypes.isEmpty() || data.sites.isEmpty()) { QMessageBox::warning(this, "Заявки", "Сначала создайте площадку и вид работ."); return; } HelpRequestDialog d(this, data); if (d.exec() == QDialog::Accepted) { HelpRequest item; item.id = makeId(); item.created = d.createdEdit->dateTime(); item.status = d.statusCombo->currentText(); item.workTypeId = d.workTypeCombo->currentData().toString(); item.siteId = d.siteCombo->currentData().toString(); item.roomId = d.roomCombo->currentData().toString(); item.expected = d.expectedEdit->dateTime(); item.urgent = d.urgentCheck->isChecked(); item.responsibleType = d.responsibleType(); item.responsibleId = d.responsibleId(); item.description = d.descriptionEdit->toPlainText(); item.done = d.doneCheck->isChecked(); data.helpRequests.append(item); persistAndRefresh(); } }
    void editHelpRequest() { editHelpRequest(selectedId(requestsTable)); }
    void editHelpRequest(const QString &id) { const int i = findIndex(data.helpRequests, id); if (i < 0) return; HelpRequestDialog d(this, data, &data.helpRequests[i]); if (d.exec() == QDialog::Accepted) { HelpRequest &item = data.helpRequests[i]; item.created = d.createdEdit->dateTime(); item.status = d.statusCombo->currentText(); item.workTypeId = d.workTypeCombo->currentData().toString(); item.siteId = d.siteCombo->currentData().toString(); item.roomId = d.roomCombo->currentData().toString(); item.expected = d.expectedEdit->dateTime(); item.urgent = d.urgentCheck->isChecked(); item.responsibleType = d.responsibleType(); item.responsibleId = d.responsibleId(); item.description = d.descriptionEdit->toPlainText(); item.done = d.doneCheck->isChecked(); if (item.done) item.status = "Выполнена"; persistAndRefresh(); } }
    void copyHelpRequest() { const int i = findIndex(data.helpRequests, selectedId(requestsTable)); if (i < 0) { requireSelection(requestsTable, "Копирование"); return; } HelpRequest copy = data.helpRequests[i]; copy.id = makeId(); copy.created = QDateTime::currentDateTime(); copy.status = "Новая"; copy.done = false; data.helpRequests.append(copy); persistAndRefresh(); }
    void deleteHelpRequest() { const int i = findIndex(data.helpRequests, selectedId(requestsTable)); if (i < 0) { requireSelection(requestsTable, "Удаление"); return; } if (QMessageBox::question(this, "Удалить заявку", "Удалить выбранную заявку?") == QMessageBox::Yes) { data.helpRequests.removeAt(i); persistAndRefresh(); } }
    void completeHelpRequest() { const int i = findIndex(data.helpRequests, selectedId(requestsTable)); if (i < 0) { requireSelection(requestsTable, "Выполнение"); return; } data.helpRequests[i].done = true; data.helpRequests[i].status = "Выполнена"; persistAndRefresh(); }

    void addLostItem() { if (data.rooms.isEmpty()) { QMessageBox::warning(this, "Бюро находок", "Сначала создайте помещение."); return; } LostItemDialog d(this, data); if (d.exec() == QDialog::Accepted) { LostItem item; item.id = makeId(); item.foundAt = d.foundEdit->dateTime(); item.name = d.nameEdit->text().trimmed(); item.roomId = d.roomCombo->currentData().toString(); item.description = d.descriptionEdit->toPlainText(); item.status = d.statusCombo->currentText(); if (item.status == "Возвращена владельцу") { item.returnedAt = d.returnedEdit->dateTime(); item.returnedTo = d.returnedToEdit->text().trimmed(); } data.lostItems.append(item); persistAndRefresh(); } }
    void editLostItem() { const int i = findIndex(data.lostItems, selectedId(lostItemsTable)); if (i < 0) { requireSelection(lostItemsTable, "Изменение"); return; } LostItemDialog d(this, data, &data.lostItems[i]); if (d.exec() == QDialog::Accepted) { LostItem &item = data.lostItems[i]; item.foundAt = d.foundEdit->dateTime(); item.name = d.nameEdit->text().trimmed(); item.roomId = d.roomCombo->currentData().toString(); item.description = d.descriptionEdit->toPlainText(); item.status = d.statusCombo->currentText(); item.returnedAt = item.status == "Возвращена владельцу" ? d.returnedEdit->dateTime() : QDateTime(); item.returnedTo = item.status == "Возвращена владельцу" ? d.returnedToEdit->text().trimmed() : QString(); persistAndRefresh(); } }
    void copyLostItem() { const int i = findIndex(data.lostItems, selectedId(lostItemsTable)); if (i < 0) { requireSelection(lostItemsTable, "Копирование"); return; } LostItem copy = data.lostItems[i]; copy.id = makeId(); copy.name += " (копия)"; copy.status = "На хранении"; copy.returnedAt = QDateTime(); copy.returnedTo.clear(); data.lostItems.append(copy); persistAndRefresh(); }
    void deleteLostItem() { const int i = findIndex(data.lostItems, selectedId(lostItemsTable)); if (i < 0) { requireSelection(lostItemsTable, "Удаление"); return; } if (QMessageBox::question(this, "Удалить находку", "Удалить выбранную запись?") == QMessageBox::Yes) { data.lostItems.removeAt(i); persistAndRefresh(); } }

    void closeEvent(QCloseEvent *event) override {
        if (!data.save()) {
            QMessageBox::critical(this, "Ошибка сохранения", "Не удалось сохранить данные. Закрытие отменено, чтобы вы могли проверить доступ к папке данных.");
            event->ignore();
            return;
        }
        QMainWindow::closeEvent(event);
    }
};

} // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("PultOrganizatora");
    QApplication::setOrganizationName("FutureCode");
    QApplication::setStyle("Fusion");
    MainWindow window; window.show();
    return app.exec();
}
