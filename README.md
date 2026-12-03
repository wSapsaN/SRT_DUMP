# SRT_DUMP

## Описание

Программа нужна для снятия дампов SRT источников без шифрования.
Она имеет один обязательный параметр "-u" через который передается ссылка.

Внутри себя она парсит ссылку и проверяет её корректность:
* Протокол - srt://;
* ip адрес сервера - простая проверка через функцию inet_pton;
* Порт - проверяет не выходит ли порт из общего допустимого диапазона сетевых портов и не содержит ли в себе лишних символов;

Также принимает такие флаги:
* -s - число мегабайтов которые примет утилита (по умолчанию 1 мегабайт);
* -f - файл в который будет записана полезная нагрузка (по умолчанию /dev/null);

![SRT_IMAGE](https://images.prismic.io/cdn77-blog/46d49db3-ba17-4068-9591-92c905ee8aee_post+og+copy.png?auto=compress,format)

## Build

Перед тем как собрать у вас должна быть установлена статическая библиотека srt.
Можно компиляцию переделать и под динамическую сборку.

Или воспользоваться сборкой через docker как указанно ниже.

Нужна библиотека именно версии 1.5.х или выше, так как в 1.4.х есть баг в функции srt_connect.
При подключении к недоступному сервису из функции вылетает ошибка которая рушит весь код и выходит с аварийным выходом.

Вот сборка статической srt библиотеки:

```bash
# обязательно нужно установить зависимые утилиты для сборки
sudo apt install build-essential cmake libssl-dev pkgconf git

git clone https://github.com/Haivision/srt.git
cd srt
git checkout v1.5.4

cmake -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DENABLE_SHARED=OFF \
    -DENABLE_STATIC=ON \
    -DOPENSSL_USE_STATIC_LIBS=ON

cmake --build build -j$(nproc)
sudo cmake --install build
```

Так я собираю данный проект на своей машине:

```bash
user@pc:~/SRT_DUMP $ mkdir build && cd build
user@pc:~/SRT_DUMP/build $ g++ -std=c++17 -O2 ../source/main.cpp ../source/client_srt.cpp -I ../include/ \
    -I/usr/local/include -L/usr/local/lib \
    -lsrt -lssl -lcrypto -lpthread -o srt_dump
```

## Как локально провести тест?

Для локальной проверки вы можете запустить ffmpeg для раздачи потока по SRT протоколу:

Запускаем локально ffmpeg для раздачи SRT:
```bash
ffmpeg -re -i <mp4 file> -c copy -f mpegts "srt://127.0.0.1:2020?mode=listener"
```

После этого запускаем srt_dump:
```bash
./srt_dump -u srt://127.0.0.1:2020 -s 20 -f video.ts # примет 20 мегабайт и направит их в video.ts
./srt_dump -u srt://127.0.0.1:2020 -s 20 # примет 20 мегабайт и направит их в /dev/null
./srt_dump -u srt://127.0.0.1:2020 # примет 1 мегабайт и направит их в /dev/null
```

Пример того как это выглядит в живую:

```bash
ffmpeg -re -i rio.mp4 -c copy -f mpegts "srt://192.168.0.43:2020?mode=listener"
```

```bash
./srt_dump -u srt://192.168.0.43:2020 -s 15 -f file
Подключение к 192.168.0.43:2020...
Успешно подключено! Принимаем поток...
Файл сохранен как file. Всего байт: 15728644
```

![alt text](img/image.png)

## Build via Docker

К проекту как видно добавлен Dockerfile.
Это нужно, чтобы собрать проект с ldd версией 2.31.

Команда сборки:
```bash
docker build --output type=local,dest=. --target export .
```

![docker build](img/docker.png)