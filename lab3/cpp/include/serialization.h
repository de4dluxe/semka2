#pragma once
#include <string>
#include "common.h"

// Бинарный файл с набором именованных структур.
//
// Формат:
//   int  MAGIC ("DSB3"), int VERSION, int количество структур
//   для каждой структуры: строка имя, строка тип, данные (метод save класса)
//
// Структуры в памяти хранятся как JSON (db[имя] = {"type": ..., "data": ...}),
// при записи каждая превращается в объект своего класса и пишет себя сама.
const int FILE_MAGIC = 0x33425344;
const int FILE_VERSION = 1;

void saveBinary(const json& db, const std::string& fileName);
json loadBinary(const std::string& fileName);

// Текстовая база в формате JSON (совместима с Go-версией).
void saveJson(const json& db, const std::string& fileName);
json loadJson(const std::string& fileName);

// Только файлы с расширением .bin используют бинарный формат.
bool isBinaryFile(const std::string& fileName);
