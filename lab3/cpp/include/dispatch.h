#pragma once
#include <string>
#include "common.h"

// Выполняет одну команду вида "SPUSH mystack 5" над базой db.
// Возвращает true, если данные изменились (и файл надо перезаписать).
// При ошибке (неизвестная команда, плохие аргументы) бросает DbError.
bool executeCommand(json& db, const std::string& query);
