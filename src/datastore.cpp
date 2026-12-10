// datastore.cpp — загрузка и сохранение данных в текстовые файлы
#include "datastore.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "exceptions.h"
#include "factory.h"
#include "utils.h"

namespace salon {

namespace fs = std::filesystem;

namespace {
const char* USERS_FILE = "users.txt";
const char* MASTERS_FILE = "masters.txt";
const char* SERVICES_FILE = "services.txt";
const char* ORDERS_FILE = "orders.txt";
const char* EXPENSES_FILE = "expenses.txt";
const char* SETTINGS_FILE = "settings.txt";

const char* USERS_HEADER = "# role;id;login;salt;hash;fullName;phone;active;extra1;extra2";
const char* MASTERS_HEADER = "# id;fullName;category;percent;experience;phone;active";
const char* SERVICES_HEADER = "# category;id;name;price;duration;active;param1;param2";
const char* ORDERS_HEADER = "# id;date;clientId;masterId;status;discount;masterPercent;itemCount\n"
                            "#   serviceId;serviceName;price;materialCost";
const char* EXPENSES_HEADER = "# id;date;category;amount;description";

// Запись во временный файл с последующей заменой исходного: при сбое старые данные не теряются
template <typename Writer>
void writeSafely(const fs::path& path, Writer writer) {
    fs::path temp = path;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) throw FileException(path.filename().string(), "не удалось открыть файл для записи");
        writer(out);
        out.flush();
        if (!out.good()) throw FileException(path.filename().string(), "ошибка записи в файл");
    }   // поток закрывается при выходе из блока
    std::error_code error;
    fs::rename(temp, path, error);
    if (error) {                                             // на некоторых системах замена требует удаления
        fs::remove(path, error);
        fs::rename(temp, path, error);
        if (error) throw FileException(path.filename().string(), "не удалось заменить файл новой версией");
    }
}
}  // namespace

// ── Settings ───────────────────────────────────────────────────────────────
std::string Settings::get(const std::string& key, const std::string& fallback) const {
    auto it = values_.find(key);
    return it == values_.end() ? fallback : it->second;
}

double Settings::taxRate() const { return util::parseNumber<double>(get("taxRate", "6"), "taxRate"); }

void Settings::setSalonName(const std::string& name) {
    if (util::length(name) < 2 || util::length(name) > 60 || name.find('=') != std::string::npos) {
        throw ValidationException("название салона должно содержать от 2 до 60 символов без знака «=»");
    }
    values_["salonName"] = name;
}

void Settings::setTaxRate(double rate) {
    if (rate < 0.0 || rate > 50.0) throw ValidationException("ставка налога должна быть от 0 до 50 %");
    std::string text = util::fixed2(rate);
    if (text.size() > 3 && text.compare(text.size() - 3, 3, ".00") == 0) text.erase(text.size() - 3);
    values_["taxRate"] = text;
}

// ── DataStore ──────────────────────────────────────────────────────────────
DataStore::DataStore()
    : dataDir_("data"), users_("Пользователь"), masters_("Мастер"), services_("Услуга"), orders_("Заказ"),
      expenses_("Расход") {}

DataStore& DataStore::instance() {
    static DataStore store;      // создаётся при первом обращении и существует до конца работы программы
    return store;
}

