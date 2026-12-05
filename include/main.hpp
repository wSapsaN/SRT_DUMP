#pragma once

#include <unistd.h>
#include <getopt.h>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <string>
#include <cstdint>
#include <charconv>
#include <string_view>

#define FILE_OUT "/dev/null" // файл записи данных по умолчанию

// Структура данных которые передает пользователь
struct Params {
  std::string URL;        // srt ссылка
  std::string filename;   // имя файла
  std::string ip_address; // адрес сервера
  uint16_t port{0};       // порт сервера
  uint64_t size{0};       // размер в мегабайтах который указывает пользователь
};