#include "client_srt.hpp"

#define MEGABYTE 1048576

void tutorial() {
  // Подсказка использование программы

  printf("Тулз для проверки и снятия дампа srt источника без шифрования. (не работает с DNS)\n");
  printf("Обязательный параметр который принимает тулз:\n");
  printf("\t-u Ссылка на источник типа srt://127.0.0.1:2020\n");
  printf("\nНе обязательные флаги:\n");
  printf("\t-s Количество принимаемых чанков в мегабайтах. - По умолчанию 1 мегабайт\n");
  printf("\t-f Имя файла в который записывается полезная нагрузка. - По умолчанию %s\n", FILE_OUT);
}

bool check_url(std::unique_ptr<Params>& param, char* link) {
  // проверка ссылки

  int size_url = strlen(link);
  if (size_url < 15)
  {
    // srt://0.0.0.0:0
    // как можно видеть минимальная длина ссылки 15 символов.

    fprintf(stderr, "Вы передали не полноценную ссылку: %s\n", link);
    return EXIT_FAILURE;
  }
  
  // временные переменные
  std::string srt;  // хранится протокол
  std::string ip;  // хранится адрес сервера
  
  // FLAGS
  bool f_srt = 1;
  bool f_ip = 0;
  bool f_port = 0;

  unsigned int dns_detect = 0;

  // пробигаемся по ссылке
  for (int i = 0; i < size_url; i++) {

    // проверяем для начала протокол
    if (f_srt) {
      if (i > 5) { // если протокол набрал более нужного, значит ссылка неверная
        printf("Неверный протокол.\n");
        return EXIT_FAILURE;
      }

      // копируем данные
      srt += link[i];
      
      // сравниваем
      if (srt == "srt://") {
        f_ip = 1;
        f_srt = 0;
        continue;
      }
    }

    // проверка адреса сервера
    if (f_ip) {
      if (link[i] == ':') { // ждем начала указание порта и завершаем на этом проверку адреса
        f_ip = 0;
        f_port = 1;

        if (dns_detect > 3)
        {
          fprintf(stderr, "DNS не поддерживается данной утилитой.\n");
          return EXIT_FAILURE;
        }
        

        param->ip_address = ip;
        continue;
      }

      if (!std::isdigit(link[i])) { dns_detect++; }
      

      ip += link[i];
    }

  }

  if (!f_port) { 
    fprintf(stderr, "Порт не был найден в ссылке: %s\n", link);
    return EXIT_FAILURE;
  }
  
  return EXIT_SUCCESS;
}

bool wrParamsPort(std::unique_ptr<Params>& param) {
  // Функция нужна для того, чтобы из ссылки достать порт
  // и записать его в структуру uint16_t

  // функция не может работать если нет ссылки
  if (param->URL.empty()) { return EXIT_FAILURE; }

  std::string tmp_port = "";
  uint16_t result = 0;

  bool trigger = 0;

  // бежим по ссылке
  for (size_t i = 5; i < param->URL.size(); i++)
  {
    if (trigger)
    { // копируем номер порта
      tmp_port += param->URL[i];
    }

    if (param->URL[i] == '#' || param->URL[i] == '&')
    {
      fprintf(stderr, "Ссылка не должна содержать каких либо параметров, в том числе и ключ\n");
      fprintf(stderr, "шифрования, он не поддерживается в данной версии\n");
      return EXIT_FAILURE;
    }
    
    // как видно в условии цикла i = 5, далее мы ищем :
    // после которого как правило указан порт
    // отмечаем флаг и копируем номер порта.
    if (param->URL[i] == ':') { trigger = 1; }
  }

  const char* begin = tmp_port.data();
  const char* end   = tmp_port.data() + tmp_port.size();

  // нужно получить из string uint16_t и записать её в структуру для дальнейшего использования
  auto [ptr, ec] = std::from_chars(begin, end, result);
  // if (ec == std::errc() && ptr == tmp_port.data() + tmp_port.size()) {
  //   param->port = result;
  //   return 0;
  // }

  if (ec == std::errc::invalid_argument) {
    fprintf(stderr, "Ошибка парсинга порта: '%s' не является числом\n", tmp_port.c_str());
    
    return EXIT_FAILURE;
  }
  
  if (ec == std::errc::result_out_of_range) {
    fprintf(stderr, "Ошибка: порт '%s' вне диапазона 0-65535\n", tmp_port.c_str());
    
    return EXIT_FAILURE;
  }

  if (ptr != end) {
    fprintf(stderr, "Ошибка: после порта '%u' остались символы: '%s'\n", 
      static_cast<unsigned>(result), ptr);
    fprintf(stderr, "Данная версия не поддерживает параметров в srt ссылках.\n");
    
    return EXIT_FAILURE;
  }
  
  param->port = result;

  return EXIT_SUCCESS;
}

