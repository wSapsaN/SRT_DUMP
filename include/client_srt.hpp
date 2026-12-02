#include <stdio.h>
#include <string.h>
#include <srt/srt.h>
#include "main.hpp"

#pragma once

// Функция которая скачивает пакеты по srt
int client_pull(const std::unique_ptr<Params>& param);