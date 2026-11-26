#pragma once
// Таблица CLI-команд, общая для тестов на Google Test, Boost.Test и Catch2.
// Каждая строка: команда, что должно быть в выводе (или в тексте ошибки),
// ожидается ли ошибка и изменились ли данные.
// Команды выполняются по порядку над одной базой, поэтому порядок важен.
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "dispatch.h"

struct CliStep
{
    const char* command;
    const char* expect;   // подстрока вывода или сообщения об ошибке
    bool isError;
    bool changed;
};

inline const std::vector<CliStep>& cliSteps()
{
    static const std::vector<CliStep> steps = {
        // массив
        {"MPUSH a x", "-> x", false, true},
        {"MPUSH a y", "-> y", false, true},
        {"MINSERT a 0 first", "-> first", false, true},
        {"MGET a 1", "-> x", false, false},
        {"MSET a 1 X", "-> X", false, true},
        {"MLEN a", "-> 3", false, false},
        {"MPRINT a", "[first, X, y]", false, false},
        {"PRINT a", "[first, X, y]", false, false},
        {"MDEL a 0", "-> first", false, true},
        {"MGET a 99", "вне массива", true, false},
        {"MGET a -1", "отрицательным", true, false},
        {"MGET a abc", "целым числом", true, false},
        {"MPUSH a", "не хватает аргумента", true, false},
        {"MGET nosuch 0", "нет структуры", true, false},
        {"SPUSH a z", "это не stack", true, false},
        // односвязный список
        {"FPUSHH f b", "-> b", false, true},
        {"FPUSHT f d", "-> d", false, true},
        {"FPUSHA f b c", "-> c", false, true},
        {"FPUSHB f d e", "-> e", false, true},
        {"FFIND f c", "TRUE", false, false},
        {"FFIND f nope", "FALSE", false, false},
        {"FGET f 1", "-> c", false, false},
        {"FPRINT f", "b -> c -> e -> d", false, false},
        {"FPRINTR f", "d -> e -> c -> b", false, false},
        {"PRINT f", "b -> c -> e -> d", false, false},
        {"FDELA f b", "-> c", false, true},
        {"FDELB f e", "-> b", false, true},
        {"FDEL f e", "-> e", false, true},
        {"FDEL f nope", "не найден", true, false},
        {"FDELT f", "-> d", false, true},
        {"FDELH f", "список пуст", true, false},
        {"FPUSHA f nope q", "не найден", true, false},
        {"FGET f 50", "вне списка", true, false},
        // двусвязный список
        {"LPUSHH l b", "-> b", false, true},
        {"LPUSHT l d", "-> d", false, true},
        {"LPUSHA l b c", "-> c", false, true},
        {"LPUSHB l d e", "-> e", false, true},
        {"LFIND l c", "TRUE", false, false},
        {"LFIND l nope", "FALSE", false, false},
        {"LGET l 1", "-> c", false, false},
        {"LPRINT l", "b -> c -> e -> d", false, false},
        {"LPRINTR l", "d -> e -> c -> b", false, false},
        {"PRINT l", "b -> c -> e -> d", false, false},
        {"LDELA l b", "-> c", false, true},
        {"LDELB l e", "-> b", false, true},
        {"LDEL l e", "-> e", false, true},
        {"LDELT l", "-> d", false, true},
        {"LDELH l", "список пуст", true, false},
        // стек
        {"SPUSH s x", "-> x", false, true},
        {"SPUSH s y", "-> y", false, true},
        {"SPEEK s", "-> y", false, false},
        {"SPRINT s", "вершина: y | x", false, false},
        {"PRINT s", "вершина: y | x", false, false},
        {"SPOP s", "-> y", false, true},
        {"SPOP s", "-> x", false, true},
        {"SPOP s", "стек пуст", true, false},
        {"SPEEK s", "стек пуст", true, false},
        // очередь
        {"QPUSH q x", "-> x", false, true},
        {"QPUSH q y", "-> y", false, true},
        {"QPEEK q", "-> x", false, false},
        {"QPRINT q", "голова: x | y", false, false},
        {"PRINT q", "голова: x | y", false, false},
        {"QPOP q", "-> x", false, true},
        {"QPOP q", "-> y", false, true},
        {"QPOP q", "очередь пуста", true, false},
        {"QPEEK q", "очередь пуста", true, false},
        // хеш-таблица
        {"HADD h alpha 10", "-> alpha: 10", false, true},
        {"HADD h beta 20", "-> beta: 20", false, true},
        {"HADD h alpha 11", "-> alpha: 11", false, true},
        {"HGET h alpha", "-> 11", false, false},
        {"HDEL h beta", "-> beta", false, true},
        {"HPRINT h", "alpha: 11", false, false},
        {"PRINT h", "alpha: 11", false, false},
        {"HGET h missing", "не найден", true, false},
        {"HDEL h missing", "не найден", true, false},
        {"HADD h k notanumber", "целым числом", true, false},
        // АВЛ-дерево
        {"TINSERT t 10", "-> 10", false, true},
        {"TINSERT t 5", "-> 5", false, true},
        {"TINSERT t 15", "-> 15", false, true},
        {"TINSERT t 20", "-> 20", false, true},
        {"TINSERT t 25", "-> 25", false, true},
        {"TFIND t 10", "TRUE", false, false},
        {"TFIND t 99", "FALSE", false, false},
        {"ISMEMBER t 99", "FALSE", false, false},
        {"ISMEMBER t 10", "TRUE", false, false},
        {"TGET t 10", "высота=3", false, false},
        {"TPRINT t", "высота дерева: 3", false, false},
        {"PRINT t", "симметричный (in): 5 10 15 20 25", false, false},
        {"TINSERT t 10", "уже есть", true, false},
        {"TDEL t 5", "-> 5", false, true},
        {"TDEL t 5", "нет в дереве", true, false},
        {"TGET t 99", "нет в дереве", true, false},
        // общие ошибки
        {"PRINT nosuch", "нет структуры", true, false},
        {"UNKNOWN x", "неизвестная команда", true, false},
        {"MPUSH", "имя структуры", true, false},
    };
    return steps;
}

// Выполняет одну команду. Пустая строка в ответе значит "всё как ожидалось",
// иначе - описание того, что пошло не так.
inline std::string checkStep(json& db, const CliStep& step)
{
    std::ostringstream captured;
    std::streambuf* old = std::cout.rdbuf(captured.rdbuf());   // перехватываем вывод в cout
    std::string problem;
    try
    {
        bool changed = executeCommand(db, step.command);
        std::cout.rdbuf(old);
        if (step.isError) problem = "ожидалась ошибка";
        else if (changed != step.changed) problem = "неверный признак изменения данных";
        else if (captured.str().find(step.expect) == std::string::npos) problem = "вывод: " + captured.str();
    }
    catch (const std::exception& e)
    {
        std::cout.rdbuf(old);
        if (!step.isError) problem = std::string("неожиданная ошибка: ") + e.what();
        else if (std::string(e.what()).find(step.expect) == std::string::npos) problem = std::string("сообщение: ") + e.what();
    }
    if (!problem.empty()) problem = std::string("[") + step.command + "] " + problem;
    return problem;
}

// Выполняет команду без вывода в консоль (нужно, когда важен только результат в базе).
inline bool runQuiet(json& db, const std::string& command)
{
    std::ostringstream captured;
    std::streambuf* old = std::cout.rdbuf(captured.rdbuf());
    try
    {
        bool changed = executeCommand(db, command);
        std::cout.rdbuf(old);
        return changed;
    }
    catch (...)
    {
        std::cout.rdbuf(old);
        throw;
    }
}
