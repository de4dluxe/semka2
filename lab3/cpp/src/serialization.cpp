#include "serialization.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include "binary_io.h"
#include "structure.h"

void saveBinary(const json& db, const std::string& fileName)
{
    // Сначала собираем всё в памяти: если какая-то структура неверная,
    // старый файл останется целым.
    std::ostringstream buffer(std::ios::binary);
    writeInt(buffer, FILE_MAGIC);
    writeInt(buffer, FILE_VERSION);
    writeInt(buffer, static_cast<int>(db.size()));
    for (auto it = db.begin(); it != db.end(); ++it)
    {
        const std::string type = it.value().value("type", "");
        std::unique_ptr<Structure> s = makeStructure(type);
        if (!s) throw DbError("неизвестный тип структуры: " + type);
        s->fromJson(it.value().at("data"));
        writeString(buffer, it.key());
        writeString(buffer, type);
        s->save(buffer);
    }

    std::ofstream out(fileName, std::ios::binary);
    if (!out) throw DbError("не удалось создать файл " + fileName);
    const std::string bytes = buffer.str();
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!out) throw DbError("ошибка записи бинарного файла " + fileName);
}

json loadBinary(const std::string& fileName)
{
    std::ifstream in(fileName, std::ios::binary);
    if (!in) throw DbError("не удалось открыть файл " + fileName);

    if (readInt(in) != FILE_MAGIC) throw DbError("неверный формат бинарного файла");
    if (readInt(in) != FILE_VERSION) throw DbError("неподдерживаемая версия файла");
    int count = readCount(in);

    json db = json::object();
    for (int i = 0; i < count; i++)
    {
        std::string name = readString(in);
        std::string type = readString(in);
        std::unique_ptr<Structure> s = makeStructure(type);
        if (!s) throw DbError("в файле неизвестный тип структуры: " + type);
        if (db.contains(name)) throw DbError("в файле повторяется имя " + name);
        s->load(in);
        db[name] = {{"type", type}, {"data", s->toJson()}};
    }
    if (in.peek() != std::ifstream::traits_type::eof()) throw DbError("лишние данные в конце файла");
    return db;
}


bool isBinaryFile(const std::string& fileName)
{
    if (fileName.size() < 4) return false;
    std::string ext = fileName.substr(fileName.size() - 4);
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".bin";
}

void saveJson(const json& db, const std::string& fileName)
{
    if (!db.is_object()) throw DbError("база данных должна быть JSON-объектом");

    // Проверяем содержимое до открытия файла, чтобы не испортить старую базу.
    for (auto it = db.begin(); it != db.end(); ++it)
    {
        if (!it.value().is_object() || !it.value().contains("type") || !it.value().contains("data") ||
            !it.value()["type"].is_string())
            throw DbError("неверная запись структуры " + it.key());
        const std::string type = it.value()["type"].get<std::string>();
        std::unique_ptr<Structure> structure = makeStructure(type);
        if (!structure) throw DbError("неизвестный тип структуры: " + type);
        structure->fromJson(it.value().at("data"));
    }

    std::ofstream out(fileName);
    if (!out) throw DbError("не удалось создать файл " + fileName);
    out << db.dump(4, ' ', false) << '\n';
    if (!out) throw DbError("ошибка записи JSON-файла " + fileName);
}

json loadJson(const std::string& fileName)
{
    std::ifstream in(fileName);
    if (!in) throw DbError("не удалось открыть файл " + fileName);

    json db;
    try
    {
        in >> db;
    }
    catch (const std::exception& e)
    {
        throw DbError("не удалось разобрать JSON: " + std::string(e.what()));
    }
    if (!db.is_object()) throw DbError("файл " + fileName + " должен содержать JSON-объект");

    for (auto it = db.begin(); it != db.end(); ++it)
    {
        if (!it.value().is_object() || !it.value().contains("type") || !it.value().contains("data") ||
            !it.value()["type"].is_string())
            throw DbError("неверная запись структуры " + it.key());
        const std::string type = it.value()["type"].get<std::string>();
        std::unique_ptr<Structure> structure = makeStructure(type);
        if (!structure) throw DbError("в файле неизвестный тип структуры: " + type);
        structure->fromJson(it.value().at("data"));
    }
    return db;
}
