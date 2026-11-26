#include "binary_io.h"
#include "common.h"

// Строка длиннее 16 МБ - значит файл испорчен.
static const int MAX_STRING = 1 << 24;

void writeInt(std::ostream& out, int value)
{
    unsigned int u = static_cast<unsigned int>(value);
    char bytes[4];
    for (int i = 0; i < 4; i++) bytes[i] = static_cast<char>((u >> (8 * i)) & 0xFF);
    out.write(bytes, 4);
}

int readInt(std::istream& in)
{
    unsigned char bytes[4];
    in.read(reinterpret_cast<char*>(bytes), 4);
    if (!in) throw DbError("файл обрезан: не удалось прочитать число");
    unsigned int u = 0;
    for (int i = 0; i < 4; i++) u |= static_cast<unsigned int>(bytes[i]) << (8 * i);
    return static_cast<int>(u);
}

void writeString(std::ostream& out, const std::string& s)
{
    writeInt(out, static_cast<int>(s.size()));
    out.write(s.data(), static_cast<std::streamsize>(s.size()));
}

std::string readString(std::istream& in)
{
    int len = readInt(in);
    if (len < 0 || len > MAX_STRING) throw DbError("неверная длина строки в файле");
    std::string s(static_cast<size_t>(len), '\0');
    in.read(&s[0], len);
    if (!in) throw DbError("файл обрезан: не удалось прочитать строку");
    return s;
}

int readCount(std::istream& in)
{
    int n = readInt(in);
    if (n < 0) throw DbError("неверное количество элементов в файле");
    return n;
}

void writeStrings(std::ostream& out, const std::vector<std::string>& list)
{
    writeInt(out, static_cast<int>(list.size()));
    for (size_t i = 0; i < list.size(); i++) writeString(out, list[i]);
}

std::vector<std::string> readStrings(std::istream& in)
{
    int n = readCount(in);
    std::vector<std::string> list;
    for (int i = 0; i < n; i++) list.push_back(readString(in));
    return list;
}
