FROM debian:bookworm-slim

ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1 \
    PYTHONIOENCODING=utf-8

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       g++ \
       lua5.1 \
       liblua5.1-0-dev \
       pkg-config \
       python3 \
       python3-pip \
       ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY requirements.txt .
RUN pip3 install --no-cache-dir --break-system-packages -r requirements.txt

COPY main.cpp .
RUN g++ -std=c++17 -O2 main.cpp -o obfuscator -I/usr/include/lua5.1 -llua5.1 \
    && chmod 755 obfuscator

COPY app.py .

ENV PORT=3000 \
    MAX_UPLOAD_MB=2 \
    PROCESS_TIMEOUT_SECONDS=30 \
    OBFUSCATOR_PATH=/app/obfuscator

EXPOSE 3000

CMD ["sh", "-c", "exec gunicorn --bind 0.0.0.0:${PORT:-3000} --workers 2 --timeout 45 app:app"]
