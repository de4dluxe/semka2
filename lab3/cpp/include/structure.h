#pragma once
// Общий абстрактный класс для всех структур данных.
// Через указатель на Structure можно работать с любой структурой, не зная её тип
// (полиморфизм): печатать, сохранять в файл, загружать, очищать.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "common.h"

class Structure
{
public:
    virtual ~Structure() = default;

    virtual std::string typeName() const = 0;               // имя типа в файле: array, flist, ...
    virtual size_t size() const = 0;                        // число элементов
    virtual void clear() = 0;                               // удалить все элементы
    virtual std::vector<std::string> items() const = 0;     // содержимое в виде строк
    virtual json toJson() const = 0;                        // текстовое представление (JSON)
    virtual void fromJson(const json& data) = 0;            // заменить содержимое из JSON
    virtual void save(std::ostream& out) const = 0;         // бинарная запись
    virtual void load(std::istream& in) = 0;                // бинарное чтение

    bool empty() const { return size() == 0; }
};

// Создаёт пустую структуру по имени типа ("array", "flist", "dlist", "stack",
// "queue", "hash", "tree"). Для неизвестного типа возвращает nullptr.
std::unique_ptr<Structure> makeStructure(const std::string& type);

// Разбирает JSON-массив строк; при неверном формате бросает DbError.
std::vector<std::string> stringsFromJson(const json& data);
