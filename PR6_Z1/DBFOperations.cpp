#include "DBFOperations.h"

bool DBFOperations::Add(const std::string values[], int size) // дабавление новой записи в таблицу
{
    if (!file.is_open()) // проверка на возможность открыть файл
        return false;

    if (values == nullptr || size != fieldsCount) // проверка кол-ва переданных значений
        return false;

    char* record = new char[recordSize]; // создание буфера для новой записи

    for (int i = 0; i < recordSize; i++) // заполнение записи пробелами
        record[i] = ' ';

    record[0] = ' '; // пометка на то, что запись не удалена

    for (int i = 0; i < fieldsCount; i++) // заполнение значений всех полей
    {
        if (values[i].length() > fields[i].length) // проверка размера значения с возможным размером поля
        {
            delete[] record;
            return false;
        }

        if (fields[i].type == 'C') // запись текстовых полей идет слева
        {
            for (int j = 0; j < values[i].length(); j++)
            {
                record[fields[i].offset + j] = values[i][j];
            }
        }
        else if (fields[i].type == 'N') // запись числовых полей идет справа
        {
            int start = fields[i].length - values[i].length();

            for (int j = 0; j < values[i].length(); j++)
            {
                record[fields[i].offset + start + j] = values[i][j];
            }
        }
        else // остальный типы полей записываются слева
        {
            for (int j = 0; j < values[i].length(); j++)
            {
                record[fields[i].offset + j] = values[i][j];
            }
        }
    }

    file.clear();
    file.seekp(Position(count)); // переход в конец списка

    file.write(record, recordSize); // новая запись

    delete[] record; // освобождение памяти

    if (!file)
        return false;

    count++; // увеличение кол-ва записей

    file.seekp(4); // обновление кол-ва записей в заголовке DBF файла

    file.write(reinterpret_cast<char*>(&count), 4);

    if (!file)
        return false;

    current = count - 1; // пометка новой записи как текущая

    return true;
}

bool DBFOperations::Update(const std::string& name, const std::string& value) // изменение поля записи
{
    if (!file.is_open() || current < 0 || current >= count) // проверка наличия открытого файла и текущей записи
        return false;

    for (int i = 0; i < fieldsCount; i++) // поиск поля по названию
    {
        if (fields[i].name == name)
        {
            if (value.length() > fields[i].length) // сравнение размеров значения и поля
                return false;

            char* buffer = new char[fields[i].length]; // создание буфера нужной длины

            for (int j = 0; j < fields[i].length; j++) // заполнение буфера пробелами
                buffer[j] = ' ';

            int start = 0; // определение начальной позиции для записи

            if (fields[i].type == 'N') // числовые поля выравниваются справа
                start = fields[i].length - value.length();

            for (int j = 0; j < value.length(); j++) // копирование нового значения в буфер
                buffer[start + j] = value[j];

            std::streamoff position = Position(current) + fields[i].offset; // вычисление позиции нужного поля в файле

            file.clear();
            file.seekp(position); // переход к нужному месту в файле

            file.write(buffer, fields[i].length); // запись нового значения

            delete[] buffer; // освобождение памяти

            return file.good();
        }
    }

    return false; // если поле с таким название не найдено
}

bool DBFOperations::DeleteCurrent() // пометка записи на удаление
{
    if (!file.is_open() || current < 0 || current >= count) // проверка наличия файла и записи
        return false;

    file.clear();
    file.seekp(Position(current)); // переход к первому байту текущей записи

    file.put('*'); // пометка записи символом для удаления

    return file.good();
}