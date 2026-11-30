# Flight Data Management Service — Flightboard

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Python](https://img.shields.io/badge/Python-3.11-3776AB?logo=python&logoColor=white)
![Django](https://img.shields.io/badge/Django-5.2-092E20?logo=django&logoColor=white)
![Docker](https://img.shields.io/badge/Docker-Compose-2496ED?logo=docker&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-Build-064F8C?logo=cmake&logoColor=white)
![REST API](https://img.shields.io/badge/REST-API-333333)

A containerized flight data management application that retrieves aircraft state vectors from the OpenSky Network and exposes them through a modular C++17 REST microservice and a Python Django gateway. Flightboard provides a responsive dashboard for exploring aircraft activity, filtering flight records and viewing aggregate statistics.

The project demonstrates object-oriented design, service-oriented architecture, external REST API integration, HTTP API development, caching, data processing, automated testing and reproducible Docker builds. It is intended to be run locally; no publicly hosted live service is required.

## Features

- Live aircraft state data from OpenSky Network, subject to API access and receiver coverage.
- OAuth 2.0 client credentials authentication and access-token caching.
- Aircraft search by callsign, ICAO24 identifier or registration country.
- Filtering by airborne status, registration country, minimum altitude and geographic bounds.
- Airport proximity search using the Haversine distance formula, with airborne aircraft within 300 km sorted by distance.
- Aggregate aircraft counts, average airborne altitude and average airborne speed.
- REST API pagination, parameter validation and structured JSON errors.
- In-memory snapshot caching, retry backoff and stale-data warnings.
- Automatic dashboard refresh every two minutes and manual refresh controls.
- Detailed libcurl network diagnostics for DNS, TCP and TLS connection failures.
- Docker-based local setup with automated C++ and Django tests during the build.

## Screenshots

### Flightboard dashboard

![Flightboard dashboard with aircraft statistics and flight explorer](docs/screenshots/dashboard.png)

### Country and altitude filtering

![Flight explorer filtered by registration country and altitude](docs/screenshots/country-filter.png)

### Airport proximity and geographic search

![Airborne aircraft near a monitored airport](docs/screenshots/nearby-flights.png)
![Geographic region search](docs/screenshots/region-filter.png)

### Automated test results

![Successful local API smoke tests](docs/screenshots/test-results.png)
![Healthy Docker Compose container](docs/screenshots/docker-container.png)

## System Architecture

```mermaid
flowchart TD
    U[Browser / Flightboard Dashboard]
    subgraph Docker[Docker Container]
        G[Django + Gunicorn: port 10000]
        R[RestServer: C++ HTTP API on 127.0.0.1:8081]
        D[DataService: normalization, filtering, statistics and cache]
        A[APIClient: libcurl and OAuth 2.0]
        G --> R --> D --> A
    end
    O[OpenSky Network REST API]
    U -->|HTTP localhost:8080| G
    A -->|HTTPS| O
```

The dashboard communicates with the Django gateway through REST requests. Django serves the static frontend, restricts proxy routes and forwards supported API requests to the C++ microservice over loopback. The C++ layer owns external authentication, flight data retrieval, normalization, filtering, statistics, pagination and caching. Both services run as separate processes inside a single Docker container.

### Design principles

| Component | Responsibility |
| --- | --- |
| `APIClient` | External HTTP requests, OAuth authentication and network error handling |
| `DataService` | Business logic, cached snapshots, aircraft normalization and statistics |
| `RestServer` | HTTP routing, parameter validation, filtering and JSON responses |
| Django gateway | Public-facing REST proxy, static frontend and response forwarding |
| Docker | Reproducible build and runtime environment |

The design separates external API integration, data processing and HTTP routing using modular C++ classes. The service-oriented boundary between Django and C++ is implemented through internal HTTP communication; the two components are not independently hosted services.

## Technology Stack

| Layer | Technologies |
| --- | --- |
| Core backend | C++17, OOP, STL |
| HTTP server and client | cpp-httplib, libcurl |
| JSON | nlohmann/json |
| Gateway | Python 3.11, Django 5.2, Requests, Gunicorn |
| Frontend | HTML5, CSS3, JavaScript |
| External data | OpenSky Network REST API, OAuth 2.0 |
| Build and runtime | CMake, GCC, Docker, Docker Compose, Debian Linux |
| Testing | CTest, Django test client, Python API smoke tests |

## Project Structure

```text
flight-data-service/
├── src/
│   ├── main.cpp
│   ├── APIClient.cpp
│   ├── DataService.cpp
│   └── RestServer.cpp
├── include/
│   └── FlightService.h
├── gateway/
│   ├── __init__.py
│   ├── settings.py
│   ├── urls.py
│   └── wsgi.py
├── static/
│   ├── dashboard.html
│   ├── style.css
│   └── app.js
├── tests/
│   ├── flight_unit.cpp
│   ├── gateway_test.py
│   └── smoke.py
├── docs/
│   └── screenshots/       # Local screenshots (add separately)
├── CMakeLists.txt
├── requirements.txt
├── Dockerfile
├── compose.yaml
├── start.sh
├── render.yaml           # Optional hosting configuration
├── .env.example
├── .dockerignore
├── .gitignore
└── README.md
```

## Getting Started

### Prerequisites

- Git
- Docker Desktop with Docker Compose v2 (Linux containers / WSL 2 on Windows), or Docker Engine with Compose v2 on Linux
- Python 3 for running the smoke tests from the host machine
- An internet connection and appropriate access to the OpenSky Network API

C++ compilers, CMake, Python runtime and application libraries are installed within the Docker image. Node.js and a database are not required.

### 1. Clone the repository

```powershell
git clone https://github.com/RohanBabhale1/flight-data-service.git
cd flight-data-service
```

### 2. Configure environment variables

Create a local `.env` file from the provided template.

**Windows PowerShell:**

```powershell
Copy-Item .env.example .env
notepad .env
```

**Linux/macOS:**

```bash
cp .env.example .env
```

Edit `.env` with your own OpenSky API client credentials (not your website login password):

```dotenv
OPENSKY_CLIENT_ID=your_client_id
OPENSKY_CLIENT_SECRET=your_client_secret
CACHE_TTL_SECONDS=120
DJANGO_SECRET_KEY=your_local_secret_key
```

| Variable | Purpose | Default / requirement |
| --- | --- | --- |
| `OPENSKY_CLIENT_ID` | OAuth client identifier | Obtain from OpenSky |
| `OPENSKY_CLIENT_SECRET` | OAuth client secret | Obtain from OpenSky |
| `CACHE_TTL_SECONDS` | Aircraft snapshot cache lifetime | `120` seconds (60–3600 allowed) |
| `DJANGO_SECRET_KEY` | Django signing key | Set a private value |

Generate a secret on Windows if needed:

```powershell
py -c "import secrets; print(secrets.token_urlsafe(64))"
```

Both OpenSky credential fields may be left empty for anonymous requests where supported and permitted; anonymous access has more restrictive limits. Never commit `.env`, client secrets or access tokens to GitHub.

### 3. Build and start the application

Make sure Docker is running, then execute:

```powershell
docker compose up --build
```

The initial build downloads the Linux development packages, compiles the C++17 service with CMake, runs its CTest suite, installs Python dependencies and runs the Django gateway tests. Subsequent builds can reuse Docker's cached layers.

Open **http://localhost:8080** in your browser.

To run in the background instead:

```powershell
docker compose up --build -d
```

### 4. Check status and logs

```powershell
docker compose ps
docker compose logs -f flightboard
```

### 5. Stop the application

Press `Ctrl+C` if running in the foreground, then execute:

```powershell
docker compose down
```

If port 8080 is already occupied, modify the host-side port mapping in `compose.yaml` (for example, `8082:10000`) and use the corresponding localhost URL.

## REST API Reference

Base URL: `http://localhost:8080`

All API routes use HTTP `GET` and return JSON. There are nine distinct endpoint types, with `/health` and `/api/health` acting as aliases for the health route.

| Method | Endpoint | Description |
| --- | --- | --- |
| GET | `/health` or `/api/health` | Application health check |
| GET | `/api/health?upstream=true` | Check upstream data availability |
| GET | `/api/airports` | List monitored airports |
| GET | `/api/flights` | List aircraft in the current snapshot |
| GET | `/api/flights/airborne` | List airborne aircraft |
| GET | `/api/flights/stats` | Aggregate aircraft statistics |
| GET | `/api/flights/country?name=India` | Filter by aircraft registration country |
| GET | `/api/flights/nearby?airport=VIDP` | Airborne aircraft within 300 km of a monitored airport |
| GET | `/api/flights/region?minLat=6&maxLat=37&minLon=68&maxLon=98` | Filter by geographic bounding box |
| GET | `/api/flights/altitude?min=10000` | Filter by minimum altitude in metres |

The upstream health query is a variation of the health route, not a separate endpoint type. Aircraft list routes accept `limit` (1–1000, default 1000) and `offset` (default 0).

### Example requests

```powershell
curl.exe http://localhost:8080/health
curl.exe "http://localhost:8080/api/health?upstream=true"
curl.exe "http://localhost:8080/api/flights?limit=5&offset=0"
curl.exe "http://localhost:8080/api/flights/country?name=India&limit=5"
curl.exe "http://localhost:8080/api/flights/nearby?airport=VIDP&limit=5"
curl.exe http://localhost:8080/api/flights/stats
```

### Basic health response

```json
{
  "service": "FlightDataService",
  "status": "ok",
  "upstream_checked": false
}
```

Aircraft list responses contain `status`, `data` and `meta`. Metadata includes the upstream source, fetch timestamp, source timestamp, cache lifetime, stale-data flag and warning. Paginated lists additionally include `total_count` and `next_offset`.

### HTTP status codes

| Status | Meaning |
| --- | --- |
| `200 OK` | Request processed successfully |
| `400 Bad Request` | Invalid query parameters |
| `404 Not Found` | Unknown API route |
| `405 Method Not Allowed` | Unsupported API method |
| `500 Internal Server Error` | Unexpected server error |
| `503 Service Unavailable` | Upstream data or internal service unavailable |

## Caching and Error Handling

The C++ service retrieves OpenSky state vectors, normalizes aircraft fields into JSON and stores the latest successful snapshot in memory. The default cache lifetime is 120 seconds. A mutex protects the shared snapshot during concurrent requests.

If an upstream request fails, the service applies retry backoff and can serve an eligible previous snapshot with stale-data metadata and a warning. If there is no usable snapshot, it returns HTTP 503 rather than fabricating flight data. The cache is not persistent across restarts.

OAuth tokens are cached until shortly before expiry. A rejected bearer token can trigger reauthentication. Network diagnostics record connection timing and HTTP status without intentionally printing the client secret or bearer token.

## Testing

### Build-time tests

The Dockerfile runs the C++ CTest suite and Django gateway tests automatically:

```powershell
docker compose --progress plain build
```

### Check both application layers

With the service running, open another terminal:

```powershell
curl.exe http://localhost:8080/health
docker compose exec flightboard curl -s http://127.0.0.1:8081/health
curl.exe "http://localhost:8080/api/health?upstream=true"
```

### API smoke tests

Run the smoke suite from the repository root. Live-data checks require working OpenSky access.

```powershell
py tests/smoke.py http://localhost:8080
```

On Linux/macOS, use `python3` instead of `py`.

### Recorded local verification

| Test suite | Result |
| --- | --- |
| C++ unit test | 1/1 passed |
| Django gateway tests | 4/4 passed |
| Local API smoke tests | 14/14 passed |
| Docker Compose health check | Healthy |
| OpenSky upstream check | Successful; fresh snapshot returned |

These results were observed on 30 November 2026 during local Docker verification, before the subsequent network-diagnostic edits. Re-run the suite to verify the current checkout. The smoke tests cover service health, airport data, input validation, unknown routes, upstream access, flight listings, statistics and all implemented flight filters. Browser-level automated tests are not included in this version.

## Troubleshooting

| Issue | Suggested action |
| --- | --- |
| Docker cannot connect | Start Docker Desktop or Docker Engine and confirm Linux containers are enabled |
| Slow package downloads | Keep existing Docker cache and retry the build; the Dockerfile includes package-download retry and timeout settings |
| Dashboard cannot start | Open the localhost URL in a JavaScript-enabled browser; hard refresh if needed |
| Basic health works but flights return 503 | Check OpenSky credentials, internet connectivity, provider availability and application logs |
| API rate limit reached | Respect retry guidance and avoid repeated forced requests |
| Port 8080 in use | Change the host port in `compose.yaml` |

## Known Limitations

- Aircraft coverage depends on OpenSky receiver coverage, upstream availability and access limits. The application does not provide guaranteed worldwide coverage, flight schedules or arrival/departure predictions.
- Country filtering uses aircraft registration country, not the aircraft's current geographic location. Airport proximity is not an indication of an arriving or departing flight.
- Live data can change between paginated requests. In-memory cache is lost on restart.
- A previous cloud deployment on Render successfully built and served the application, but outbound TCP connections to both OpenSky authentication and aircraft data endpoints timed out. The exact network-side cause was not established. The project is therefore documented for local execution rather than presented as an active public live service.
- OpenSky usage is subject to its API limits, licensing and access terms. Obtain appropriate permission before any public or operational integration.

## Data Source and References

- [OpenSky Network](https://opensky-network.org/) — aircraft state vectors and API access
- [OpenSky REST API documentation](https://openskynetwork.github.io/opensky-api/rest.html)
- [libcurl](https://curl.se/libcurl/) — C++ HTTP client library
- [cpp-httplib](https://github.com/yhirose/cpp-httplib) — C++ HTTP server library
- [nlohmann/json](https://github.com/nlohmann/json) — JSON processing
- [Django](https://www.djangoproject.com/) — Python web framework
- [CMake](https://cmake.org/) — build management
- [Docker](https://www.docker.com/) — containerization

## Author

**Rohan Laxmikant Babhale** — [GitHub](https://github.com/RohanBabhale1)