bool pars_argv(std::unique_ptr<Params>& param, int argc, char* argv[]) {
  // Функция для парсинга аргументов передаваемые пользователем.
  // В случае успеха возвращает 0, иначе 1.

  for (int i = 1; i < argc; i++) {
    if (std::strcmp(argv[i], "-u") == 0 && param->URL.empty()) {
      if (argc == (i+1) || argv[i+1][0] == '-') continue;

      if (check_url(param, argv[i+1]) == 0) {
        param->URL = argv[i+1];
        
        if (wrParamsPort(param)) { return EXIT_FAILURE; }

        continue;
      } else { 
        param->err_state = 1;
        return EXIT_FAILURE;
      }
    } else if (std::strcmp(argv[i], "-s") == 0 && !param->size) {
      if (argc == (i+1) || argv[i+1][0] == '-') continue;

      uint64_t out = 0;
      const char* end = argv[i+1] + strlen(argv[i+1]);

      auto [ptr, ec] = std::from_chars(argv[i+1], end, out);
      if (ptr == end && ec != std::errc::invalid_argument && ec != std::errc::result_out_of_range) {
        if (out < 1) {
          fprintf(stderr, "Размер файла не может быть меньше 1 байта.\n");
          return EXIT_FAILURE;
        }
        
        param->size = out * MEGABYTE;
      } else {
        fprintf(stderr, "Ошибка в указанном числе размера конечного файла.\n");
        return EXIT_FAILURE;
      }

    } else if (std::strcmp(argv[i], "-f") == 0 && param->filename.empty()) {
      if (argc == (i+1) || argv[i+1][0] == '-') continue;

      param->filename = argv[i+1];
    
    } else if (std::strcmp(argv[i], "-h") == 0 || std::strcmp(argv[i], "--help") == 0) {
      tutorial();
      return EXIT_FAILURE;

    } else if (argv[i][0] == '-') {
      fprintf(stderr, "Вы указали неизвестный флаг.\n\nHelp:\n");
      tutorial();
      return EXIT_FAILURE;
    }
  } 

  return EXIT_SUCCESS;
}

int main(int argc, char* argv[]) {

  // Если аргументов недостаточно, то выводим подсказку и
  // завершаем работу программы.
  if (argc == 1) {
    tutorial();
    return EXIT_FAILURE;
  }

  // создаем переменную с умным указателем
  auto p = std::make_unique<Params>();

  // статус ошибки который может быть внутри других функций
  p->err_state = 0;
 
  // парсим аргументы
  if (pars_argv(p, argc, argv)) { return EXIT_FAILURE; }

  // если где то произошла ошибка,
  // то очищаем кучу и завершаем выполнения кода.
  if (p->err_state) { return EXIT_FAILURE; }

  // в случае отсутствия ссылки говорим об этом и
  // завершаем выполнения кода.
  if (p->URL.empty()) {
    printf("Вы не указали ссылку на источник srt.\n");
    printf("Пример: -u srt://127.0.0.1:2020\n");
    
    return EXIT_FAILURE;
  }

  // если имя файла не было задано, 
  // то устанавливаем значение по умолчанию
  if (p->filename.empty()) {
    std::string defaultFilename = FILE_OUT;
    p->filename = defaultFilename;
  }

  // если число итераций не указано,
  // то устанавливаем значение по умолчанию
  if (p->size == 0) { p->size = MEGABYTE; } // значение по умолчанию 1 мегабайт

  // отладка
  // printf("%s -> %s\n", p->URL.c_str(), p->filename.c_str());
  // printf("%d\n", p->counter);

  // вызываем клиента и передаем ему структуру с данными
  // для получения srt потока.
  return client_pull(p);
}
