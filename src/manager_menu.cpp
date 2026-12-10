// manager_menu.cpp — функции менеджера салона: заказы, постоянные расходы, клиенты
#include <iostream>

#include "menu.h"
#include "views.h"

namespace salon {

using std::cout;

std::vector<MenuItem> ManagerMenu::items() {
    return {
        submenu("Заказы",
                {{"Журнал заказов: просмотр, поиск, сортировка, фильтрация", [this] { orderBrowser().run(); }, false},
                 {"Оформить заказ", [this] { newOrder(); }},
                 {"Показать чек и прибыль по заказу", [this] { showOrder(); }},
                 {"Изменить заказ", [this] { editOrder(); }},
                 {"Отметить заказ выполненным", [this] { changeStatus(OrderStatus::Done); }},
                 {"Отменить заказ", [this] { changeStatus(OrderStatus::Cancelled); }},
                 {"Удалить заказ", [this] { deleteOrder(); }}}),
        submenu("Постоянные расходы салона",
                {{"Просмотр, поиск, сортировка, фильтрация", [this] { expenseBrowser().run(); }, false},
                 {"Добавить расход", [this] { addExpense(); }},
                 {"Редактировать расход", [this] { editExpense(); }},
                 {"Удалить расход", [this] { deleteExpense(); }}}),
        submenu("Справочники и клиенты",
                {{"Услуги", [this] { serviceBrowser(true).run(); }, false},
                 {"Мастера", [this] { masterBrowser().run(); }, false},
                 {"Список клиентов", [this] { showClients(); }},
                 {"Установить скидку клиенту", [this] { setClientDiscount(); }}}),
        {"Расчёт прибыли за период", [this] { profitReport(); }},
        {"Мой профиль", [this] { showProfile(); }},
        {"Сменить пароль", [this] { changePassword(); }},
    };
}

// ── заказы ────────────────────────────────────────────────────────────────
void ManagerMenu::newOrder() {
    console::title("Оформление заказа");
    showClients();
    std::shared_ptr<User> user = pick(store_.users(), "Номер клиента");
    if (!user) return;
    auto client = std::dynamic_pointer_cast<Client>(user);   // заказ оформляется только на клиента
    if (!client) throw ValidationException("выбранная учётная запись не является клиентом");
    if (!client->active()) throw ValidationException("учётная запись клиента заблокирована");
    createOrder(*client, false);
}

void ManagerMenu::showOrder() const {
    std::shared_ptr<Order> order = pick(store_.orders(), "Номер заказа");
    if (!order) return;
    view::printReceipt(cout, *order, store_, true);
}

void ManagerMenu::editOrder() {
    view::printOrders(cout, store_.orders().filter([](const Order& o) { return o.status() == OrderStatus::New; }),
                      store_);
    std::shared_ptr<Order> order = pick(store_.orders(), "Номер заказа");
    if (!order) return;
    if (order->status() != OrderStatus::New) {
        throw ValidationException("изменять можно только заказы в статусе «" + statusName(OrderStatus::New) + "»");
    }
    // изменения вносятся в копию: при ошибке исходный заказ остаётся прежним
    Order draft = *order;
    view::printReceipt(cout, draft, store_, true);
    console::info("Пустой ввод оставляет текущее значение.");
    draft.setDate(console::readDate("Дата оказания услуг", draft.date()));
    draft.setDiscount(console::readNumber<double>("Скидка, %", 0.0, Client::MAX_DISCOUNT, draft.discount()));

    if (draft.items().size() < Order::MAX_ITEMS && console::confirm("Добавить услугу в заказ?")) {
        Category category = store_.masters().get(draft.masterId())->category();
        view::printServices(cout,
                            store_.services().filter([category](const Service& service) {
                                return service.active() && service.category() == category;
                            }),
                            false);
        std::shared_ptr<Service> service = pick(store_.services(), "Номер услуги");
        if (service) {
            if (!service->active() || service->category() != category) {
                throw ValidationException("услуга не соответствует специализации мастера или снята с продажи");
            }
            draft += *service;
        }
    }
    if (draft.items().size() > 1 && console::confirm("Удалить позицию из заказа?")) {
        int number = console::readNumber<int>("Номер позиции в чеке: ", 1, static_cast<int>(draft.items().size()));
        draft.removeItem(static_cast<std::size_t>(number - 1));
    }
    *order = draft;
    store_.saveOrders();
    view::printReceipt(cout, *order, store_, true);
    console::success("Заказ изменён.");
}

void ManagerMenu::changeStatus(OrderStatus status) {
    view::printOrders(cout, store_.orders().filter([](const Order& o) { return o.status() == OrderStatus::New; }),
                      store_);
    std::shared_ptr<Order> order = pick(store_.orders(), "Номер заказа");
    if (!order) return;
    if (status == OrderStatus::Done && order->date() > Date::today()) {
        throw ValidationException("нельзя отметить выполненным заказ с будущей датой " + order->date().toString());
    }
    order->setStatus(status);                                // недопустимый переход вызовет исключение
    store_.saveOrders();
    console::success("Заказ № " + std::to_string(order->id()) + ": статус «" + statusName(status) + "».");
    if (status == OrderStatus::Done) view::printReceipt(cout, *order, store_, true);
}

void ManagerMenu::deleteOrder() {
    view::printOrders(cout, store_.orders().all(), store_);
    std::shared_ptr<Order> order = pick(store_.orders(), "Номер заказа");
    if (!order) return;
    if (!console::confirm("Удалить заказ № " + std::to_string(order->id()) + " от " + order->date().toString() +
                          " на сумму " + util::money(order->revenue()) + " руб.?")) {
        return;
    }
    store_.orders().remove(order->id());
    store_.saveOrders();
    console::success("Заказ удалён.");
}

// ── постоянные расходы ────────────────────────────────────────────────────
Browser<Expense> ManagerMenu::expenseBrowser() const {
    const DataStore& store = store_;
    Browser<Expense> browser(
        "Постоянные расходы", [&store] { return store.expenses().all(); },
        [](const Browser<Expense>::List& list) { view::printExpenses(cout, list); });
    browser.searchBy("часть комментария", [](const Expense& expense, const std::string& query) {
               return util::containsIgnoreCase(expense.description(), query);
           })
        .sortBy("Дата", [](const Expense& a, const Expense& b) { return a.date() < b.date(); })
        .sortBy("Сумма", [](const Expense& a, const Expense& b) { return a.amount() < b.amount(); })
        .sortBy("Статья расхода", [](const Expense& a, const Expense& b) { return a.category() < b.category(); })
        .filterBy("Статья расхода", []() -> Browser<Expense>::Predicate {
            ExpenseCategory category = console::choose("Статья расхода:", allExpenseCategories(), expenseName);
            return [category](const Expense& expense) { return expense.category() == category; };
        })
        .filterBy("Период", []() -> Browser<Expense>::Predicate {
            Date from = console::readDate("Начало периода (ДД.ММ.ГГГГ): ");
            Date to = console::readDate("Конец периода (ДД.ММ.ГГГГ): ");
            if (to < from) throw ValidationException("конец периода раньше его начала");
            return [from, to](const Expense& expense) { return expense.date() >= from && expense.date() <= to; };
        });
    return browser;
}

void ManagerMenu::addExpense() {
    console::title("Новый расход");
    auto expense = std::make_shared<Expense>();
    expense->setDate(console::readDate("Дата", Date::today()));
    expense->setCategory(console::choose("Статья расхода:", allExpenseCategories(), expenseName));
    expense->setAmount(console::readNumber<double>("Сумма, руб.: ", 0.01, 1000000.0));
    console::askUntilValid([] { return console::readLine("Комментарий (до 80 символов): "); },
                           [&expense](const std::string& text) { expense->setDescription(text); });
    store_.expenses().add(expense);
    store_.saveExpenses();
    console::success("Расход добавлен, номер " + std::to_string(expense->id()) + ".");
}

void ManagerMenu::editExpense() {
    view::printExpenses(cout, store_.expenses().all());
    std::shared_ptr<Expense> expense = pick(store_.expenses(), "Номер расхода");
    if (!expense) return;
    console::info("Пустой ввод оставляет текущее значение.");
    expense->setDate(console::readDate("Дата", expense->date()));
    if (console::confirm("Изменить статью расхода (" + expenseName(expense->category()) + ")?")) {
        expense->setCategory(console::choose("Статья расхода:", allExpenseCategories(), expenseName));
    }
    expense->setAmount(console::readNumber<double>("Сумма, руб.", 0.01, 1000000.0, expense->amount()));
    console::askUntilValid(
        [&expense] { return console::readText("Комментарий", 0, 80, expense->description()); },
        [&expense](const std::string& text) { expense->setDescription(text); });
    store_.saveExpenses();
    console::success("Изменения сохранены.");
}

void ManagerMenu::deleteExpense() {
    view::printExpenses(cout, store_.expenses().all());
    std::shared_ptr<Expense> expense = pick(store_.expenses(), "Номер расхода");
    if (!expense) return;
    if (!console::confirm("Удалить расход «" + expense->description() + "» на сумму " +
                          util::money(expense->amount()) + " руб.?")) {
        return;
    }
    store_.expenses().remove(expense->id());
    store_.saveExpenses();
    console::success("Расход удалён.");
}

// ── клиенты ───────────────────────────────────────────────────────────────
void ManagerMenu::showClients() const {
    view::printUsers(cout, store_.users().filter([](const User& user) { return user.role() == Role::Client; }));
}

void ManagerMenu::setClientDiscount() {
    showClients();
    std::shared_ptr<User> user = pick(store_.users(), "Номер клиента");
    if (!user) return;
    auto client = std::dynamic_pointer_cast<Client>(user);
    if (!client) throw ValidationException("выбранная учётная запись не является клиентом");
    client->setDiscount(
        console::readNumber<double>("Скидка клиента, %", 0.0, Client::MAX_DISCOUNT, client->discount()));
    store_.saveUsers();
    console::success("Скидка клиента " + client->fullName() + ": " + util::fixed2(client->discount()) + " %.");
}

}  // namespace salon
