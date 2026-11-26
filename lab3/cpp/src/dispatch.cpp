#include "dispatch.h"
#include "array.h"
#include "dlist.h"
#include "hash_table.h"
#include "queue.h"
#include "slist.h"
#include "stack.h"
#include "tree.h"

// PRINT <имя>: определяем тип по файлу и вызываем нужную команду печати.
static bool handlePrint(json& db, const std::string& name, Args& args)
{
    if (!db.contains(name)) throw DbError("нет структуры " + name);
    std::string type = db[name].value("type", "");
    if (type == "array") return handleArray(Cmd::MPRINT, db, name, args);
    if (type == "flist") return handleSList(Cmd::FPRINT, db, name, args);
    if (type == "dlist") return handleDList(Cmd::LPRINT, db, name, args);
    if (type == "stack") return handleStack(Cmd::SPRINT, db, name, args);
    if (type == "queue") return handleQueue(Cmd::QPRINT, db, name, args);
    if (type == "tree") return handleTree(Cmd::TPRINT, db, name, args);
    if (type == "hash") return handleHashTable(Cmd::HPRINT, db, name, args);
    throw DbError("неизвестный тип структуры: " + type);
}

static bool run(const CmdInfo& info, json& db, const std::string& name, Args& args)
{
    switch (info.family)
    {
        case Family::Array: return handleArray(info.cmd, db, name, args);
        case Family::SList: return handleSList(info.cmd, db, name, args);
        case Family::DList: return handleDList(info.cmd, db, name, args);
        case Family::Stack: return handleStack(info.cmd, db, name, args);
        case Family::Queue: return handleQueue(info.cmd, db, name, args);
        case Family::Hash: return handleHashTable(info.cmd, db, name, args);
        case Family::Tree: return handleTree(info.cmd, db, name, args);
        case Family::Print: return handlePrint(db, name, args);
    }
    return false;
}

bool executeCommand(json& db, const std::string& query)
{
    Args args(query);
    std::string word;
    args >> word;
    CmdInfo info;
    if (!lookupCommand(word, info)) throw DbError("неизвестная команда " + word);
    std::string name = readWord(args, "имя структуры");
    return run(info, db, name, args);
}
