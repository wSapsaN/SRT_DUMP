# ---------- Стадия сборки ----------
FROM ubuntu:20.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y \
        build-essential cmake git pkg-config \
        libssl-dev \
    && rm -rf /var/lib/apt/lists/*

# Собираем SRT статически 1.5.x
RUN git clone --depth 1 --branch v1.5.4 https://github.com/Haivision/srt.git /tmp/srt \
    && cd /tmp/srt \
    && cmake -B build \
        -DCMAKE_BUILD_TYPE=Release \
        -DENABLE_SHARED=OFF \
        -DENABLE_STATIC=ON \
        -DOPENSSL_USE_STATIC_LIBS=ON \
    && cmake --build build -j$(nproc) \
    && cmake --install build

# Копируем проект
COPY . /src
WORKDIR /src

RUN g++ -std=c++17 -O2 -Wall -Wextra source/main.cpp source/client_srt.cpp -I include/ \
    -I/usr/local/include \
    /usr/local/lib/libsrt.a \
    /usr/lib/x86_64-linux-gnu/libssl.a \
    /usr/lib/x86_64-linux-gnu/libcrypto.a \
    -lpthread -ldl \
    -o srt_dump

# Проверяем, что не прихватилось ничего новее glibc 2.31
RUN ldd --version | head -1 \
    && objdump -T srt_dump | grep GLIBC_ | awk '{print $5}' | sort -u

# ---------- Стадия рантайма ----------
FROM ubuntu:20.04
RUN apt-get update && apt-get install -y --no-install-recommends \
        libstdc++6 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=builder /src/srt_dump /usr/local/bin/srt_dump
ENTRYPOINT ["srt_dump"]

FROM scratch AS export
COPY --from=builder /src/srt_dump /