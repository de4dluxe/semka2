#pragma once
// Простые функции бинарного ввода-вывода.
// Число - 4 байта (младший байт первым), строка - длина и затем байты.
// Все функции чтения при ошибке (файл обрезан, неверная длина) бросают DbError.
#include <iostream>
#include <string>
#include <vector>

void writeInt(std::ostream& out, int value);
int readInt(std::istream& in);
void writeString(std::ostream& out, const std::string& s);
std::string readString(std::istream& in);

// Количество элементов: отрицательное число считается ошибкой файла.
int readCount(std::istream& in);

// Список строк: количество и затем сами строки.
void writeStrings(std::ostream& out, const std::vector<std::string>& list);
std::vector<std::string> readStrings(std::istream& in);
