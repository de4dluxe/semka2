#include <fstream>
#include "array.h"
#include "dlist.h"
#include "queue.h"
#include "slist.h"
#include "stack.h"
#include "tree.h"
#include "serialization.h"
#include "hash_table.h"
#include "dispatch.h"

static void saveDb(const json& db, const std::string& fileName)
{
    if (isBinaryFile(fileName)) saveBinary(db, fileName);
    else saveJson(db, fileName);
}

// Выполняет одну команду; если данные изменились - сразу пишет файл.
static void execute(json& db, const std::string& fileName, const std::string& query)
{
    if (executeCommand(db, query)) saveDb(db, fileName);
}

static void printHelp()
{
    std::cout << "Формат: КОМАНДА имя [аргументы], например SPUSH mystack 5\n"
                 "  M: MPUSH MINSERT MGET MSET MDEL MLEN MPRINT\n"
                 "  F/L (списки): PUSHH PUSHT PUSHA PUSHB DELH DELT DELA DELB DEL FIND GET PRINT PRINTR (с буквой F или L)\n"
                 "  S: SPUSH SPOP SPEEK SPRINT    Q: QPUSH QPOP QPEEK QPRINT\n"
                 "  H: HADD HGET HDEL HPRINT\n"
                 "  T: TINSERT TDEL TFIND ISMEMBER TGET TPRINT    PRINT имя\n"
                 "  help - эта справка, exit - выход\n";
}

int main(int argc, char* argv[])
{
    std::string fileName, query;
    for (int i = 1; i + 1 < argc; i += 2)
    {
        std::string key = argv[i];
        if (key == "--file") fileName = argv[i + 1];
        else if (key == "--query") query = argv[i + 1];
    }
    if (fileName.empty())
    {
        std::cout << "Использование: ./dbms --file <файл> [--query '<команда>']\n"
                     "Файл .bin — бинарный, остальные файлы — текстовый JSON.\n"
                     "Без --query запускается ввод команд с клавиатуры.\n";
        return 1;
    }

    json db = json::object();
    try
    {
        std::ifstream in(fileName, isBinaryFile(fileName) ? std::ios::binary : std::ios::in);
        if (in.is_open() && in.peek() != std::ifstream::traits_type::eof())
        {
            db = isBinaryFile(fileName) ? loadBinary(fileName) : loadJson(fileName);
        }
    }
    catch (const std::exception& e)
    {
        std::cout << "ошибка: не удалось прочитать " << fileName << ": " << e.what() << "\n";
        return 1;
    }

    // Один запрос из командной строки
    if (!query.empty())
    {
        try
        {
            execute(db, fileName, query);
        }
        catch (const std::exception& e)
        {
            std::cout << "ошибка: " << e.what() << "\n";
            return 1;
        }
        return 0;
    }

    // Ввод с клавиатуры: команды по одной в строке, пока не exit / Ctrl+D
    std::cout << "Команды вводятся с клавиатуры (help - справка, exit - выход)\n";
    std::string line;
    while (std::cout << "> " << std::flush, std::getline(std::cin, line))
    {
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        if (line == "exit" || line == "quit") break;
        if (line == "help")
        {
            printHelp();
            continue;
        }
        try
        {
            execute(db, fileName, line);
        }
        catch (const std::exception& e)
        {
            std::cout << "ошибка: " << e.what() << "\n";   // ошибка не прерывает сеанс
        }
    }
    std::cout << "\n";
    return 0;
}
