#pragma once

#include "DBFManager.h"

class DBFOperations : public DBFManager
{
public:
    bool Add(const std::string values[], int size); // добавление новой записи в таблицу: values - массив значений полей, size - кол-во переданных значений
    bool Update(const std::string& name, const std::string& value); // изменение значений указанного поля выбранной записи: name - название поля, value - новое значение
    bool DeleteCurrent(); // пометка записи на удаление
};