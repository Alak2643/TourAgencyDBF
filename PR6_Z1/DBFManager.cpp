#include "DBFManager.h"

std::streamoff DBFManager::Position(int index) // вычисление положения записи в файле, 
{
    return headerSize + static_cast<std::streamoff>(index) * recordSize;
}

bool DBFManager::Open(const std::string& path) // открытие файла и считывание его структуры
{
    Close(); // закрытие предыдущего файла

    fileName = path;

    file.open(path, std::ios::in | std::ios::out | std::ios::binary); // открытие файла для чтения в бинарном режиме

    if (!file) // проверка на возможность открыть файл
        return false;

    char header[32]; // считывание основного заголовка размером 32 байта
    file.read(header, 32);

    if (!file) // проверка на успешность чтения заголовка
    {
        Close();
        return false;
    }

    std::memcpy(&count, header + 4, 4); // кол-во записей хранится в байтах от 4 до 7
    std::memcpy(&headerSize, header + 8, 2); // размер заголовка хранится в байтах от 8 до 9
    std::memcpy(&recordSize, header + 10, 2); // размер записи хранится в байтах от 10 до 11

    if (count < 0 || headerSize < 33 || recordSize < 1) // проверка корректности заголовка
    {
        Close();
        return false;
    }

    int offset = 1; // начальное смещение после маркера удаления

    file.seekg(32); // переход к описанию полей

    while (file.tellg() < headerSize - 1) // считыание описания полей
    {
        char d[32]; // каждое описание поля занимает 32 байта

        file.read(d, 32);

        if (!file)
        {
            Close();
            return false;
        }

        if (static_cast<unsigned char>(d[0]) == 0x0D) // коней описания полей
            break;

        Field f;
        int nameLength = 0;

        while (nameLength < 11 && d[nameLength] != '\0') // определение длины описания поля
            nameLength++;

        f.name.assign(d, nameLength); // считывание названия поля
        f.type = d[11]; // считывание типа поля
        f.length = static_cast<unsigned char>(d[16]); // считывание длины поля

        if (f.length <= 0)
        {
            Close();
            return false;
        }

        f.offset = offset; // положение поля внутри записи

        offset += f.length; // увеличение смещения дял следующего поля

        Field* newFields = new Field[fieldsCount + 1]; // создание массива, увеличенного на один элемент

        for (int i = 0; i < fieldsCount; i++) // копирование уже существующего поля
            newFields[i] = fields[i];

        newFields[fieldsCount] = f; // добавление нового поля

        delete[] fields; // удаление старого массива

        fields = newFields; // подключение нового массива

        fieldsCount++; // увеличение кол-ва полей
    }

    if (offset != recordSize) // проверка совпадения рассчитанного размера записи
    {
        Close();
        return false;
    }

    current = count > 0 ? 0 : -1; // если запись есть, то выбираем первую

    return true;
}

void DBFManager::Close() // закрытие файла и освобождение памяти
{
    if (file.is_open()) // закрытие файла если он открыт
        file.close();

    file.clear(); // сброс состояния потока

    delete[] fields; // освобождение памяти массива полей

    fields = nullptr;
    fieldsCount = 0;

    count = 0; // сброс параметров таблицы
    headerSize = 0;
    recordSize = 0;
    current = -1;
}

std::string* DBFManager::Read() // чтение текущей записи и возвращение массива строк
{
    if (current < 0 || current >= count || !file.is_open()) // проверка наличия текущей записи и открытого файла
        return nullptr;

    file.clear(); // сброс ошибки потока

    file.seekg(Position(current) + 1); // переход к началу текущей записи, первый байт записи - маркер на удаление

    if (!file)
        return nullptr;

    std::string* values = new std::string[fieldsCount]; // создание массива строк по кол-ву записей

    for (int i = 0; i < fieldsCount; i++) // считываение значения всех полей
    {
        int length = fields[i].length;

        std::string value(length, ' '); // создание строки нужной длины

        file.read(&value[0], length); // считывание значения из файла

        if (!file)
        {
            delete[] values;
            return nullptr;
        }

        size_t first = value.find_first_not_of(' '); // удаления пробелов в начале и конце значения
        size_t last = value.find_last_not_of(' ');

        if (first == std::string::npos)
            values[i] = "";
        else
            values[i] = value.substr(first, last - first + 1);
    }

    return values;
}

