
# ==================================================
# Stage 1: Build the C++17 REST Microservice
# ==================================================

FROM debian:bookworm-slim AS builder

# Install CA certificates before enabling HTTPS
RUN apt-get \
    -o Acquire::Retries=5 \
    -o Acquire::http::Timeout=300 \
    -o APT::Update::Error-Mode=any update && \
    apt-get \
    -o Acquire::Retries=5 \
    -o Acquire::http::Timeout=300 \
    install -y --no-install-recommends ca-certificates

# Switch Debian repositories from HTTP to HTTPS
RUN sed -i 's|http://deb.debian.org|https://deb.debian.org|g' \
    /etc/apt/sources.list.d/debian.sources

# Download and install C++ development dependencies
RUN apt-get \
    -o Acquire::Retries=5 \
    -o Acquire::https::Timeout=300 \
    -o APT::Update::Error-Mode=any update && \
    apt-get \
    -o Acquire::Retries=5 \
    -o Acquire::https::Timeout=300 \
    install -y --no-install-recommends \
    build-essential \
    cmake \
    pkg-config \
    libcurl4-openssl-dev \
    libcpp-httplib-dev \
    nlohmann-json3-dev && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy C++ source code
COPY CMakeLists.txt .
COPY src src
COPY include include
COPY tests/flight_unit.cpp tests/flight_unit.cpp

# Configure, compile and test the C++ microservice
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build -j2 && \
    ctest --test-dir build --output-on-failure


# ==================================================
# Stage 2: Production Runtime
# ==================================================

FROM debian:bookworm-slim

# Install runtime dependencies
RUN apt-get update && apt-get install -y --no-install-recommends python3 python3-venv libcurl4 libcpp-httplib0.11 ca-certificates curl tini && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy Python requirements
COPY requirements.txt .

# Create virtual environment and install dependencies
RUN python3 -m venv /opt/venv && \
    /opt/venv/bin/pip install \
    --default-timeout=300 \
    --retries=10 \
    --no-cache-dir \
    -r requirements.txt

# Configure environment
ENV PATH="/opt/venv/bin:$PATH" PYTHONUNBUFFERED=1 CPP_PORT=8081

# Copy compiled C++ executable
COPY --from=builder /app/build/flight_service /app/flight_service

# Copy Django backend and frontend
COPY gateway gateway
COPY static static

# Run Django gateway tests
COPY tests/gateway_test.py /tmp/gateway_test.py

RUN PYTHONPATH=/app python /tmp/gateway_test.py && \
    rm /tmp/gateway_test.py

# Configure startup script
COPY start.sh start.sh

# Create non-root application user
RUN useradd -r -u 10001 flight && chmod +x start.sh

USER flight

# Public application port
EXPOSE 10000

# Start the application
ENTRYPOINT ["/usr/bin/tini", "--"]
CMD ["/bin/bash", "/app/start.sh"]
