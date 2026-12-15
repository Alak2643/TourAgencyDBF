
#include <iostream>
#include <string>
#include <clocale>
#include <windows.h>
#include "DBFOperations.h"

using namespace std;

int main()
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "Russian");

    DBFOperations db;

    if (!db.Open("tours.dbf")) // попытка открыть файл
    {
        cout << "Не удалось открыть tours.dbf\n";
        return 1;
    }

    int choice;
    do
    {
        try // попытка вевести текущую запись
        {
            db.ShowCurrent();
        }
        catch (const exception& e) // если не удалось, то выводится ошибка
        {
            cout << e.what() << '\n';
        }

        cout << "\n1. Добавить путёвку"
            << "\n2. Изменить данные путёвки"
            << "\n3. Пометить путёвку на удаление"
            << "\n4. Сжать таблицу"
            << "\n5. Следующая запись"
            << "\n6. Предыдущая запись"
            << "\n7. Первая запись"
            << "\n8. Последняя запись"
            << "\n0. Выход"
            << "\nВыбор: ";

        cin >> choice;

        switch (choice)
        {
        case 1:
        {
            string values[3]; // массив для добавления новой записи

            cout << "\nСтрана: ";
            cin >> values[0];

            cout << "Количество ночей: ";
            cin >> values[1];

            cout << "Стоимость: ";
            cin >> values[2];

            cout << (db.Add(values, 3) ? "\nПутёвка добавлена.\n" : "\nОшибка добавления.\n"); // тернарный оператор "если "да", то ... , иначе ..."

            break;
        }
        case 2: // изменение поля записи
        {
            string field, value; // переменные для выбора поля и нового значения

            cout << "\nКакое поле изменить?";
            cout << "\n1. Страна";
            cout << "\n2. Количество ночей";
            cout << "\n3. Стоимость";
            cout << "\nВыбор: ";

            int fieldChoice;
            cin >> fieldChoice;

            if (fieldChoice == 1)
                field = "COUNTRY";
            else if (fieldChoice == 2)
                field = "NIGHTS";
            else if (fieldChoice == 3)
                field = "COST";
            else
            {
                cout << "\nНет такого поля.\n";
                break;
            }

            cout << "Новое значение: ";
            cin >> value;

            cout << (db.Update(field, value) ? "\nДанные изменены.\n" : "\nОшибка изменения.\n");

            break;
        }
        case 3: // пометка на удаление записи
            cout << (db.DeleteCurrent() ? "\nПутёвка помечена на удаление.\n" : "\nОшибка удаления.\n");
            break;
        case 4: // удаление записи сжатием таблицы
            cout << (db.Pack() ? "\nТаблица сжата.\n" : "\nОшибка сжатия.\n");
            break;
        case 5: // переход к следующей записи
            cout << (db.Next() ? "\n" : "\nЭто последняя запись.\n");
            break;
        case 6: // переход к предыдущей записи
            cout << (db.Previous() ? "\n" : "\nЭто первая запись.\n");
            break;
        case 7: // переход к первой записи
            cout << endl;
            db.First();
            break;
        case 8: // переход к последней записи
            cout << endl;
            db.Last();
            break;
        case 0: // выход из программы
            cout << "\nВыход.\n";
            break;
        default: // обработка неправильного ввода выбора в меню
            cout << "\nНет такого пункта.\n";
        }
    } while (choice != 0);

    db.Close(); // закрытие файла

    return 0;
};