void DBFManager::ShowCurrent() // вывод текущей записи на экран
{
    std::string* values = Read(); // получение массива значений текущей записи

    if (values == nullptr)
    {
        std::cout << "Нет текущей записи.\n";
        return;
    }

    for (int i = 0; i < fieldsCount; i++) // вывод названий полей и их значений
    {
        if (fields[i].name == "COUNTRY")
            std::cout << "Страна: " << values[i] << std::endl;

        else if (fields[i].name == "NIGHTS")
            std::cout << "Ночей: " << values[i] << std::endl;

        else if (fields[i].name == "COST")
            std::cout << "Стоимость: " << values[i] << std::endl;
    }

    delete[] values; // освобождение памяти массива
}

bool DBFManager::Next() // переход к следующей записи
{
    if (current + 1 >= count)
        return false;

    current++;

    return true;
}

bool DBFManager::Previous() // переход к предудщей записи
{
    if (current <= 0)
        return false;

    current--;

    return true;
}

void DBFManager::First() // установка первой записи текущей
{
    current = count > 0 ? 0 : -1;
}

void DBFManager::Last() // установка последеней записи текущей
{
    current = count > 0 ? count - 1 : -1;
}

bool DBFManager::Pack() // сжатие таблицы и удаление помеченной записи
{
    if (!file.is_open())
        return false;

    std::string tempName = fileName + ".tmp"; // создание имени временного массива

    std::ofstream temp(tempName, std::ios::binary | std::ios::trunc); // открытие временного файла

    if (!temp)
        return false;

    char* header = new char[headerSize]; // выделение памяти для заголовка и одной записи
    char* record = new char[recordSize];

    file.clear();
    file.seekg(0);
    file.read(header, headerSize); // считывание заголовка исходного файла

    if (!file)
    {
        delete[] header;
        delete[] record;

        temp.close();
        std::remove(tempName.c_str());

        return false;
    }

    temp.write(header, headerSize); // запись заголовка во временный файл

    int newCount = 0;

    for (int i = 0; i < count; i++) // проверка каждй записи таблицы
    {
        file.clear();
        file.seekg(Position(i));

        file.read(record, recordSize);

        if (!file)
        {
            delete[] header;
            delete[] record;

            temp.close();
            std::remove(tempName.c_str());

            return false;
        }

        if (record[0] != '*') // если запись не помечена на удаление, то она переносится во временный файл
        {
            temp.write(record, recordSize);
            newCount++;
        }
    }

    if (!temp) // првоерка успешности записи
    {
        delete[] header;
        delete[] record;

        temp.close();
        std::remove(tempName.c_str());

        return false;
    }

    temp.seekp(4);
    temp.write(reinterpret_cast<char*>(&newCount), 4); // обновление кол-ва записей в заголовке

    temp.seekp(0, std::ios::end);
    temp.put(0x1A); // добавление маркера конца DBF файла

    if (!temp) // проверка успешности завершения записи
    {
        delete[] header;
        delete[] record;

        temp.close();
        std::remove(tempName.c_str());

        return false;
    }

    delete[] header; // освобождение выделенной памяти
    delete[] record;

    temp.close(); // закрытие файлов
    file.close();

    if (std::remove(fileName.c_str()) != 0) // удаление старого файла
    {
        file.open(fileName, std::ios::in | std::ios::out | std::ios::binary);

        std::remove(tempName.c_str());

        return false;
    }

    if (std::rename(tempName.c_str(), fileName.c_str()) != 0) // переименование временного файла
    {
        file.open(fileName, std::ios::in | std::ios::out | std::ios::binary); // если переименование не удалось, то попытка открыть исходный файл

        return false;
    }

    count = newCount; // обновление кол-ва записей

    current = count > 0 ? 0 : -1; // установка первой записи текущей

    file.open(fileName, std::ios::in | std::ios::out | std::ios::binary); // повтроное открытие DBF файла

    return file.is_open();
};

DBFManager::~DBFManager() // деструктор для автоматического закрытия файла
{
    Close();
};