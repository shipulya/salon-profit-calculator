// menu.cpp — общий алгоритм меню, начальное меню и операции, общие для ролей
#include "menu.h"

#include <fstream>
#include <iostream>
#include <new>

#include "factory.h"
#include "profit.h"
#include "views.h"

namespace salon {

using std::cout;

// ── Menu ──────────────────────────────────────────────────────────────────
void Menu::run() { loop(title(), items(), exitText()); }

void Menu::loop(const std::string& title, const std::vector<MenuItem>& items, const std::string& exitText) {
    std::vector<std::string> names;
    for (const MenuItem& item : items) names.push_back(item.text);
    while (true) {
        int choice = console::menu(title, names, exitText);
        if (choice == 0) return;
        const MenuItem& item = items[static_cast<std::size_t>(choice - 1)];
        try {
            item.action();
        } catch (const AppException& exception) {            // любая ошибка приложения не прерывает работу
            console::error(exception);
        } catch (const std::bad_alloc&) {
            console::error("недостаточно памяти для выполнения операции");
        }
        if (item.pauseAfter) console::pause();
    }
}

MenuItem Menu::submenu(const std::string& title, std::vector<MenuItem> items) {
    return {title, [title, items]() { loop(title, items, "Назад"); }, false};
}

// ── StartMenu ─────────────────────────────────────────────────────────────
std::string StartMenu::title() const { return store_.settings().salonName() + " – расчёт прибыли от оказания услуг"; }

std::vector<MenuItem> StartMenu::items() {
    return {{"Вход в систему", [this] { login(); }, false},
            {"Регистрация клиента", [this] { registerClient(); }, false},
            {"О программе", [this] { about(); }}};
}

void StartMenu::login() {
    for (int attempt = 1; attempt <= User::MAX_LOGIN_ATTEMPTS; ++attempt) {
        std::string login = console::readLine("Логин: ");
        std::string password = console::readPassword("Пароль: ");
        std::shared_ptr<User> user = store_.findUserByLogin(login);
        if (user && user->checkPassword(password)) {
            if (!user->active()) {
                throw AuthException("учётная запись заблокирована, обратитесь к администратору");
            }
            openSession(user);
            return;
        }
        int left = User::MAX_LOGIN_ATTEMPTS - attempt;
        console::info("[!] Неверный логин или пароль. Осталось попыток: " + std::to_string(left));
    }
    throw AuthException("превышено число попыток входа");
}

void StartMenu::openSession(const std::shared_ptr<User>& user) {
    console::success("Вход выполнен: " + user->fullName() + " (" + user->roleName() + ")");
    std::unique_ptr<UserMenu> menu = makeMenu(store_, user);  // умный указатель владеет объектом меню
    menu->run();                                              // виртуальные title() и items() зависят от роли
    console::info("Сеанс пользователя «" + user->login() + "» завершён.");
}

void StartMenu::registerClient() {
    console::title("Регистрация нового клиента");
    auto client = std::make_shared<Client>();
    console::askUntilValid([] { return console::readLine("Логин (3–20 латинских букв и цифр): "); },
                           [this, &client](const std::string& login) {
                               if (store_.findUserByLogin(login)) {
                                   throw ValidationException("логин «" + login + "» уже занят");
                               }
                               client->setLogin(login);
                           });
    console::askUntilValid([] { return console::readPassword("Пароль (4–32 символа): "); },
                           [&client](const std::string& password) {
                               if (console::readPassword("Повторите пароль: ") != password) {
                                   throw ValidationException("введённые пароли не совпадают");
                               }
                               client->setPassword(password);
                           });
    console::askUntilValid([] { return console::readLine("Фамилия, имя, отчество: "); },
                           [&client](const std::string& name) { client->setFullName(name); });
    console::askUntilValid([] { return console::readLine("Телефон (+375XXXXXXXXX): "); },
                           [&client](const std::string& phone) { client->setPhone(phone); });
    client->setRegDate(Date::today());
    store_.users().add(client);
    store_.saveUsers();
    console::success("Регистрация завершена.");
    openSession(client);
}

void StartMenu::about() const {
    console::title("О программе");
    cout << "Автоматизированная система расчёта прибыли от оказания услуг в салоне красоты.\n"
         << "Курсовой проект по дисциплине «Объектно-ориентированное проектирование и программирование».\n\n"
         << "Каталог данных: " << store_.dataDir().u8string() << '\n'
         << "Учётных записей: " << store_.users().size() << ", услуг: " << store_.services().size()
         << ", мастеров: " << store_.masters().size() << ", заказов: " << store_.orders().size()
         << ", расходов: " << store_.expenses().size() << '\n'
         << "Объектов данных в памяти: " << Entity::liveObjects() << '\n';
}

std::unique_ptr<UserMenu> makeMenu(DataStore& store, const std::shared_ptr<User>& user) {
    switch (user->role()) {
        case Role::Admin:
            return std::make_unique<AdminMenu>(store, user);
        case Role::Manager:
            return std::make_unique<ManagerMenu>(store, user);
        case Role::Client:
            return std::make_unique<ClientMenu>(store, user);
    }
    throw AuthException("для роли пользователя не определено меню");
}

// ── UserMenu ──────────────────────────────────────────────────────────────
std::string UserMenu::title() const { return user_->roleName() + ": " + user_->fullName(); }

void UserMenu::changePassword() {
    if (!user_->checkPassword(console::readPassword("Текущий пароль: "))) {
        throw AuthException("текущий пароль введён неверно");
    }
    std::string password = console::readPassword("Новый пароль (4–32 символа): ");
    User::validatePassword(password);
    if (console::readPassword("Повторите новый пароль: ") != password) {
        throw ValidationException("введённые пароли не совпадают");
    }
    user_->setPassword(password);
    store_.saveUsers();
    console::success("Пароль изменён.");
}

void UserMenu::showProfile() const {
    console::title("Мой профиль");
    cout << "Логин:    " << user_->login() << '\n'
         << "Роль:     " << user_->roleName() << '\n'
         << "ФИО:      " << user_->fullName() << '\n'
         << "Телефон:  " << user_->phone() << '\n'
         << "Сведения: " << user_->details() << '\n';
}

void UserMenu::profitReport() const {
    console::title("Расчёт прибыли за период");
    Date today = Date::today();
    Date from = console::readDate("Начало периода", Date(1, today.month(), today.year()));
    Date to = console::readDate("Конец периода", today);
    ProfitReport report = ProfitCalculator(store_).calculate(from, to);
    cout << '\n' << report;
    if (!console::confirm("\nСохранить отчёт в файл?")) return;

    std::filesystem::path path =
        store_.reportsDir() / ("profit_" + from.toString() + "_" + to.toString() + ".txt");
    std::ofstream file(path);
    if (!file) throw FileException(path.filename().u8string(), "не удалось создать файл отчёта");
    file << report;
    file.close();
    if (file.fail()) throw FileException(path.filename().u8string(), "ошибка записи отчёта");
    console::success("Отчёт сохранён: " + path.u8string());
}

void UserMenu::saveReceipt(const Order& order) const {
    std::filesystem::path path = store_.reportsDir() / ("receipt_" + std::to_string(order.id()) + ".txt");
    std::ofstream file(path);
    if (!file) throw FileException(path.filename().u8string(), "не удалось создать файл чека");
    view::printReceipt(file, order, store_);
    file.close();
    if (file.fail()) throw FileException(path.filename().u8string(), "ошибка записи чека");
    console::success("Чек сохранён: " + path.u8string());
}

void UserMenu::createOrder(const Client& client, bool byClient) {
    // 1. Вид услуг и мастер соответствующей специализации
    Category category = console::choose("Вид услуг:", allCategories(), categoryName);
    auto masters = store_.masters().filter(
        [category](const Master& master) { return master.active() && master.category() == category; });
    if (masters.empty()) {
        throw NotFoundException("нет работающих мастеров по виду услуг «" + categoryName(category) + "»");
    }
    auto services = store_.services().filter(
        [category](const Service& service) { return service.active() && service.category() == category; });
    if (services.empty()) {
        throw NotFoundException("в прейскуранте нет услуг вида «" + categoryName(category) + "»");
    }
    cout << "\nМастера:\n";
    view::printMasters(cout, masters);
    std::shared_ptr<Master> master = pick(store_.masters(), "Номер мастера");
    if (!master) return;
    if (!master->active() || master->category() != category) {
        throw ValidationException("выбранный мастер не оказывает услуги этого вида");
    }

    // 2. Состав заказа
    auto order = std::make_shared<Order>();
    order->setClientId(client.id());
    order->setMasterId(master->id());
    order->setMasterPercent(master->percent());
    order->setDiscount(client.discount());
    cout << "\nУслуги:\n";
    view::printServices(cout, services, false);
    while (order->items().size() < Order::MAX_ITEMS) {
        std::shared_ptr<Service> service;
        try {
            service = pick(store_.services(), "Номер услуги для добавления в заказ");
        } catch (const NotFoundException& exception) {       // ошибка в номере не прерывает оформление
            console::error(exception);
            continue;
        }
        if (!service) break;
        if (!service->active() || service->category() != category) {
            console::error("услуга не относится к выбранному виду или снята с продажи");
            continue;
        }
        *order += *service;                                  // перегруженный оператор +=
        console::info("Добавлено: " + service->name() + ". Позиций в заказе: " +
                      std::to_string(order->items().size()));
    }
    if (order->items().empty()) {
        console::info("Заказ не оформлен: не выбрано ни одной услуги.");
        return;
    }

    // 3. Дата и скидка
    Date today = Date::today();
    console::askUntilValid([&today] { return console::readDate("Дата оказания услуг", today); },
                           [&order, &today, byClient](const Date& date) {
                               if (byClient && date < today) {
                                   throw ValidationException("дата визита не может быть раньше текущей");
                               }
                               order->setDate(date);
                           });
    if (!byClient) {
        order->setDiscount(console::readNumber<double>("Скидка, %", 0.0, Client::MAX_DISCOUNT, client.discount()));
    }

    // 4. Подтверждение и сохранение
    order->setId(store_.orders().nextId());
    cout << '\n';
    view::printReceipt(cout, *order, store_);
    if (!console::confirm("Оформить заказ?")) {
        console::info("Оформление заказа отменено.");
        return;
    }
    store_.orders().add(order);
    store_.saveOrders();
    console::success("Заказ № " + std::to_string(order->id()) + " оформлен.");
    saveReceipt(*order);
}

// ── обозреватели списков ──────────────────────────────────────────────────
Browser<Service> UserMenu::serviceBrowser(bool staff) const {
    const DataStore& store = store_;
    Browser<Service> browser(
        staff ? "Справочник услуг" : "Прейскурант салона",
        [&store, staff] {
            return store.services().filter([staff](const Service& service) { return staff || service.active(); });
        },
        [staff](const Browser<Service>::List& list) { view::printServices(cout, list, staff); });
    browser.searchBy("часть наименования", [](const Service& service, const std::string& query) {
               return util::containsIgnoreCase(service.name(), query);
           })
        .sortBy("Наименование", [](const Service& a, const Service& b) {
            return util::toLower(a.name()) < util::toLower(b.name());
        })
        .sortBy("Цена", [](const Service& a, const Service& b) { return a.price() < b.price(); })
        .sortBy("Длительность", [](const Service& a, const Service& b) { return a.duration() < b.duration(); })
        .filterBy("Вид услуги", []() -> Browser<Service>::Predicate {
            Category category = console::choose("Вид услуг:", allCategories(), categoryName);
            return [category](const Service& service) { return service.category() == category; };
        })
        .filterBy("Диапазон цен", []() -> Browser<Service>::Predicate {
            double low = console::readNumber<double>("Цена от, руб.: ", 0.0, 10000.0);
            double high = console::readNumber<double>("Цена до, руб.: ", low, 10000.0);
            return [low, high](const Service& service) { return service.price() >= low && service.price() <= high; };
        });
    if (staff) {
        browser.sortBy("Материальные затраты", [](const Service& a, const Service& b) {
            return a.materialCost() < b.materialCost();
        });
    }
    return browser;
}

Browser<Master> UserMenu::masterBrowser() const {
    const DataStore& store = store_;
    Browser<Master> browser(
        "Справочник мастеров", [&store] { return store.masters().all(); },
        [](const Browser<Master>::List& list) { view::printMasters(cout, list); });
    browser.searchBy("часть ФИО", [](const Master& master, const std::string& query) {
               return util::containsIgnoreCase(master.fullName(), query);
           })
        .sortBy("ФИО", [](const Master& a, const Master& b) {
            return util::toLower(a.fullName()) < util::toLower(b.fullName());
        })
        .sortBy("Процент оплаты", [](const Master& a, const Master& b) { return a.percent() < b.percent(); })
        .sortBy("Стаж", [](const Master& a, const Master& b) { return a.experience() < b.experience(); })
        .filterBy("Специализация", []() -> Browser<Master>::Predicate {
            Category category = console::choose("Специализация:", allCategories(), categoryName);
            return [category](const Master& master) { return master.category() == category; };
        })
        .filterBy("Только работающие", []() -> Browser<Master>::Predicate {
            return [](const Master& master) { return master.active(); };
        });
    return browser;
}

Browser<Order> UserMenu::orderBrowser(int clientId) const {
    const DataStore& store = store_;
    Browser<Order> browser(
        clientId > 0 ? "Мои заказы" : "Журнал заказов",
        [&store, clientId] {
            return store.orders().filter(
                [clientId](const Order& order) { return clientId == 0 || order.clientId() == clientId; });
        },
        [&store](const Browser<Order>::List& list) { view::printOrders(cout, list, store); });
    browser.searchBy("часть ФИО клиента, мастера или названия услуги",
                     [&store](const Order& order, const std::string& query) {
                         if (util::containsIgnoreCase(store.clientName(order.clientId()), query)) return true;
                         if (util::containsIgnoreCase(store.masterName(order.masterId()), query)) return true;
                         for (const OrderItem& item : order.items()) {
                             if (util::containsIgnoreCase(item.serviceName, query)) return true;
                         }
                         return false;
                     })
        .sortBy("Дата", [](const Order& a, const Order& b) { return a < b; })   // перегруженный оператор <
        .sortBy("Номер", [](const Order& a, const Order& b) { return a.id() < b.id(); })
        .sortBy("Сумма", [](const Order& a, const Order& b) { return a.revenue() < b.revenue(); })
        .filterBy("Статус", []() -> Browser<Order>::Predicate {
            OrderStatus status = console::choose(
                "Статус:", std::vector<OrderStatus>{OrderStatus::New, OrderStatus::Done, OrderStatus::Cancelled},
                statusName);
            return [status](const Order& order) { return order.status() == status; };
        })
        .filterBy("Период", []() -> Browser<Order>::Predicate {
            Date from = console::readDate("Начало периода (ДД.ММ.ГГГГ): ");
            Date to = console::readDate("Конец периода (ДД.ММ.ГГГГ): ");
            if (to < from) throw ValidationException("конец периода раньше его начала");
            return [from, to](const Order& order) { return order.date() >= from && order.date() <= to; };
        });
    if (clientId == 0) {
        browser.filterBy("Мастер", [&store]() -> Browser<Order>::Predicate {
            view::printMasters(cout, store.masters().all());
            int masterId = console::readNumber<int>("Номер мастера: ", 1, 1000000);
            return [masterId](const Order& order) { return order.masterId() == masterId; };
        });
    }
    return browser;
}

}  // namespace salon