template <typename T, typename Creator>
void DataStore::loadFile(const std::string& fileName, Repository<T>& repository, Creator create,
                         std::vector<std::string>& warnings) {
    repository.clear();
    std::ifstream file(dataDir_ / fileName, std::ios::binary);
    if (!file.is_open()) throw FileException(fileName, "не удалось открыть файл для чтения");
    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad()) throw FileException(fileName, "ошибка чтения файла");
    const std::string content = buffer.str();

    std::istringstream in(content);
    std::string line;
    while (true) {
        std::streampos start = in.tellg();                   // начало очередной записи
        if (!util::nextDataLine(in, line)) break;
        std::size_t endPos = in.eof() ? content.size() : static_cast<std::size_t>(in.tellg());
        long lineNumber = std::count(content.begin(), content.begin() + static_cast<long>(endPos), '\n') +
                          (in.eof() && content.back() != '\n' ? 1 : 0);
        try {
            std::shared_ptr<T> item = create(line);          // фабрика выбирает класс по коду в строке
            in.clear();
            in.seekg(start);
            in >> *item;                                     // перегруженный оператор >> читает запись
            repository.add(item);
        } catch (const AppException& error) {
            // повреждённая запись пропускается, загрузка продолжается
            warnings.push_back(fileName + ", строка " + std::to_string(lineNumber) + ": " + error.what());
        }
    }
}

template <typename T>
void DataStore::saveFile(const std::string& fileName, const Repository<T>& repository,
                         const std::string& header) const {
    writeSafely(dataDir_ / fileName, [&](std::ostream& out) {
        out << header << '\n';
        for (const auto& item : repository) out << *item << '\n';   // перегруженный оператор <<
    });
}

void DataStore::saveUsers() const { saveFile(USERS_FILE, users_, USERS_HEADER); }
void DataStore::saveMasters() const { saveFile(MASTERS_FILE, masters_, MASTERS_HEADER); }
void DataStore::saveServices() const { saveFile(SERVICES_FILE, services_, SERVICES_HEADER); }
void DataStore::saveOrders() const { saveFile(ORDERS_FILE, orders_, ORDERS_HEADER); }
void DataStore::saveExpenses() const { saveFile(EXPENSES_FILE, expenses_, EXPENSES_HEADER); }

void DataStore::saveSettings() const {
    writeSafely(dataDir_ / SETTINGS_FILE, [this](std::ostream& out) {
        for (const auto& [key, value] : settings_.values()) out << key << '=' << value << '\n';
    });
}

void DataStore::loadSettings(std::vector<std::string>& warnings) {
    std::ifstream in(dataDir_ / SETTINGS_FILE, std::ios::binary);
    if (!in.is_open()) throw FileException(SETTINGS_FILE, "не удалось открыть файл для чтения");
    std::string line;
    while (util::nextDataLine(in, line)) {
        std::size_t pos = line.find('=');
        if (pos == std::string::npos) {
            warnings.push_back(std::string(SETTINGS_FILE) + ": строка «" + line + "» пропущена");
            continue;
        }
        settings_.set(util::trim(line.substr(0, pos)), util::trim(line.substr(pos + 1)));
    }
    try {
        settings_.setTaxRate(settings_.taxRate());           // проверка допустимости ставки
    } catch (const AppException& error) {
        warnings.push_back(std::string(SETTINGS_FILE) + ": " + error.what() + "; принята ставка 6 %");
        settings_.setTaxRate(6.0);
    }
}

void DataStore::createDefaults() {
    std::error_code error;
    fs::create_directories(reportsDir(), error);
    if (error) throw FileException(reportsDir().string(), "не удалось создать папку данных");
    if (!fs::exists(dataDir_ / SETTINGS_FILE)) {
        settings_.setSalonName("Салон красоты «Афродита»");
        settings_.setTaxRate(6.0);
        saveSettings();
    }
    if (!fs::exists(dataDir_ / MASTERS_FILE)) saveMasters();
    if (!fs::exists(dataDir_ / SERVICES_FILE)) saveServices();
    if (!fs::exists(dataDir_ / ORDERS_FILE)) saveOrders();
    if (!fs::exists(dataDir_ / EXPENSES_FILE)) saveExpenses();
    if (!fs::exists(dataDir_ / USERS_FILE)) saveUsers();
}

