#pragma once

#include <fstream>
#include <string>
#include <cstring>
#include <cstdio>
#include <iostream>

class DBFManager
{
protected:
    struct Field // структура для хранения информации об одном поле DBF таблицы
    {
        std::string name; // название поля
        char type; // тип поля: C, N и т.д.
        int length; // длина поля в байтах
        int offset; // смещение поля внутри записи
    };

    std::fstream file; // поток для чтения и записи файла
    std::string fileName; // имя открытого DBF файла

    Field* fields = nullptr; // динамический массив описаний полей
    int fieldsCount = 0; // кол-во полей в таблице

    int count = 0; // кол-во записей в таблице
    int headerSize = 0; // размер заголовка таблицы
    int recordSize = 0; // размер одной записи

    int current = -1; // номер текущей записи
    
    std::streamoff Position(int index); // вычисление положения записи в файле

public:
    bool Open(const std::string& path); // открытие файла
    void Close(); // закрытие файла
    std::string* Read(); // чтение записи с возвратом массива её значений
    void ShowCurrent(); // вывод текущей записи на консоль
    bool Next(); // переход к следующей записи
    bool Previous(); // переход к предыдущей записи
    void First(); // переход к первой записи
    void Last(); // переход к последней записи
    bool Pack(); // удаление записи сжатием

    ~DBFManager(); // деструктор для автоматизации закрытия файла
};