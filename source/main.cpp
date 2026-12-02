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

bool check_port_range(const std::string port) {
  // Просматриваем не выходит ли порт за границы обще допустимых диапазонов сетевых портов
  // Если выходим, то возвращаем 1, иначе 0

  int dig_port = std::stoi(port);
  if (dig_port > MAX_PORT_RANGE || dig_port <= 0) {
    printf("Число порта выходит за рамки общих допустимых диапазон сетевых портов.\n");
    return 1;
  }

  return 0;
}

bool check_octet_range(std::string ip) {
  // Функция для проверки правильности введенного адреса сервера.
  // В случае если октет больше 255, то функция возвращает 1 и выводит
  // сообщение на консоль о проблеме.

  char octet[4];
  unsigned int count = 0;
  memset(octet, 0, sizeof(octet));
  
  // Проверка на то, нет ли отличных от цифр символов
  if (!std::isdigit(static_cast<unsigned char>(ip[0]))) {
    printf("Неверный IP: %s\n", ip.c_str());
    return 1;
  }

  // Проверяем каждый октет
  for (unsigned int i = 0; i < ip.size(); i++) {

    // Заполняем временную переменную пока не достигнем точки между октетами
    if (std::isdigit(static_cast<unsigned char>(ip[i]))) {
      if (count >= 3)
      {
        printf("Октет превышает 8 бит: %s\n", ip.c_str());
        return 1;
      }
      
      // копируем символы
      octet[count] = ip[i];
      count++;
    } else { // здесь точка, проверям накопленное
      if (octet[0] == '\0') { // срабатывает если в переменнной неверные данные
        printf("Ошибка в ip адресе: %s\n", ip.c_str());
        return 1;
      }

      // преобразуем символы в число
      int dig_octet = std::stoi(octet);
      memset(octet, 0, sizeof(octet));
      
      count = 0;

      // проверяем переменную, не больше ли она чем 8 бит.
      if (dig_octet > 255) {
        printf("Октет превышает 8 бит: %s\n", ip.c_str());
        return 1;
      }
    }
  }

  return 0;
}

bool check_url(std::unique_ptr<Params>& param, char* link) {
  // проверка ссылки

  int size_url = strlen(link);
  
  // временные переменные
  std::string srt;  // хранится протокол
  std::string ip;  // хранится адрес сервера
  std::string port; // хранится порт
  
  // FLAGS
  bool f_srt = 1;
  bool f_ip = 0;
  bool f_port = 0;

  // пробигаемся по ссылке
  for (int i = 0; i < size_url; i++) {

    // проверяем для начала протокол
    if (f_srt) {
      if (i > 5) { // если протокол набрал более нужного, значит ссылка неверная
        printf("Неверный протокол.\n");
        return 1;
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

        // проверяем октеты в адресе
        if (check_octet_range(ip)) return 1;
        
        // если все нормально, то выделяем кучу и записываем туда данные
        param->ip_address = ip;
        
        continue;
      }
      // Максимальное значение адреса можно представить так 255.255.255.255
      // в нем 14 символов, если мы перевалили за это число а флага для порта так и 
      // не увидели, то в ссылке есть ошибка и функция об этом скажет
      if (ip.size() > 14) {
        printf("Неверный формат ссылки: %s\n", link);
        printf("Верный формат: srt://<ip>:<port>\n");
        return 1;
      }

      ip += link[i];
    }

    // Проверка диапозона порта
    if (f_port) {
      if (port.size() >= 5) {
        printf("Порт выходит из общего допустимого диапозона сетевых портов.\n");
        return 1;
      }

      if (!std::isdigit(link[i])) {
        printf("Порт должен состоять только из целых чисел: %s\n", link);
        return 1;
      }

      port += link[i];
    }
  }
  
  if (port[0] == '\0')
  {
    printf("Вы не указали порт.\n");
    return 1;
  }
  
  if (check_port_range(port)) return 1;

  return 0;
}

bool wrParamsPort(std::unique_ptr<Params>& param) {
  // Функция нужна для того, чтобы из ссылки достать порт
  // и записать его в структуру uint16_t
  // 
  // Фкнция должа вернуть 0 в случае успеха и 1 в случае провала

  // функция не может работать если нет ссылки
  if (param->URL.empty()) { return 1; }

  std::string tmp_port = "";
  uint16_t result = 0;

  bool trigger = 0;

  // бежим по ссылке
  for (size_t i = 5; i < param->URL.size(); i++)
  {
    if (trigger)
    {
      if (tmp_port.size() > SIZE_PORT)
      {
        printf("Большое значение порта.\n");
        return 1;
      }
      
      // копируем номер порта
      tmp_port += param->URL[i];
    }
    
    // как видно в условии цикла i = 5, далее мы ищем :
    // после которого как правило указан порт
    // отмечаем флаг и копируем номер порта.
    if (param->URL[i] == ':') { trigger = 1; }
  }

  // нужно получить из string uint16_t и записать её в структуру для дальнейшего использования
  auto [ptr, ec] = std::from_chars(tmp_port.data(), tmp_port.data() + tmp_port.size(), result);
  if (ec == std::errc() && ptr == tmp_port.data() + tmp_port.size()) {
    param->port = result;
    return 0;
  }

  return 1;
}

bool pars_argv(std::unique_ptr<Params>& param, int argc, char* argv[]) {
  // Функция для парсинга аргументов передаваемые пользователем.
  // В случае успеха возвращает 0, иначе 1.

  for (int i = 1; i < argc; i++) {
    if (std::strcmp(argv[i], "-u") == 0 && param->URL.empty()) {
      if (argc == (i+1) || argv[i+1][0] == '-') continue;

      if (check_url(param, argv[i+1]) == 0) {
        param->URL = argv[i+1];
        
        if (wrParamsPort(param)) {
          param->err_state = 1;
          return 1;
        }
        continue;
      } else { 
        param->err_state = 1;
        return 1;
      }
    } else if (std::strcmp(argv[i], "-s") == 0 && !param->size) {
      if (argc == (i+1) || argv[i+1][0] == '-') continue;

      char* end = nullptr;
      long value = std::strtol(argv[i+1], &end, 10);
      if (end != argv[i+1] && *end == '\0') {
        param->size = static_cast<uint64_t>(value) * MEGABYTE;
      }
    } else if (std::strcmp(argv[i], "-f") == 0 && param->filename.empty()) {
      if (argc == (i+1) || argv[i+1][0] == '-') continue;

      param->filename = argv[i+1];
    }
  }

  return 0;
}

int main(int argc, char* argv[]) {

  // Если аргументов недостаточно, то выводим подсказку и
  // завершаем работу программы.
  if (argc == 1) {
    tutorial();
    return 0;
  }

  // создаем переменную с умным указателем
  auto p = std::make_unique<Params>();

  // статус ошибки который может быть внутри других функций
  p->err_state = 0;
 
  // парсим аргументы
  if (pars_argv(p, argc, argv)) { return 1; }

  // если где то произошла ошибка,
  // то очищаем кучу и завершаем выполнения кода.
  if (p->err_state) { return 1; }

  // в случае отсутствия ссылки говорим об этом и
  // завершаем выполнения кода.
  if (p->URL.empty()) {
    printf("Вы не указали ссылку на источник srt.\n");
    printf("Вызовите тулз без параметров для получения справки.\n");
    return 1;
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
  client_pull(p);

  return 0;
}
