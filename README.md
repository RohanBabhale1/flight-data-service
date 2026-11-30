# Flightboard — Flight Data Management Service (C++17 + Django)

The original dashboard is retained. Django serves the frontend and forwards validated routes to the C++17 HTTP microservice on loopback. C++ owns OpenSky OAuth, libcurl calls, cache, normalization, filtering, statistics and pagination. Both processes share a Docker container for a single Render web service. Node.js is not required. No database is needed. The cache is in-memory and lost on restart.

## Windows setup
Install Docker Desktop with Linux containers/WSL2. Open PowerShell in this project folder.

```powershell
Copy-Item .env.example .env
notepad .env
docker compose up --build
```

Set your OpenSky API client ID and secret in `.env` (not website password). Both may be blank for anonymous access, subject to upstream restrictions. Open http://localhost:8080. Stop with Ctrl+C and `docker compose down`. If port 8080 is occupied, change the left side of the port mapping in compose.yaml.

## Verification
The Docker build runs C++ parser/statistics tests and mocked Django gateway tests. Run the live smoke test separately from another PowerShell window: `py tests/smoke.py http://localhost:8080`. It checks every route, validation and live availability. A 503 on the upstream readiness route indicates upstream/credentials/rate limits, not necessarily a server build failure. Manually check the dashboard filters, pagination, mobile layout, refresh and error states. These tests were provided but not executed in the authoring environment because Docker, Django and C++ dependency headers were unavailable.

## Migration
Back up the old project or create a migration Git branch. Replace src/, include/, static/, CMakeLists.txt and README.md with this version; add gateway/, tests/, Dockerfile, compose.yaml, render.yaml, start.sh, requirements.txt, .dockerignore, .gitattributes, .gitignore and .env.example. Keep your existing .git and private .env (merge variables). Remove api/, lib/, scripts/, third_party/, docs/CPP_REFERENCE.md, vercel.json, package.json, package-lock.json, playwright.config.js and old JS tests only after migration tests succeed. C++ dependency packages are installed in Docker instead of using vendored headers. Do not remove unrelated documentation without reviewing it. Generated build/, public/, node_modules/, .vercel/ can be deleted. The exported original headers were unavailable, so the C++ implementation is rewritten rather than a line-by-line patch.

## Render
Push the cleaned source to GitHub (never .env). At https://dashboard.render.com create a Web Service from the Git repository; runtime Docker, root repository, Dockerfile ./Dockerfile, health check /health, Free plan for demo. Leave Docker command blank. Add OPENSKY_CLIENT_ID, OPENSKY_CLIENT_SECRET, CACHE_TTL_SECONDS=120, DJANGO_SECRET_KEY (random value). Alternatively create a Blueprint using render.yaml. Render injects PORT; Django binds it while C++ listens on private loopback port 8081. Render supplies RENDER_EXTERNAL_HOSTNAME. For custom domains add DJANGO_ALLOWED_HOSTS. Free services sleep after inactivity. Deploy and check /health and /api/health?upstream=true. Run smoke.py against the public URL. Deployment is not performed by this package.

## Routes
GET /health (alias /api/health); /api/health?upstream=true; /api/airports; /api/flights; /api/flights/airborne; /api/flights/stats; /api/flights/country?name=India; /api/flights/nearby?airport=VIDP; /api/flights/region?minLat=6&maxLat=37&minLon=68&maxLon=98; /api/flights/altitude?min=10000. List routes accept limit and offset. Nine distinct endpoint functions including health. Metadata marks stale snapshots, and failures never fabricate live data. Proximity does not imply arrival/departure.

## Limitations
One container is chosen for free hosting; this is a service-oriented architecture with separate processes, not independently deployed services. Live snapshots may change during pagination. The original Playwright suite was not migrated; the dashboard must be manually tested or browser tests adapted. No deployment or end-to-end validation has been performed here.
