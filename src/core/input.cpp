#include "input.h"
#include <termios.h>
#include <unistd.h>
#include <cstdlib>
#include <iostream>
static struct termios g_orig_termios;//создаём структуру для хранения базовых настроек терминала
void enable_raw_mode(){
    struct termios raw_termios; //создаём структуру для хранения новых настроек терминала
    int result = tcgetattr(STDIN_FILENO, &g_orig_termios); // переходим в режим ядра и создаём переменнуб для хранения кодов возврата
    if (result == -1){ //обработка ошибок если от result
        perror("tcgeatattr error");
        exit(1);
    }
    raw_termios = g_orig_termios; //копируем по байту изначальные настройки что ранее получили из перемнной result
    raw_termios.c_lflag &= ~(ICANON | ECHO); //🥁 я заманаюсь это расписывать, но тут мы короче просто выключаем 2 бита для отключения макросов ICON и Echo
    raw_termios.c_cc[VMIN] = 1; // сколько вернёт read
    raw_termios.c_cc[VTIME] = 0; // сколько будут ждать 0=вечно
    tcsetattr(STDIN_FILENO, TCSANOW, &raw_termios); // применяем все настройки
    
}

void disable_raw_mode(){
    tcsetattr(STDIN_FILENO, TCSANOW, &g_orig_termios); // Восстанавливаем из глобальной переменной
}

//-----------------------------------------------------
//             Управление при помощи стрелочек
//-----------------------------------------------------

int get_keypress(){ //переменная для управления стрелочками
    char ch; // переменная для считавания ровно одного символа.
    char seq[2]; //создаём статический масив
    read(STDIN_FILENO, &ch, 1); //Читаем 1 байт из ввода
    if (ch == '\033'){
        read(STDIN_FILENO, &seq[0], 1); //читаем один байт с ввода клавиатуры ложа в нулевой индекс seq
        read(STDIN_FILENO, &seq[1], 1); //читаем один байт с ввода клавиатуры ложа в первый индекс seq
        if(seq[0]=='['){ // проверяем является ли байт стрелочкой
            if(seq[1]=='A') return 1000; //Ессли первый индекс содержит A поднимаемся вверх
            if(seq[1]=='B') return 1001; //Если второй индекс содержит В опускаемся
            if(seq[1]=='D') return 2000; 
        }
        return 999;
    }
    else if (ch == '\n'){//елси получаем Enter выбираем опцию
    return 2000;
    }
    else{
        return ch; //не стрелка не Enter
    }
}