std::vector<std::string> DataStore::load() {
    std::vector<std::string> warnings;
    createDefaults();
    loadSettings(warnings);
    loadFile(USERS_FILE, users_,
             [](const std::string& line) { return UserFactory::create(util::split(line, ';').front()); }, warnings);
    loadFile(MASTERS_FILE, masters_, [](const std::string&) { return std::make_shared<Master>(); }, warnings);
    loadFile(SERVICES_FILE, services_,
             [](const std::string& line) { return ServiceFactory::create(util::split(line, ';').front()); },
             warnings);
    loadFile(ORDERS_FILE, orders_, [](const std::string&) { return std::make_shared<Order>(); }, warnings);
    loadFile(EXPENSES_FILE, expenses_, [](const std::string&) { return std::make_shared<Expense>(); }, warnings);

    // если нет ни одного действующего администратора, создаётся учётная запись по умолчанию
    bool hasAdmin = users_.count([](const User& u) { return u.role() == Role::Admin && u.active(); }) > 0;
    if (!hasAdmin) {
        auto admin = std::make_shared<Admin>();
        std::string login = "admin";
        while (findUserByLogin(login)) login += "1";
        admin->setLogin(login);
        admin->setPassword("admin");
        admin->setFullName("Администратор системы");
        admin->setPhone("+375000000000");
        admin->setPosition("Администратор");
        admin->setHireDate(Date::today());
        users_.add(admin);
        saveUsers();
        warnings.push_back("создана учётная запись администратора по умолчанию: логин «" + login +
                           "», пароль «admin». Смените пароль после входа");
    }
    checkIntegrity(warnings);
    return warnings;
}

void DataStore::checkIntegrity(std::vector<std::string>& warnings) const {
    // номера заказов, ссылающихся на отсутствующие записи, накапливаются по видам нарушений
    std::map<std::string, std::vector<int>> broken;
    for (const auto& order : orders_) {
        auto client = users_.find(order->clientId());
        if (!client || client->role() != Role::Client) broken["клиент не найден в файле users.txt"].push_back(order->id());
        if (!masters_.find(order->masterId())) broken["мастер не найден в файле masters.txt"].push_back(order->id());
        bool lostService = std::any_of(order->items().begin(), order->items().end(), [this](const OrderItem& item) {
            return services_.find(item.serviceId) == nullptr;
        });
        if (lostService) broken["услуга отсутствует в файле services.txt"].push_back(order->id());
    }
    for (const auto& [problem, ids] : broken) {
        std::string list;
        for (std::size_t i = 0; i < ids.size() && i < 5; ++i) {
            list += (i == 0 ? "" : ", ") + std::to_string(ids[i]);
        }
        if (ids.size() > 5) list += " и ещё " + std::to_string(ids.size() - 5);
        warnings.push_back("orders.txt: " + problem + " (заказы № " + list + ")");
    }
}

std::shared_ptr<User> DataStore::findUserByLogin(const std::string& login) const {
    std::string wanted = util::toLower(login);
    return users_.find([&wanted](const User& user) { return util::toLower(user.login()) == wanted; });
}

bool DataStore::clientHasOrders(int clientId) const {
    return orders_.count([clientId](const Order& o) { return o.clientId() == clientId; }) > 0;
}

bool DataStore::masterHasOrders(int masterId) const {
    return orders_.count([masterId](const Order& o) { return o.masterId() == masterId; }) > 0;
}

bool DataStore::serviceHasOrders(int serviceId) const {
    return orders_.count([serviceId](const Order& o) {
        return std::any_of(o.items().begin(), o.items().end(),
                           [serviceId](const OrderItem& item) { return item.serviceId == serviceId; });
    }) > 0;
}

std::string DataStore::clientName(int clientId) const {
    auto user = users_.find(clientId);
    return user ? user->fullName() : "(клиент № " + std::to_string(clientId) + " удалён)";
}

std::string DataStore::masterName(int masterId) const {
    auto master = masters_.find(masterId);
    return master ? master->fullName() : "(мастер № " + std::to_string(masterId) + " удалён)";
}

}  // namespace salon
