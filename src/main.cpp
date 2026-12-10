// main.cpp — точка входа: подготовка консоли, загрузка данных, запуск начального меню
#include <filesystem>
#include <iostream>

#include "console.h"
#include "datastore.h"
#include "menu.h"

using namespace salon;       // собственное пространство имён приложения
namespace fs = std::filesystem;

namespace {
// Каталог данных: параметр командной строки, папка data рядом с программой либо в текущем каталоге
fs::path findDataDir(int argc, char* argv[]) {
    if (argc > 1) return fs::path(argv[1]);
    std::error_code error;
    fs::path nearProgram = fs::absolute(fs::path(argv[0]), error).parent_path() / "data";
    if (!error && fs::exists(nearProgram, error)) return nearProgram;
    return fs::current_path() / "data";
}
}  // namespace

int main(int argc, char* argv[]) {
    console::init();
    try {
        DataStore& store = DataStore::instance();            // единственный экземпляр хранилища
        store.setDataDir(findDataDir(argc, argv));
        for (const std::string& warning : store.load()) {
            console::info("[Предупреждение] " + warning);
        }
        StartMenu(store).run();
        console::info("Работа программы завершена.");
        return 0;
    } catch (const EndOfInput&) {                            // ввод закрыт (Ctrl+D / Ctrl+Z)
        std::cout << "\nВвод завершён. Работа программы прекращена.\n";
        return 0;
    } catch (const AppException& exception) {                // ошибки приложения, не обработанные в меню
        std::cerr << "\n[!] " << exception.fullMessage() << '\n';
    } catch (const std::exception& exception) {              // ошибки стандартной библиотеки
        std::cerr << "\n[!] Непредвиденная ошибка: " << exception.what() << '\n';
    } catch (...) {
        std::cerr << "\n[!] Неизвестная ошибка. Работа программы прекращена.\n";
    }
    return 1;
}
