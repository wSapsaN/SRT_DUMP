#pragma once

#include <cstdio>
#include <cstring>
#include <srt/srt.h>
#include <cinttypes>
#include <csignal>
#include "main.hpp"


// Функция которая скачивает пакеты по srt
int client_pull(const std::unique_ptr<Params>& param);