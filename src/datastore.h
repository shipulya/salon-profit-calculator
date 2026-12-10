// datastore.h — хранилище данных приложения (паттерн «Одиночка») и настройки салона
#pragma once
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "expense.h"
#include "master.h"
#include "order.h"
#include "repository.h"
#include "service.h"
#include "user.h"

namespace salon {

// Настройки салона: пары «ключ=значение»
class Settings {
public:
    std::string salonName() const { return get("salonName", "Салон красоты"); }
    double taxRate() const;                                  // ставка налога, %
    void setSalonName(const std::string& name);
    void setTaxRate(double rate);

    std::string get(const std::string& key, const std::string& fallback) const;
    void set(const std::string& key, const std::string& value) { values_[key] = value; }
    const std::map<std::string, std::string>& values() const { return values_; }

private:
    std::map<std::string, std::string> values_;
};

class DataStore {
public:
    static DataStore& instance();                            // единственный экземпляр
    DataStore(const DataStore&) = delete;                    // копирование запрещено
    DataStore& operator=(const DataStore&) = delete;

    void setDataDir(const std::filesystem::path& dir) { dataDir_ = dir; }
    const std::filesystem::path& dataDir() const { return dataDir_; }
    std::filesystem::path reportsDir() const { return dataDir_ / "reports"; }

    std::vector<std::string> load();                         // загрузка всех файлов; возвращает предупреждения

    void saveUsers() const;
    void saveMasters() const;
    void saveServices() const;
    void saveOrders() const;
    void saveExpenses() const;
    void saveSettings() const;

    Repository<User>& users() { return users_; }
    Repository<Master>& masters() { return masters_; }
    Repository<Service>& services() { return services_; }
    Repository<Order>& orders() { return orders_; }
    Repository<Expense>& expenses() { return expenses_; }
    Settings& settings() { return settings_; }
    const Repository<User>& users() const { return users_; }
    const Repository<Master>& masters() const { return masters_; }
    const Repository<Service>& services() const { return services_; }
    const Repository<Order>& orders() const { return orders_; }
    const Repository<Expense>& expenses() const { return expenses_; }
    const Settings& settings() const { return settings_; }

    std::shared_ptr<User> findUserByLogin(const std::string& login) const;
    // проверки ссылочной целостности перед удалением записей
    bool clientHasOrders(int clientId) const;
    bool masterHasOrders(int masterId) const;
    bool serviceHasOrders(int serviceId) const;
    // имена для вывода (если запись удалена — условное обозначение)
    std::string clientName(int clientId) const;
    std::string masterName(int masterId) const;

private:
    DataStore();                                             // закрытый конструктор

    // шаблонные методы чтения и записи файла записей любого типа
    template <typename T, typename Creator>
    void loadFile(const std::string& fileName, Repository<T>& repository, Creator create,
                  std::vector<std::string>& warnings);
    template <typename T>
    void saveFile(const std::string& fileName, const Repository<T>& repository, const std::string& header) const;

    void loadSettings(std::vector<std::string>& warnings);
    void createDefaults();                                   // начальные данные при первом запуске
    void checkIntegrity(std::vector<std::string>& warnings) const;

    std::filesystem::path dataDir_;
    Repository<User> users_;
    Repository<Master> masters_;
    Repository<Service> services_;
    Repository<Order> orders_;
    Repository<Expense> expenses_;
    Settings settings_;
};

}  // namespace salon
