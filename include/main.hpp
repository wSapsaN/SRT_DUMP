#pragma once

#include <cstdio>
#include <memory>
#include <cstring>
#include <cctype>
#include <string>
#include <cstdint>
#include <charconv>
#include <string_view>

#define MAX_PORT_RANGE 65535 // максимальное значение порта
#define FILE_OUT "/dev/null" // файл записи данных по умолчанию
#define SIZE_PORT 6          // максимальный размер порта в символах

// Структура данных которые передает пользователь
struct Params {
  std::string URL;        // srt ссылка
  std::string filename;   // имя файла
  std::string ip_address; // адрес сервера
  uint16_t port;          // порт сервера
  uint64_t size;          // размер в мегабайтах который указывает пользователь
  bool err_state;         // состояние ошибки
};