// admin_menu.cpp — функции администратора: учётные записи, справочники услуг и мастеров, настройки
#include <iostream>

#include "factory.h"
#include "menu.h"
#include "views.h"

namespace salon {

using std::cout;

std::vector<MenuItem> AdminMenu::items() {
    return {
        submenu("Учётные записи пользователей",
                {{"Просмотр, поиск, сортировка, фильтрация", [this] { userBrowser().run(); }, false},
                 {"Добавить учётную запись", [this] { addUser(); }},
                 {"Редактировать учётную запись", [this] { editUser(); }},
                 {"Заблокировать или разблокировать", [this] { toggleUser(); }},
                 {"Назначить новый пароль", [this] { resetPassword(); }},
                 {"Удалить учётную запись", [this] { deleteUser(); }}}),
        submenu("Справочник услуг",
                {{"Просмотр, поиск, сортировка, фильтрация", [this] { serviceBrowser(true).run(); }, false},
                 {"Добавить услугу", [this] { addService(); }},
                 {"Редактировать услугу", [this] { editService(); }},
                 {"Снять с продажи или вернуть в прейскурант", [this] { toggleService(); }},
                 {"Удалить услугу", [this] { deleteService(); }}}),
        submenu("Справочник мастеров",
                {{"Просмотр, поиск, сортировка, фильтрация", [this] { masterBrowser().run(); }, false},
                 {"Добавить мастера", [this] { addMaster(); }},
                 {"Редактировать мастера", [this] { editMaster(); }},
                 {"Отметить уволенным или работающим", [this] { toggleMaster(); }},
                 {"Удалить мастера", [this] { deleteMaster(); }}}),
        {"Журнал заказов", [this] { orderBrowser().run(); }, false},
        {"Расчёт прибыли за период", [this] { profitReport(); }},
        {"Настройки салона", [this] { editSettings(); }},
        {"Мой профиль", [this] { showProfile(); }},
        {"Сменить пароль", [this] { changePassword(); }},
    };
}

// ── учётные записи ────────────────────────────────────────────────────────
Browser<User> AdminMenu::userBrowser() const {
    const DataStore& store = store_;
    Browser<User> browser(
        "Учётные записи", [&store] { return store.users().all(); },
        [](const Browser<User>::List& list) { view::printUsers(cout, list); });
    browser.searchBy("часть логина или ФИО", [](const User& user, const std::string& query) {
               return util::containsIgnoreCase(user.login(), query) ||
                      util::containsIgnoreCase(user.fullName(), query);
           })
        .sortBy("Логин", [](const User& a, const User& b) { return a.login() < b.login(); })
        .sortBy("ФИО", [](const User& a, const User& b) {
            return util::toLower(a.fullName()) < util::toLower(b.fullName());
        })
        .sortBy("Роль", [](const User& a, const User& b) { return a.role() < b.role(); })
        .filterBy("Роль", []() -> Browser<User>::Predicate {
            Role role = console::choose("Роль:", std::vector<Role>{Role::Admin, Role::Manager, Role::Client},
                                        [](Role value) { return UserFactory::create(value)->roleName(); });
            return [role](const User& user) { return user.role() == role; };
        })
        .filterBy("Заблокированные", []() -> Browser<User>::Predicate {
            return [](const User& user) { return !user.active(); };
        });
    return browser;
}

std::size_t AdminMenu::activeAdmins() const {
    return store_.users().count([](const User& user) { return user.role() == Role::Admin && user.active(); });
}

void AdminMenu::addUser() {
    console::title("Новая учётная запись");
    Role role = console::choose("Роль:", std::vector<Role>{Role::Admin, Role::Manager, Role::Client},
                                [](Role value) { return UserFactory::create(value)->roleName(); });
    std::shared_ptr<User> user = UserFactory::create(role);   // «Фабричный метод»
    console::askUntilValid([] { return console::readLine("Логин (3–20 латинских букв и цифр): "); },
                           [this, &user](const std::string& login) {
                               if (store_.findUserByLogin(login)) {
                                   throw ValidationException("логин «" + login + "» уже занят");
                               }
                               user->setLogin(login);
                           });
    console::askUntilValid([] { return console::readPassword("Пароль (4–32 символа): "); },
                           [&user](const std::string& password) { user->setPassword(password); });
    console::askUntilValid([] { return console::readLine("Фамилия, имя, отчество: "); },
                           [&user](const std::string& name) { user->setFullName(name); });
    console::askUntilValid([] { return console::readLine("Телефон (+375XXXXXXXXX): "); },
                           [&user](const std::string& phone) { user->setPhone(phone); });

    // дополнительные сведения зависят от фактического класса объекта
    if (auto employee = std::dynamic_pointer_cast<Employee>(user)) {
        console::askUntilValid([] { return console::readLine("Должность: "); },
                               [&employee](const std::string& position) { employee->setPosition(position); });
        employee->setHireDate(console::readDate("Дата приёма на работу", Date::today()));
    } else if (auto client = std::dynamic_pointer_cast<Client>(user)) {
        client->setDiscount(console::readNumber<double>("Скидка клиента, %: ", 0.0, Client::MAX_DISCOUNT));
        client->setRegDate(Date::today());
    }
    store_.users().add(user);
    store_.saveUsers();
    console::success("Учётная запись «" + user->login() + "» создана, номер " + std::to_string(user->id()) + ".");
}

void AdminMenu::editUser() {
    view::printUsers(cout, store_.users().all());
    std::shared_ptr<User> user = pick(store_.users(), "Номер учётной записи");
    if (!user) return;
    console::info("Пустой ввод оставляет текущее значение.");
    console::askUntilValid([&user] { return console::readText("ФИО", 0, 60, user->fullName()); },
                           [&user](const std::string& name) { user->setFullName(name); });
    console::askUntilValid([&user] { return console::readText("Телефон", 0, 13, user->phone()); },
                           [&user](const std::string& phone) { user->setPhone(phone); });
    if (auto employee = std::dynamic_pointer_cast<Employee>(user)) {
        console::askUntilValid(
            [&employee] { return console::readText("Должность", 0, 40, employee->position()); },
            [&employee](const std::string& position) { employee->setPosition(position); });
        employee->setHireDate(console::readDate("Дата приёма на работу", employee->hireDate()));
    } else if (auto client = std::dynamic_pointer_cast<Client>(user)) {
        client->setDiscount(
            console::readNumber<double>("Скидка клиента, %", 0.0, Client::MAX_DISCOUNT, client->discount()));
    }
    store_.saveUsers();
    console::success("Изменения сохранены.");
}

void AdminMenu::toggleUser() {
    view::printUsers(cout, store_.users().all());
    std::shared_ptr<User> user = pick(store_.users(), "Номер учётной записи");
    if (!user) return;
    if (user->id() == user_->id()) throw AuthException("нельзя заблокировать собственную учётную запись");
    if (user->active() && user->role() == Role::Admin && activeAdmins() <= 1) {
        throw ValidationException("в системе должен оставаться хотя бы один действующий администратор");
    }
    user->setActive(!user->active());
    store_.saveUsers();
    console::success(std::string("Учётная запись «") + user->login() +
                     (user->active() ? "» разблокирована." : "» заблокирована."));
}

void AdminMenu::resetPassword() {
    view::printUsers(cout, store_.users().all());
    std::shared_ptr<User> user = pick(store_.users(), "Номер учётной записи");
    if (!user) return;
    console::askUntilValid([] { return console::readPassword("Новый пароль (4–32 символа): "); },
                           [&user](const std::string& password) { user->setPassword(password); });
    store_.saveUsers();
    console::success("Пароль пользователя «" + user->login() + "» изменён.");
}

void AdminMenu::deleteUser() {
    view::printUsers(cout, store_.users().all());
    std::shared_ptr<User> user = pick(store_.users(), "Номер учётной записи");
    if (!user) return;
    if (user->id() == user_->id()) throw AuthException("нельзя удалить собственную учётную запись");
    if (user->role() == Role::Client && store_.clientHasOrders(user->id())) {
        throw ValidationException("у клиента есть заказы; вместо удаления заблокируйте учётную запись");
    }
    if (user->role() == Role::Admin && user->active() && activeAdmins() <= 1) {
        throw ValidationException("в системе должен оставаться хотя бы один действующий администратор");
    }
    if (!console::confirm("Удалить учётную запись «" + user->login() + "» (" + user->fullName() + ")?")) return;
    store_.users().remove(user->id());
    store_.saveUsers();
    console::success("Учётная запись удалена.");
}

// ── услуги ────────────────────────────────────────────────────────────────
namespace {
// параметры затрат запрашиваются по названиям, которые возвращают виртуальные функции класса услуги
void askParams(Service& service, bool editing) {
    console::askUntilValid(
        [&service, editing] {
            double first = editing ? console::readNumber<double>(service.param1Name(), 0.0, 10000.0, service.param1())
                                   : console::readNumber<double>(service.param1Name() + ": ", 0.0, 10000.0);
            double second = editing ? console::readNumber<double>(service.param2Name(), 0.0, 10000.0, service.param2())
                                    : console::readNumber<double>(service.param2Name() + ": ", 0.0, 10000.0);
            return std::make_pair(first, second);
        },
        [&service](const std::pair<double, double>& params) { service.setParams(params.first, params.second); });
}
}  // namespace

void AdminMenu::addService() {
    console::title("Новая услуга");
    Category category = console::choose("Вид услуги:", allCategories(), categoryName);
    std::shared_ptr<Service> service = ServiceFactory::create(category);
    console::askUntilValid([] { return console::readLine("Наименование: "); },
                           [&service](const std::string& name) { service->setName(name); });
    service->setPrice(console::readNumber<double>("Цена, руб.: ", 0.01, 10000.0));
    service->setDuration(console::readNumber<int>("Длительность, мин: ", 5, 480));
    askParams(*service, false);
    store_.services().add(service);
    store_.saveServices();
    console::success("Услуга добавлена, номер " + std::to_string(service->id()) + ". " + service->costDetails());
}

void AdminMenu::editService() {
    view::printServices(cout, store_.services().all(), true);
    std::shared_ptr<Service> service = pick(store_.services(), "Номер услуги");
    if (!service) return;
    console::info("Пустой ввод оставляет текущее значение.");
    console::askUntilValid([&service] { return console::readText("Наименование", 0, 60, service->name()); },
                           [&service](const std::string& name) { service->setName(name); });
    service->setPrice(console::readNumber<double>("Цена, руб.", 0.01, 10000.0, service->price()));
    service->setDuration(console::readNumber<int>("Длительность, мин", 5, 480, service->duration()));
    askParams(*service, true);
    store_.saveServices();
    console::success("Изменения сохранены. " + service->costDetails());
}

void AdminMenu::toggleService() {
    view::printServices(cout, store_.services().all(), true);
    std::shared_ptr<Service> service = pick(store_.services(), "Номер услуги");
    if (!service) return;
    service->setActive(!service->active());
    store_.saveServices();
    console::success("Услуга «" + service->name() +
                     (service->active() ? "» возвращена в прейскурант." : "» снята с продажи."));
}

void AdminMenu::deleteService() {
    view::printServices(cout, store_.services().all(), true);
    std::shared_ptr<Service> service = pick(store_.services(), "Номер услуги");
    if (!service) return;
    if (store_.serviceHasOrders(service->id())) {
        throw ValidationException("услуга входит в заказы; вместо удаления снимите её с продажи");
    }
    if (!console::confirm("Удалить услугу «" + service->name() + "»?")) return;
    store_.services().remove(service->id());
    store_.saveServices();
    console::success("Услуга удалена.");
}

// ── мастера ───────────────────────────────────────────────────────────────
void AdminMenu::addMaster() {
    console::title("Новый мастер");
    auto master = std::make_shared<Master>();
    console::askUntilValid([] { return console::readLine("Фамилия, имя, отчество: "); },
                           [&master](const std::string& name) { master->setFullName(name); });
    master->setCategory(console::choose("Специализация:", allCategories(), categoryName));
    master->setPercent(console::readNumber<double>("Процент оплаты труда (10–70): ", 10.0, 70.0));
    master->setExperience(console::readNumber<int>("Стаж, лет: ", 0, 60));
    console::askUntilValid([] { return console::readLine("Телефон (+375XXXXXXXXX): "); },
                           [&master](const std::string& phone) { master->setPhone(phone); });
    store_.masters().add(master);
    store_.saveMasters();
    console::success("Мастер добавлен, номер " + std::to_string(master->id()) + ".");
}

void AdminMenu::editMaster() {
    view::printMasters(cout, store_.masters().all());
    std::shared_ptr<Master> master = pick(store_.masters(), "Номер мастера");
    if (!master) return;
    console::info("Пустой ввод оставляет текущее значение.");
    console::askUntilValid([&master] { return console::readText("ФИО", 0, 60, master->fullName()); },
                           [&master](const std::string& name) { master->setFullName(name); });
    if (console::confirm("Изменить специализацию (" + categoryName(master->category()) + ")?")) {
        master->setCategory(console::choose("Специализация:", allCategories(), categoryName));
    }
    master->setPercent(console::readNumber<double>("Процент оплаты труда", 10.0, 70.0, master->percent()));
    master->setExperience(console::readNumber<int>("Стаж, лет", 0, 60, master->experience()));
    console::askUntilValid([&master] { return console::readText("Телефон", 0, 13, master->phone()); },
                           [&master](const std::string& phone) { master->setPhone(phone); });
    store_.saveMasters();
    console::success("Изменения сохранены.");
}

void AdminMenu::toggleMaster() {
    view::printMasters(cout, store_.masters().all());
    std::shared_ptr<Master> master = pick(store_.masters(), "Номер мастера");
    if (!master) return;
    master->setActive(!master->active());
    store_.saveMasters();
    console::success("Мастер " + master->fullName() + (master->active() ? " отмечен работающим." : " отмечен уволенным."));
}

void AdminMenu::deleteMaster() {
    view::printMasters(cout, store_.masters().all());
    std::shared_ptr<Master> master = pick(store_.masters(), "Номер мастера");
    if (!master) return;
    if (store_.masterHasOrders(master->id())) {
        throw ValidationException("мастер указан в заказах; вместо удаления отметьте его уволенным");
    }
    if (!console::confirm("Удалить мастера " + master->fullName() + "?")) return;
    store_.masters().remove(master->id());
    store_.saveMasters();
    console::success("Мастер удалён.");
}

// ── настройки ─────────────────────────────────────────────────────────────
void AdminMenu::editSettings() {
    console::title("Настройки салона");
    Settings& settings = store_.settings();
    console::info("Пустой ввод оставляет текущее значение.");
    console::askUntilValid([&settings] { return console::readText("Название салона", 0, 60, settings.salonName()); },
                           [&settings](const std::string& name) { settings.setSalonName(name); });
    settings.setTaxRate(console::readNumber<double>("Ставка налога при УСН, %", 0.0, 50.0, settings.taxRate()));
    store_.saveSettings();
    console::success("Настройки сохранены.");
}

}  // namespace salon
