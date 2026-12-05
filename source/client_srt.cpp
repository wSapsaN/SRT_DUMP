#include "client_srt.hpp"

#define BUFFER_SIZE 65536

namespace {
  // флаг срабатывания сигнала
  volatile std::sig_atomic_t q_stop = 0;

  // обработчик сигнала который меняет значение флага
  void signal_handler(int) {
    q_stop = 1;
  }
}

int client_pull(const Params& param) {
  if (param.URL.empty() || param.filename.empty())
  {
    fprintf(stderr, "Отсутствуют обязательнные данные.\n");
    fprintf(stderr, "URL: %s.\n", param.URL.c_str());
    fprintf(stderr, "File name: %s\n", param.filename.c_str());
    
    return EXIT_FAILURE;
  }

  if (param.port == 0)
  {
    fprintf(stderr, "Ошибка в номере порта.\n");
    
    return EXIT_FAILURE;
  }

  // Инициализация библиотеки SRT
  if (srt_startup() < 0) {
    fprintf(stderr, "Ошибка инициализации SRT\n");
    
    return EXIT_FAILURE;
  }

  // Создание SRT сокета
  SRTSOCKET sock = srt_create_socket();
  if (sock == SRT_INVALID_SOCK) {
    fprintf(stderr, "Не удалось создать сокет: %s\n", srt_getlasterror_str());
    srt_cleanup();
    
    return EXIT_FAILURE;
  }

  int tmo = 3000;
  srt_setsockflag(sock, SRTO_RCVTIMEO, &tmo, sizeof(tmo));
  srt_setsockflag(sock, SRTO_CONNTIMEO, &tmo, sizeof(tmo));

  // Настройка адреса сервера (куда подключаемся)
  struct sockaddr_in server_addr;
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = htons(param.port);
  if (inet_pton(AF_INET, param.ip_address.c_str(), &server_addr.sin_addr) <= 0) {
    fprintf(stderr, "Неверный IP-адрес\n");
    srt_close(sock);
    srt_cleanup();
    
    return EXIT_FAILURE;
  }

  // Подключение к серверу (Режим Caller включен по умолчанию при srt_connect)
  printf("Подключение к %s:%d...\n", param.ip_address.c_str(), param.port);
  
  int ret = srt_connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (ret == SRT_ERROR) {
    fprintf(stderr, "Ошибка подключения: %s\n", srt_getlasterror_str());
    srt_close(sock);
    srt_cleanup();
    
    return EXIT_FAILURE;
  }
  printf("Успешно подключено! Принимаем поток...\n");

  // Открытие файла для записи
  FILE *file = fopen(param.filename.c_str(), "wb");
  if (!file) {
    perror("Не удалось создать файл для записи");
    srt_close(sock);
    srt_cleanup();
    
    return EXIT_FAILURE;
  }

  setvbuf(file, nullptr, _IOFBF, 1 << 20);

  char buffer[BUFFER_SIZE];
  uint64_t total_bytes = 0;

  // нужно обрабатывать сигналы чтобы записть все, что попала в кеш.
  std::signal(SIGINT, signal_handler);
  std::signal(SIGTERM, signal_handler);

  uint64_t last_mb = 0;

  // Цикл чтения из сокета и записи в файл
  while (!q_stop) {
    int bytes_received = srt_recv(sock, buffer, BUFFER_SIZE);
    
    if (bytes_received > 0) {
      size_t written = fwrite(buffer, 1, bytes_received, file);
      if (written != static_cast<size_t>(bytes_received))
      {
        fprintf(stderr, "Ошибка записи в файл: записано %zu из %d байт\n", written, bytes_received);
        fprintf(stderr, "Рекомендуется проверить доступность места на диске.\n");
        fclose(file);
        srt_close(sock);
        srt_cleanup();

        return EXIT_FAILURE;
      }
      
      total_bytes += bytes_received;
      uint64_t mb = total_bytes / (1024 * 1024);

      // Выводим прогресс в консоль
      if (mb != last_mb) {
        printf("Принято: %.2f МБ\r", (double)total_bytes / (1024 * 1024));
        fflush(stdout);

        // last_mb = total_bytes;
        last_mb = mb;
      }

      if (total_bytes >= param.size) { break; }
      
    } else if (bytes_received == SRT_ERROR) {
      if (q_stop) { break; } // выходим из цикла и освобождаем ресурсы

      int reason = srt_getlasterror(NULL);
    
      // Если поток просто закончился (EOF) или сервер отключился
      if (reason == SRT_ECONNLOST || reason == SRT_ENOCONN) {
        printf("\nТрансляция завершена (соединение закрыто сервером).\n");
      } else if (reason == SRT_EASYNCRCV) {
        fprintf(stderr, "Превышено время ожидания данных от источника.\n");
      } else {
        fprintf(stderr, "\nОшибка при приеме данных: %s\n", srt_getlasterror_str());
      }
    
      break;
    }
  }

  // Очистка ресурсов
  fclose(file);
  srt_close(sock);
  srt_cleanup();

  if (param.filename == FILE_OUT)
  { 
    printf("\nПоток был направлен в %s\n", FILE_OUT);
    return EXIT_SUCCESS;
  } else if (total_bytes == 0) {
    printf("\nПринято 0 байт.\n");
    return EXIT_SUCCESS;
  }
  
  printf("\nФайл сохранен как %s. Всего байт: %" PRIu64"\n", param.filename.c_str(), total_bytes);

  return EXIT_SUCCESS;
}